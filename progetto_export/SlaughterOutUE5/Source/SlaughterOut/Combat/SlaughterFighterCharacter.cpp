#include "Combat/SlaughterFighterCharacter.h"
#include "Combat/SlaughterInputBufferComponent.h"
#include "Combat/SlaughterCombatGameMode.h"
#include "Combat/SubstitutionLogActor.h"
#include "Data/SlaughterRosterSubsystem.h"
#include "World/SlaughterWorldManager.h"
#include "SlaughterOut.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "GameFramework/CharacterMovementComponent.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Kismet/GameplayStatics.h"
#include "NiagaraFunctionLibrary.h"

ASlaughterFighterCharacter::ASlaughterFighterCharacter()
{
    PrimaryActorTick.bCanEverTick = false; // Driven deterministically at 60 Hz by ASlaughterCombatGameMode

    InputBuffer = CreateDefaultSubobject<USlaughterInputBufferComponent>(TEXT("InputBuffer"));

    GetCapsuleComponent()->InitCapsuleSize(38.0f, 92.0f);
    GetCharacterMovement()->bOrientRotationToMovement = false;
    GetCharacterMovement()->MaxWalkSpeed = WalkSpeedCmPerSec;
    GetCharacterMovement()->GravityScale = 1.65f;
    GetCharacterMovement()->JumpZVelocity = 760.0f;
    GetCharacterMovement()->BrakingDecelerationWalking = 2400.0f;

    bUseControllerRotationYaw = false;
    SubstitutionLogClass = ASubstitutionLogActor::StaticClass();
}

void ASlaughterFighterCharacter::BeginPlay()
{
    Super::BeginPlay();

    // Create Dynamic Material Instances on the realistic human mesh for hit-flash & PBR energy aura
    if (USkeletalMeshComponent* SkelMesh = GetMesh())
    {
        const int32 MatCount = SkelMesh->GetNumMaterials();
        DynamicBodyMaterials.Reserve(MatCount);
        for (int32 i = 0; i < MatCount; ++i)
        {
            if (UMaterialInstanceDynamic* MID = SkelMesh->CreateAndSetMaterialInstanceDynamic(i))
            {
                DynamicBodyMaterials.Add(MID);
            }
        }
    }

    if (FighterConfig.Id.IsNone() && !StartingFighterId.IsNone())
    {
        InitializeFromRosterId(StartingFighterId);
    }
}

void ASlaughterFighterCharacter::InitializeFromRosterId(FName FighterId)
{
    if (UGameInstance* GI = GetGameInstance())
    {
        if (USlaughterRosterSubsystem* RosterSub = GI->GetSubsystem<USlaughterRosterSubsystem>())
        {
            FSlaughterFighterConfig Loaded;
            if (RosterSub->GetFighterById(FighterId, Loaded))
            {
                FighterConfig = Loaded;
                MaxHealth = FighterConfig.ComputeMaxHealth();
                CurrentHealth = MaxHealth;

                // Apply fighter signature colors to PBR material parameters
                for (UMaterialInstanceDynamic* MID : DynamicBodyMaterials)
                {
                    if (!MID) continue;
                    MID->SetVectorParameterValue(TEXT("PrimaryTint"), FighterConfig.PrimaryColor);
                    MID->SetVectorParameterValue(TEXT("AuraColor"), FighterConfig.AccentColor);
                }

                UE_LOG(LogSlaughterOut, Log, TEXT("Initialized 3D Fighter %s (%d unique moves, MaxHP=%.0f)"),
                    *FighterConfig.DisplayName, FighterConfig.Moves.Num(), MaxHealth);
            }
        }
    }
}

void ASlaughterFighterCharacter::ResetForNewRound(const FVector& SpawnLocation, const FRotator& SpawnRotation)
{
    SetActorLocationAndRotation(SpawnLocation, SpawnRotation, false, nullptr, ETeleportType::TeleportPhysics);
    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        MoveComp->StopMovementImmediately();
    }

    MaxHealth = FighterConfig.ComputeMaxHealth();
    CurrentHealth = MaxHealth;
    CombatState = EFighterCombatState::Idle;
    bHasActiveMove = false;
    bCurrentMoveHasConnected = false;
    MoveElapsedFrames = 0;
    StunFramesRemaining = 0;
    HitStopFramesRemaining = 0;
    SidestepFramesRemaining = 0;
    ChakraDashFramesRemaining = 0;
    ComboCounter = 0;
    bStanceWeaponActive = false;
    MishimaFlowStacks = 0;
    bPowerArmorActive = false;
    HitFlashAlpha = 0.0f;

    Meters.BlueBar = 50.0f;
    Meters.GreenBar = 45.0f;
    Meters.SmokeBar = 85.0f;
    Meters.SubstitutionGauge = 4.0f;
    Meters.bBlueSlowMoActive = false;
    Meters.bGreenOverdriveActive = false;
    Meters.BlueActiveRemainingSec = 0.0f;
    Meters.GreenActiveRemainingSec = 0.0f;
}

void ASlaughterFighterCharacter::StepCombatFrame(float FixedDeltaTime)
{
    if (!InputBuffer) return;

    InputBuffer->CommitCombatFrame();
    const FSlaughterInputFrame& Frame = InputBuffer->GetCurrentFrame();

    UpdateMetersAndTimers(FixedDeltaTime);
    UpdateMaterialFeedback(FixedDeltaTime);

    if (CombatState == EFighterCombatState::KO)
    {
        return;
    }

    // Freeze frames during heavy impact HitStop (still allow Naruto 3D Substitution escape!)
    if (Frame.bSubstitutionPressed && TrySubstitution3D())
    {
        return;
    }

    if (HitStopFramesRemaining > 0)
    {
        --HitStopFramesRemaining;
        return;
    }

    // 1. Handle Hitstun / Blockstun / Airborne Launch
    if (StunFramesRemaining > 0)
    {
        --StunFramesRemaining;
        if (StunFramesRemaining == 0 && !IsAirborne())
        {
            CombatState = EFighterCombatState::Idle;
            ComboCounter = 0;
        }
        ClampToArenaBounds();
        return;
    }

    if (CombatState == EFighterCombatState::Launched)
    {
        if (!IsAirborne())
        {
            CombatState = EFighterCombatState::Knockdown;
            StunFramesRemaining = 14;
            ComboCounter = 0;
        }
        ClampToArenaBounds();
        return;
    }

    // 2. Handle 3D Homing Smoke/Chakra Dash
    if (ChakraDashFramesRemaining > 0)
    {
        --ChakraDashFramesRemaining;
        if (Opponent.IsValid())
        {
            FVector ToOpp = Opponent->GetActorLocation() - GetActorLocation();
            const float Dist = ToOpp.Size2D();
            if (Dist > 115.0f)
            {
                const FVector Dir = ToOpp.GetSafeNormal();
                AddActorWorldOffset(Dir * (ChakraDashSpeedCmPerSec * FixedDeltaTime), true);
                FaceOpponentSmoothly(FixedDeltaTime, 28.0f);
            }
            else
            {
                ChakraDashFramesRemaining = 0;
                CombatState = EFighterCombatState::Idle;
            }
        }
        if (ChakraDashFramesRemaining == 0 && CombatState == EFighterCombatState::ChakraDashHoming)
        {
            CombatState = EFighterCombatState::Idle;
        }
        ClampToArenaBounds();
        return;
    }

    // 3. Handle 3D Z-Axis Orbital Sidestep around opponent
    if (SidestepFramesRemaining > 0)
    {
        --SidestepFramesRemaining;
        if (Opponent.IsValid())
        {
            const FVector ToOpp2D = (Opponent->GetActorLocation() - GetActorLocation()).GetSafeNormal2D();
            const FVector RightAxis = FVector::CrossProduct(FVector::UpVector, ToOpp2D).GetSafeNormal2D();
            AddActorWorldOffset(RightAxis * (static_cast<float>(SidestepDirSign) * SidestepSpeedCmPerSec * FixedDeltaTime), true);
            FaceOpponentSmoothly(FixedDeltaTime, 22.0f);
        }
        if (SidestepFramesRemaining == 0)
        {
            CombatState = EFighterCombatState::Idle;
        }
        ClampToArenaBounds();
        return;
    }

    // 4. Resource / Dash / Sidestep triggers
    if (Frame.bChakraDashPressed && TryChakraDash3D())
    {
        return;
    }

    if (Frame.SidestepRequest != 0 && CanActFreely() && TrySidestep3D(Frame.SidestepRequest))
    {
        return;
    }

    if ((Frame.PressedButtonsMask & static_cast<int32>(ESlaughterButtonMask::SmokeTrait)) != 0 && CanActFreely())
    {
        TryActivateUniqueSmokeTrait();
    }

    // 5. Evaluate move transitions (neutral start or combo cancel window)
    if (CanActFreely() || IsInMoveCancelWindow())
    {
        const FName CurMoveId = bHasActiveMove ? ActiveMove.Id : NAME_None;
        if (const FSlaughterMoveData* NextMove = InputBuffer->ResolveBestMove(FighterConfig, Meters, CurMoveId, IsInMoveCancelWindow()))
        {
            const bool bJustFrame = InputBuffer->IsJustFrameElectricWindow();
            StartMove(*NextMove, bJustFrame);
        }
    }

    // 6. Progress active move frames or free 3D ground movement
    if (bHasActiveMove)
    {
        UpdateActiveMoveFrame();
    }
    else
    {
        FaceOpponentSmoothly(FixedDeltaTime, 14.0f);
        const uint8 Dir = Frame.DirectionNumpad;
        const FVector Fwd = GetActorForwardVector().GetSafeNormal2D();

        if (Dir == 6 || Dir == 3)
        {
            AddActorWorldOffset(Fwd * (WalkSpeedCmPerSec * FixedDeltaTime), true);
            CombatState = EFighterCombatState::Moving;
        }
        else if (Dir == 4 || Dir == 1)
        {
            AddActorWorldOffset(-Fwd * (WalkSpeedCmPerSec * 0.78f * FixedDeltaTime), true);
            CombatState = (Dir == 1) ? EFighterCombatState::Crouching : EFighterCombatState::Moving;
        }
        else if (Dir == 2)
        {
            CombatState = EFighterCombatState::Crouching;
        }
        else if ((Dir == 7 || Dir == 8 || Dir == 9) && !IsAirborne())
        {
            Jump();
            CombatState = EFighterCombatState::Jumping;
        }
        else
        {
            CombatState = IsAirborne() ? EFighterCombatState::Jumping : EFighterCombatState::Idle;
        }
    }

    ClampToArenaBounds();
}

bool ASlaughterFighterCharacter::TrySidestep3D(int32 DirectionSign)
{
    if (DirectionSign == 0 || IsAirborne() || !CanActFreely())
    {
        return false;
    }

    SidestepDirSign = (DirectionSign > 0) ? 1 : -1;
    SidestepFramesRemaining = 14;
    CombatState = EFighterCombatState::Sidestepping;
    bHasActiveMove = false;
    return true;
}

bool ASlaughterFighterCharacter::TrySubstitution3D()
{
    if (Meters.SubstitutionGauge < 1.0f || !Opponent.IsValid())
    {
        return false;
    }

    // Naruto Storm mechanic: usable even while trapped in Hitstun or aerial Launch!
    Meters.SubstitutionGauge = FMath::Max(0.0f, Meters.SubstitutionGauge - 1.0f);

    const FVector OriginLoc = GetActorLocation();
    if (SubstitutionLogClass)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AlwaysSpawn;
        GetWorld()->SpawnActor<ASubstitutionLogActor>(SubstitutionLogClass, OriginLoc + FVector(0.0f, 0.0f, 20.0f), GetActorRotation(), Params);
    }

    // Teleport behind opponent in 3D space (keeping Z grounded cleanly)
    const FVector OppLoc = Opponent->GetActorLocation();
    const FVector BehindDir = -Opponent->GetActorForwardVector().GetSafeNormal2D();
    const FVector WarpTarget = OppLoc + BehindDir * 155.0f;

    SetActorLocation(FVector(WarpTarget.X, WarpTarget.Y, OppLoc.Z), false, nullptr, ETeleportType::TeleportPhysics);
    FaceOpponentSmoothly(1.0f, 100.0f);

    if (UCharacterMovementComponent* MoveComp = GetCharacterMovement())
    {
        MoveComp->StopMovementImmediately();
    }

    StunFramesRemaining = 0;
    HitStopFramesRemaining = 0;
    bHasActiveMove = false;
    ComboCounter = 0;
    CombatState = EFighterCombatState::SubstitutionWarp;
    OnCombatCallout.Broadcast(this, TEXT("SOSTITUZIONE 3D!"));
    return true;
}

bool ASlaughterFighterCharacter::TryChakraDash3D()
{
    if (!Opponent.IsValid() || Meters.SmokeBar < 18.0f)
    {
        return false;
    }
    if (!CanActFreely() && !bHasActiveMove)
    {
        return false;
    }

    Meters.SmokeBar = FMath::Max(0.0f, Meters.SmokeBar - 18.0f);
    bHasActiveMove = false;
    ChakraDashFramesRemaining = 16;
    CombatState = EFighterCombatState::ChakraDashHoming;

    if (ChakraDashTrailNiagara)
    {
        UNiagaraFunctionLibrary::SpawnSystemAttached(
            ChakraDashTrailNiagara,
            GetMesh(),
            NAME_None,
            FVector::ZeroVector,
            FRotator::ZeroRotator,
            EAttachLocation::KeepRelativeOffset,
            true
        );
    }

    OnCombatCallout.Broadcast(this, TEXT("SCATTO HOMING 3D!"));
    return true;
}

bool ASlaughterFighterCharacter::TryActivateBlueSlowMo()
{
    if (Meters.BlueBar < 50.0f || Meters.bBlueSlowMoActive)
    {
        return false;
    }

    Meters.BlueBar = FMath::Max(0.0f, Meters.BlueBar - 50.0f);
    Meters.bBlueSlowMoActive = true;
    Meters.BlueActiveRemainingSec = 3.5f;

    // Slow the world while compensating activator's CustomTimeDilation so combos feel crisp & cinematic
    UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.45f);
    CustomTimeDilation = 1.65f;

    OnCombatCallout.Broadcast(this, TEXT("SLOW-MO DRIVE [BLU]!"));
    return true;
}

bool ASlaughterFighterCharacter::TryActivateGreenOverdrive()
{
    if (Meters.GreenBar < 100.0f || Meters.bGreenOverdriveActive)
    {
        return false;
    }

    Meters.GreenBar = 0.0f;
    Meters.bGreenOverdriveActive = true;
    Meters.GreenActiveRemainingSec = 5.5f;

    if (ASlaughterCombatGameMode* GM = Cast<ASlaughterCombatGameMode>(UGameplayStatics::GetGameMode(GetWorld())))
    {
        GM->TriggerDynamicCombatLightFlash(GetActorLocation() + FVector(0.0f, 0.0f, 120.0f), FLinearColor(0.28f, 1.0f, 0.45f), 4.2f);
    }

    OnCombatCallout.Broadcast(this, TEXT("ULTIMATE OVERDRIVE [VERDE]!"));
    return true;
}

bool ASlaughterFighterCharacter::TryActivateUniqueSmokeTrait()
{
    if (Meters.SmokeBar < 20.0f)
    {
        return false;
    }

    switch (FighterConfig.SmokeTrait)
    {
    case ESmokeTraitType::FastDrainRush:
        Meters.SmokeBar = FMath::Max(0.0f, Meters.SmokeBar - 20.0f);
        MishimaFlowStacks = FMath::Min(3, MishimaFlowStacks + 1);
        OnCombatCallout.Broadcast(this, FString::Printf(TEXT("MISHIMA FLOW x%d!"), MishimaFlowStacks));
        return true;

    case ESmokeTraitType::StanceWeaponCQC:
        Meters.SmokeBar = FMath::Max(0.0f, Meters.SmokeBar - 15.0f);
        bStanceWeaponActive = !bStanceWeaponActive;
        OnCombatCallout.Broadcast(this, bStanceWeaponActive ? TEXT("STANCE ARMA ATTIVA!") : TEXT("STANCE CQC MANI NUDE!"));
        return true;

    case ESmokeTraitType::OverclockTechHUD:
        Meters.SmokeBar = FMath::Max(0.0f, Meters.SmokeBar - 25.0f);
        Meters.BlueBar = FMath::Min(100.0f, Meters.BlueBar + 22.0f);
        OnCombatCallout.Broadcast(this, TEXT("OVERCLOCK VISORE HUD!"));
        return true;

    case ESmokeTraitType::HeavyPowerArmor:
        Meters.SmokeBar = FMath::Max(0.0f, Meters.SmokeBar - 25.0f);
        bPowerArmorActive = true;
        OnCombatCallout.Broadcast(this, TEXT("CABRON POWER ARMOR!"));
        return true;

    default:
        return false;
    }
}

void ASlaughterFighterCharacter::StartMove(const FSlaughterMoveData& Move, bool bJustFrameElectric)
{
    if (Move.bUsesBlueBar && !Meters.bBlueSlowMoActive)
    {
        TryActivateBlueSlowMo();
    }
    if (Move.bUsesGreenBar && !Meters.bGreenOverdriveActive)
    {
        TryActivateGreenOverdrive();
    }
    if (Move.SmokeCost > 0.0f)
    {
        Meters.SmokeBar = FMath::Max(0.0f, Meters.SmokeBar - Move.SmokeCost);
    }

    ActiveMove = Move;
    bHasActiveMove = true;
    bCurrentMoveJustFrame = bJustFrameElectric && (Move.SpecialEffectCode == 1 || Move.Notation.Contains(TEXT("d/f")));
    bCurrentMoveHasConnected = false;
    MoveElapsedFrames = 0;
    CombatState = EFighterCombatState::Startup;

    // Trigger corresponding UE5 AnimMontage if mapped
    if (TObjectPtr<UAnimMontage>* FoundMontage = MoveMontageMap.Find(Move.AnimationTrigger))
    {
        if (*FoundMontage)
        {
            PlayAnimMontage(*FoundMontage, 1.0f);
        }
    }

    if (bCurrentMoveJustFrame)
    {
        OnCombatCallout.Broadcast(this, TEXT("JUST-FRAME ELECTRIC! +25%"));
    }
}

void ASlaughterFighterCharacter::UpdateActiveMoveFrame()
{
    ++MoveElapsedFrames;

    // Apply forward combat lunge during startup & early active frames
    if (MoveElapsedFrames <= ActiveMove.StartupFrames + 2 && ActiveMove.ForwardAdvanceCm > 1.0f)
    {
        const float StepPerFrame = ActiveMove.ForwardAdvanceCm / FMath::Max(1.0f, static_cast<float>(ActiveMove.StartupFrames + 2));
        AddActorWorldOffset(GetActorForwardVector().GetSafeNormal2D() * StepPerFrame, true);
    }

    const int32 ActiveEnd = ActiveMove.StartupFrames + ActiveMove.ActiveFrames;
    const int32 TotalEnd = ActiveMove.GetTotalFrames();

    if (MoveElapsedFrames < ActiveMove.StartupFrames)
    {
        CombatState = EFighterCombatState::Startup;
    }
    else if (MoveElapsedFrames <= ActiveEnd)
    {
        CombatState = EFighterCombatState::Active;
        // Fallback hitbox evaluation even when no AnimMontage AnimNotifyState is assigned yet
        if (!bMontageHitboxActive)
        {
            EvaluateActiveHitbox3D();
        }
    }
    else if (MoveElapsedFrames <= TotalEnd)
    {
        CombatState = EFighterCombatState::Recovery;
    }
    else
    {
        bHasActiveMove = false;
        bCurrentMoveHasConnected = false;
        CombatState = EFighterCombatState::Idle;
    }
}

void ASlaughterFighterCharacter::SetMontageHitboxActive(bool bActive, FName SocketName, const FVector& OverrideHalfExtents, bool bUseOverride)
{
    bMontageHitboxActive = bActive;
    MontageHitboxSocket = SocketName;
    MontageHitboxOverrideExtents = OverrideHalfExtents;
    bUseMontageOverrideExtents = bUseOverride;
}

void ASlaughterFighterCharacter::EvaluateActiveHitbox3D()
{
    if (!bHasActiveMove || bCurrentMoveHasConnected || !Opponent.IsValid())
    {
        return;
    }

    FVector HitCenterWorld;
    if (bMontageHitboxActive && !MontageHitboxSocket.IsNone() && GetMesh() && GetMesh()->DoesSocketExist(MontageHitboxSocket))
    {
        HitCenterWorld = GetMesh()->GetSocketLocation(MontageHitboxSocket);
    }
    else
    {
        HitCenterWorld = GetActorTransform().TransformPosition(ActiveMove.Hitbox.LocalCenterCm);
    }

    const FVector HalfExtents = (bMontageHitboxActive && bUseMontageOverrideExtents)
        ? MontageHitboxOverrideExtents
        : ActiveMove.Hitbox.HalfExtentsCm;

    // Compare 3D OBB/AABB center against opponent hurtbox capsule in world space
    const FVector OppCenter = Opponent->GetActorLocation() + FVector(0.0f, 0.0f, 92.0f);
    const FVector LocalDelta = GetActorTransform().InverseTransformVector(OppCenter - HitCenterWorld);

    const float OppRadius = 42.0f;
    const float OppHalfH = 88.0f;

    const bool bOverlapX = FMath::Abs(LocalDelta.X) <= (HalfExtents.X + OppRadius);
    const bool bOverlapY = FMath::Abs(LocalDelta.Y) <= (HalfExtents.Y + OppRadius);
    const bool bOverlapZ = FMath::Abs(LocalDelta.Z) <= (HalfExtents.Z + OppHalfH);

    if (bOverlapX && bOverlapY && bOverlapZ)
    {
        bCurrentMoveHasConnected = true;
        Opponent->ReceiveIncomingHit(this, ActiveMove, bCurrentMoveJustFrame);
    }
}

void ASlaughterFighterCharacter::ReceiveIncomingHit(ASlaughterFighterCharacter* Attacker, const FSlaughterMoveData& Move, bool bJustFrameElectric)
{
    if (!Attacker || CombatState == EFighterCombatState::KO)
    {
        return;
    }

    // 1. 3D Z-Axis Sidestep Evade against linear attacks!
    if (IsInSidestepEvadeWindow() && Move.bIsLinearTrackable)
    {
        Meters.BlueBar = FMath::Min(100.0f, Meters.BlueBar + 12.0f);
        OnCombatCallout.Broadcast(this, TEXT("3D EVADE!"));
        return;
    }

    // 2. Evaluate High / Mid / Low Tekken Guard
    const bool bHoldingBack = InputBuffer && InputBuffer->IsHoldingBackGuard();
    const bool bHoldingCrouch = InputBuffer && InputBuffer->IsHoldingCrouch();
    const bool bCanGuard = CanActFreely() || CombatState == EFighterCombatState::BlockingHigh || CombatState == EFighterCombatState::BlockingLow;

    bool bBlocked = false;
    if (bCanGuard && bHoldingBack && Move.HitLevel != EHitLevel::Unblockable)
    {
        if (Move.HitLevel == EHitLevel::Low && bHoldingCrouch) bBlocked = true;
        else if (Move.HitLevel == EHitLevel::Mid && !bHoldingCrouch) bBlocked = true;
        else if (Move.HitLevel == EHitLevel::High) bBlocked = true;
    }

    const FVector ImpactLoc = (GetActorLocation() + Attacker->GetActorLocation()) * 0.5f + FVector(0.0f, 0.0f, 115.0f);
    const FVector PushDir = (GetActorLocation() - Attacker->GetActorLocation()).GetSafeNormal2D();

    if (bBlocked)
    {
        StunFramesRemaining = Move.BlockStunFrames;
        HitStopFramesRemaining = FMath::Max(2, Move.HitStopFrames / 2);
        Attacker->HitStopFramesRemaining = HitStopFramesRemaining;
        CombatState = bHoldingCrouch ? EFighterCombatState::BlockingLow : EFighterCombatState::BlockingHigh;
        AddActorWorldOffset(PushDir * (Move.PushbackCm * 0.55f), true);
        Meters.GreenBar = FMath::Min(100.0f, Meters.GreenBar + 6.0f);
        return;
    }

    // 3. Calculate damage with combo scaling, Just-Frame Electric (+25%), Overdrive (+20%), and Power Armor
    float FinalDamage = Move.Damage;
    if (bJustFrameElectric) FinalDamage *= 1.25f;
    if (Attacker->Meters.bGreenOverdriveActive) FinalDamage *= 1.20f;
    if (Attacker->MishimaFlowStacks > 0) FinalDamage *= (1.0f + Attacker->MishimaFlowStacks * 0.08f);

    const float ComboScale = FMath::Max(0.45f, 1.0f - static_cast<float>(ComboCounter) * 0.10f);
    FinalDamage *= ComboScale;

    if (bPowerArmorActive)
    {
        FinalDamage *= 0.65f;
        bPowerArmorActive = false;
        CurrentHealth = FMath::Max(0.0f, CurrentHealth - FinalDamage);
        HitFlashAlpha = 1.0f;
        OnCombatCallout.Broadcast(this, TEXT("ARMOR ABSORB!"));
        return;
    }

    // 4. Apply clean hit, juggle launch (+Z), HitStop, Niagara sparks, and dynamic 3D combat light flash
    CurrentHealth = FMath::Max(0.0f, CurrentHealth - FinalDamage);
    ++ComboCounter;
    HitFlashAlpha = 1.0f;
    bHasActiveMove = false;
    HitStopFramesRemaining = Move.HitStopFrames;
    Attacker->HitStopFramesRemaining = Move.HitStopFrames;

    // Build attacker & defender Triple Bar meters
    Attacker->Meters.BlueBar = FMath::Min(100.0f, Attacker->Meters.BlueBar + 9.0f);
    Attacker->Meters.GreenBar = FMath::Min(100.0f, Attacker->Meters.GreenBar + 11.0f);
    Meters.GreenBar = FMath::Min(100.0f, Meters.GreenBar + 12.0f);

    if (Move.LaunchVelocityZCm > 50.0f)
    {
        LaunchCharacter(PushDir * (Move.PushbackCm * 1.4f) + FVector(0.0f, 0.0f, Move.LaunchVelocityZCm), true, true);
        CombatState = EFighterCombatState::Launched;
        StunFramesRemaining = Move.HitStunFrames + 8;
    }
    else
    {
        AddActorWorldOffset(PushDir * Move.PushbackCm, true);
        CombatState = EFighterCombatState::Hitstun;
        StunFramesRemaining = Move.HitStunFrames;
    }

    // Spawn Niagara hit sparks / electric burst & dynamic 3D arena light flash
    UNiagaraSystem* SelectedVfx = (bJustFrameElectric || Move.SpecialEffectCode == 1) && ElectricBurstNiagara
        ? ElectricBurstNiagara
        : HitSparkNiagara;
    if (SelectedVfx)
    {
        UNiagaraFunctionLibrary::SpawnSystemAtLocation(GetWorld(), SelectedVfx, ImpactLoc, GetActorRotation());
    }

    if (ASlaughterCombatGameMode* GM = Cast<ASlaughterCombatGameMode>(UGameplayStatics::GetGameMode(GetWorld())))
    {
        const FLinearColor FlashCol = bJustFrameElectric
            ? FLinearColor(0.25f, 0.85f, 1.0f)
            : (Move.bUsesGreenBar ? FLinearColor(0.32f, 1.0f, 0.48f) : FLinearColor(1.0f, 0.58f, 0.22f));
        GM->TriggerDynamicCombatLightFlash(ImpactLoc, FlashCol, bJustFrameElectric ? 3.8f : 2.2f);
    }

    if (CurrentHealth <= 0.0f)
    {
        CombatState = EFighterCombatState::KO;
        OnCombatCallout.Broadcast(Attacker, TEXT("K.O.!!"));
    }

    Attacker->OnHitLanded.Broadcast(Attacker, this, Move);
}

void ASlaughterFighterCharacter::UpdateMetersAndTimers(float FixedDeltaTime)
{
    // Recharge Naruto 3D Substitution bars continuously up to 4.0
    if (Meters.SubstitutionGauge < 4.0f)
    {
        Meters.SubstitutionGauge = FMath::Min(4.0f, Meters.SubstitutionGauge + 0.16f * FixedDeltaTime);
    }

    // Smoke bar natural regen/drain (Nastysean drains faster during Mishima Flow)
    const float SmokeDelta = (MishimaFlowStacks > 0)
        ? (-5.5f * FighterConfig.SmokeDrainMultiplier * FixedDeltaTime)
        : (6.5f * FixedDeltaTime);
    Meters.SmokeBar = FMath::Clamp(Meters.SmokeBar + SmokeDelta, 0.0f, 100.0f);
    if (Meters.SmokeBar <= 0.1f && MishimaFlowStacks > 0)
    {
        MishimaFlowStacks = 0;
    }

    // Blue Slow-Mo Drive timer
    if (Meters.bBlueSlowMoActive)
    {
        Meters.BlueActiveRemainingSec -= FixedDeltaTime;
        if (Meters.BlueActiveRemainingSec <= 0.0f)
        {
            Meters.bBlueSlowMoActive = false;
            UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);
            CustomTimeDilation = 1.0f;
        }
    }

    // Green Ultimate Overdrive timer
    if (Meters.bGreenOverdriveActive)
    {
        Meters.GreenActiveRemainingSec -= FixedDeltaTime;
        if (Meters.GreenActiveRemainingSec <= 0.0f)
        {
            Meters.bGreenOverdriveActive = false;
        }
    }
}

void ASlaughterFighterCharacter::UpdateMaterialFeedback(float FixedDeltaTime)
{
    if (HitFlashAlpha > 0.0f)
    {
        HitFlashAlpha = FMath::Max(0.0f, HitFlashAlpha - FixedDeltaTime * 7.5f);
    }

    const float AuraStrength = Meters.bGreenOverdriveActive ? 1.0f : (Meters.bBlueSlowMoActive ? 0.72f : (MishimaFlowStacks > 0 ? 0.45f : 0.0f));

    for (UMaterialInstanceDynamic* MID : DynamicBodyMaterials)
    {
        if (!MID) continue;
        MID->SetScalarParameterValue(TEXT("HitFlashAlpha"), HitFlashAlpha);
        MID->SetScalarParameterValue(TEXT("AuraStrength"), AuraStrength);
    }
}

void ASlaughterFighterCharacter::FaceOpponentSmoothly(float DeltaTime, float InterpSpeed)
{
    if (!Opponent.IsValid()) return;

    const FVector Delta = Opponent->GetActorLocation() - GetActorLocation();
    if (Delta.SizeSquared2D() < 4.0f) return;

    const FRotator TargetRot = FRotator(0.0f, Delta.Rotation().Yaw, 0.0f);
    const FRotator NewRot = FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaTime, InterpSpeed);
    SetActorRotation(NewRot);
}

void ASlaughterFighterCharacter::ClampToArenaBounds()
{
    FVector Loc = GetActorLocation();
    const float Dist2D = Loc.Size2D();
    if (Dist2D > ArenaRadiusLimitCm)
    {
        const FVector Clamped2D = Loc.GetSafeNormal2D() * ArenaRadiusLimitCm;
        Loc.X = Clamped2D.X;
        Loc.Y = Clamped2D.Y;
        SetActorLocation(Loc, false);
    }
}

bool ASlaughterFighterCharacter::IsAirborne() const
{
    return GetCharacterMovement() && GetCharacterMovement()->IsFalling();
}

bool ASlaughterFighterCharacter::CanActFreely() const
{
    return CombatState == EFighterCombatState::Idle
        || CombatState == EFighterCombatState::Moving
        || CombatState == EFighterCombatState::Crouching
        || CombatState == EFighterCombatState::SubstitutionWarp;
}

bool ASlaughterFighterCharacter::IsInMoveCancelWindow() const
{
    if (!bHasActiveMove) return false;
    return ActiveMove.CancelWindowEnd > ActiveMove.CancelWindowStart
        && MoveElapsedFrames >= ActiveMove.CancelWindowStart
        && MoveElapsedFrames <= ActiveMove.CancelWindowEnd;
}
