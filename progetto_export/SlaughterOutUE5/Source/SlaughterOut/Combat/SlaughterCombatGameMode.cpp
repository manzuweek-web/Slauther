#include "Combat/SlaughterCombatGameMode.h"
#include "Combat/SlaughterFighterCharacter.h"
#include "Camera/NarutoTekkenCameraRig.h"
#include "World/SlaughterWorldManager.h"
#include "SlaughterOut.h"
#include "Kismet/GameplayStatics.h"
#include "EngineUtils.h"

ASlaughterCombatGameMode::ASlaughterCombatGameMode()
{
    PrimaryActorTick.bCanEverTick = true;
    FighterPawnClass = ASlaughterFighterCharacter::StaticClass();
}

void ASlaughterCombatGameMode::BeginPlay()
{
    Super::BeginPlay();

    // Locate existing WorldManager and CameraRig in the 3D arena map
    for (TActorIterator<ASlaughterWorldManager> It(GetWorld()); It; ++It)
    {
        WorldManager = *It;
        break;
    }

    for (TActorIterator<ANarutoTekkenCameraRig> It(GetWorld()); It; ++It)
    {
        ActiveCameraRig = *It;
        break;
    }

    if (!ActiveCameraRig)
    {
        ActiveCameraRig = GetWorld()->SpawnActor<ANarutoTekkenCameraRig>(ANarutoTekkenCameraRig::StaticClass(), FVector(0.0f, -420.0f, 180.0f), FRotator::ZeroRotator);
    }

    StartMatch(P1FighterId, P2FighterId, false);
}

void ASlaughterCombatGameMode::StartMatch(FName InP1Id, FName InP2Id, bool bIsTraining)
{
    P1FighterId = InP1Id;
    P2FighterId = InP2Id;
    bTrainingModeActive = bIsTraining;
    CurrentRound = 1;
    P1RoundsWon = 0;
    P2RoundsWon = 0;

    UWorld* World = GetWorld();
    if (!World || !FighterPawnClass) return;

    if (!Player1)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
        Player1 = World->SpawnActor<ASlaughterFighterCharacter>(FighterPawnClass, FVector(-175.0f, 0.0f, 100.0f), FRotator(0.0f, 0.0f, 0.0f), Params);
    }
    if (!Player2)
    {
        FActorSpawnParameters Params;
        Params.SpawnCollisionHandlingOverride = ESpawnActorCollisionHandlingMethod::AdjustIfPossibleButAlwaysSpawn;
        Player2 = World->SpawnActor<ASlaughterFighterCharacter>(FighterPawnClass, FVector(175.0f, 0.0f, 100.0f), FRotator(0.0f, 180.0f, 0.0f), Params);
    }

    if (Player1 && Player2)
    {
        Player1->InitializeFromRosterId(P1FighterId);
        Player2->InitializeFromRosterId(P2FighterId);
        Player1->Opponent = Player2;
        Player2->Opponent = Player1;

        if (APlayerController* PC = UGameplayStatics::GetPlayerController(World, 0))
        {
            PC->Possess(Player1);
            if (ActiveCameraRig)
            {
                ActiveCameraRig->SetTrackedFighters(Player1, Player2);
                PC->SetViewTargetWithBlend(ActiveCameraRig, 0.25f);
            }
        }
    }

    StartNextRound();
}

void ASlaughterCombatGameMode::StartNextRound()
{
    RemainingRoundTime = RoundDurationSeconds;
    bRoundActive = true;
    RoundResetDelayTimer = 0.0f;

    UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 1.0f);

    if (Player1)
    {
        Player1->ResetForNewRound(FVector(-175.0f, 0.0f, 96.0f), FRotator(0.0f, 0.0f, 0.0f));
    }
    if (Player2)
    {
        Player2->ResetForNewRound(FVector(175.0f, 0.0f, 96.0f), FRotator(0.0f, 180.0f, 0.0f));
    }

    const FString Banner = bTrainingModeActive
        ? TEXT("STANZA DELL'ALLENAMENTO 3D — READY")
        : FString::Printf(TEXT("ROUND %d — FIGHT!"), CurrentRound);
    OnRoundBanner.Broadcast(CurrentRound, Banner);
}

void ASlaughterCombatGameMode::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!bRoundActive)
    {
        if (RoundResetDelayTimer > 0.0f)
        {
            RoundResetDelayTimer -= DeltaSeconds;
            if (RoundResetDelayTimer <= 0.0f)
            {
                if (P1RoundsWon >= 2 || P2RoundsWon >= 2)
                {
                    StartMatch(P1FighterId, P2FighterId, bTrainingModeActive);
                }
                else
                {
                    ++CurrentRound;
                    StartNextRound();
                }
            }
        }
        return;
    }

    // Fixed 60 Hz deterministic combat step accumulator
    FixedAccumulator += FMath::Min(DeltaSeconds, 0.05f);
    while (FixedAccumulator >= FixedStepSec)
    {
        StepFixedCombat60Hz(FixedStepSec);
        FixedAccumulator -= FixedStepSec;
    }
}

void ASlaughterCombatGameMode::StepFixedCombat60Hz(float FixedDt)
{
    if (!Player1 || !Player2) return;

    Player1->StepCombatFrame(FixedDt);
    Player2->StepCombatFrame(FixedDt);

    ResolveRadialPushboxSeparation3D();

    if (bTrainingModeActive)
    {
        // Auto-refill health & meters in unlocked Training Room when idle
        if (Player2->CombatState == EFighterCombatState::Idle && Player2->CurrentHealth < Player2->MaxHealth)
        {
            Player2->CurrentHealth = FMath::Min(Player2->MaxHealth, Player2->CurrentHealth + 220.0f * FixedDt);
        }
        return;
    }

    RemainingRoundTime = FMath::Max(0.0f, RemainingRoundTime - FixedDt);
    CheckRoundEndConditions();
}

void ASlaughterCombatGameMode::ResolveRadialPushboxSeparation3D()
{
    if (!Player1 || !Player2) return;

    const FVector P1Loc = Player1->GetActorLocation();
    const FVector P2Loc = Player2->GetActorLocation();

    // Only separate if vertical heights overlap (allows jumping cleanly over opponent!)
    if (FMath::Abs(P1Loc.Z - P2Loc.Z) > 130.0f)
    {
        return;
    }

    FVector Delta2D = P2Loc - P1Loc;
    Delta2D.Z = 0.0f;
    const float Dist = Delta2D.Size();

    if (Dist < PushboxMinDistanceCm)
    {
        const FVector SepDir = (Dist > 1.0f) ? (Delta2D / Dist) : FVector(1.0f, 0.0f, 0.0f);
        const float HalfOverlap = (PushboxMinDistanceCm - Dist) * 0.5f;

        Player1->AddActorWorldOffset(-SepDir * HalfOverlap, true);
        Player2->AddActorWorldOffset(SepDir * HalfOverlap, true);
    }
}

void ASlaughterCombatGameMode::CheckRoundEndConditions()
{
    const bool bP1Dead = Player1->CurrentHealth <= 0.0f;
    const bool bP2Dead = Player2->CurrentHealth <= 0.0f;
    const bool bTimeOut = RemainingRoundTime <= 0.0f;

    if (!bP1Dead && !bP2Dead && !bTimeOut)
    {
        return;
    }

    bRoundActive = false;
    RoundResetDelayTimer = 2.6f;

    // Dramatic KO slow-mo
    UGameplayStatics::SetGlobalTimeDilation(GetWorld(), 0.35f);

    const float P1Pct = Player1->CurrentHealth / FMath::Max(1.0f, Player1->MaxHealth);
    const float P2Pct = Player2->CurrentHealth / FMath::Max(1.0f, Player2->MaxHealth);

    if (P1Pct > P2Pct)
    {
        ++P1RoundsWon;
        OnRoundBanner.Broadcast(CurrentRound, FString::Printf(TEXT("%s WINS ROUND %d!"), *Player1->FighterConfig.DisplayName, CurrentRound));
    }
    else if (P2Pct > P1Pct)
    {
        ++P2RoundsWon;
        OnRoundBanner.Broadcast(CurrentRound, FString::Printf(TEXT("%s WINS ROUND %d!"), *Player2->FighterConfig.DisplayName, CurrentRound));
    }
    else
    {
        OnRoundBanner.Broadcast(CurrentRound, TEXT("DOUBLE K.O. — DRAW!"));
    }
}

void ASlaughterCombatGameMode::TriggerDynamicCombatLightFlash(const FVector& WorldLocation, const FLinearColor& LightColor, float Intensity)
{
    if (WorldManager)
    {
        WorldManager->TriggerCombatImpactLight(WorldLocation, LightColor, Intensity);
    }
}
