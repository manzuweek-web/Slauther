#include "Camera/NarutoTekkenCameraRig.h"
#include "Combat/SlaughterFighterCharacter.h"
#include "Camera/CameraComponent.h"

ANarutoTekkenCameraRig::ANarutoTekkenCameraRig()
{
    PrimaryActorTick.bCanEverTick = true;

    RigRoot = CreateDefaultSubobject<USceneComponent>(TEXT("RigRoot"));
    SetRootComponent(RigRoot);

    CameraComponent = CreateDefaultSubobject<UCameraComponent>(TEXT("CameraComponent"));
    CameraComponent->SetupAttachment(RigRoot);
    CameraComponent->SetFieldOfView(BaseFOV);
    CameraComponent->bConstrainAspectRatio = false;
}

void ANarutoTekkenCameraRig::SetTrackedFighters(ASlaughterFighterCharacter* InP1, ASlaughterFighterCharacter* InP2)
{
    P1 = InP1;
    P2 = InP2;
}

void ANarutoTekkenCameraRig::CycleCombatCameraMode()
{
    switch (CameraMode)
    {
    case ECameraMode3D::AutoHybrid:
        CameraMode = ECameraMode3D::Tekken3DClassic;
        break;
    case ECameraMode3D::Tekken3DClassic:
        CameraMode = ECameraMode3D::NarutoStorm3D;
        break;
    default:
        CameraMode = ECameraMode3D::AutoHybrid;
        break;
    }
}

void ANarutoTekkenCameraRig::AddTurntableDragYaw(float DeltaDegrees)
{
    TurntableYawDegrees = FMath::Fmod(TurntableYawDegrees + DeltaDegrees, 360.0f);
}

void ANarutoTekkenCameraRig::Tick(float DeltaSeconds)
{
    Super::Tick(DeltaSeconds);

    if (!P1.IsValid())
    {
        return;
    }

    const FVector P1Loc = P1->GetActorLocation();
    const FVector P2Loc = P2.IsValid() ? P2->GetActorLocation() : (P1Loc + FVector(220.0f, 0.0f, 0.0f));

    FVector DesiredLoc = GetActorLocation();
    FVector LookTarget = (P1Loc + P2Loc) * 0.5f + FVector(0.0f, 0.0f, 115.0f);
    float DesiredFOV = BaseFOV;

    if (CameraMode == ECameraMode3D::SelectTurntable3D)
    {
        const float Rad = FMath::DegreesToRadians(TurntableYawDegrees);
        const float Radius = 290.0f;
        DesiredLoc = P1Loc + FVector(FMath::Cos(Rad) * Radius, FMath::Sin(Rad) * Radius, 140.0f);
        LookTarget = P1Loc + FVector(0.0f, 0.0f, 108.0f);
        DesiredFOV = 42.0f;
    }
    else if (CameraMode == ECameraMode3D::NuovoMondoThirdPerson)
    {
        const FVector BackDir = -P1->GetActorForwardVector().GetSafeNormal2D();
        DesiredLoc = P1Loc + BackDir * 360.0f + FVector(0.0f, 0.0f, 175.0f);
        LookTarget = P1Loc + P1->GetActorForwardVector().GetSafeNormal2D() * 140.0f + FVector(0.0f, 0.0f, 118.0f);
        DesiredFOV = 56.0f;
    }
    else
    {
        // Combat framing across full 3D XY plane + vertical Z juggle elevation
        const FVector Delta = P2Loc - P1Loc;
        const float Sep2D = FMath::Clamp(Delta.Size2D(), 140.0f, 760.0f);
        const FVector FightAxis = (Delta.SizeSquared2D() > 16.0f) ? Delta.GetSafeNormal2D() : FVector(1.0f, 0.0f, 0.0f);
        const FVector SideAxis = FVector::CrossProduct(FVector::UpVector, FightAxis).GetSafeNormal2D();
        const float MidZ = FMath::Max(P1Loc.Z, P2Loc.Z) * 0.45f + FMath::Min(P1Loc.Z, P2Loc.Z) * 0.55f;

        // Tekken 3D side position
        const float TekkenDist = FMath::Clamp(275.0f + Sep2D * 0.62f, 340.0f, 640.0f);
        const FVector TekkenCam = (P1Loc + P2Loc) * 0.5f - SideAxis * TekkenDist + FVector(0.0f, 0.0f, 150.0f + (MidZ - 90.0f) * 0.35f);

        // Naruto Storm 3/4 behind-P1 position
        const FVector NarutoCam = P1Loc - FightAxis * 265.0f - SideAxis * 165.0f + FVector(0.0f, 0.0f, 170.0f + (MidZ - 90.0f) * 0.45f);

        float StormAlpha = 0.0f;
        if (CameraMode == ECameraMode3D::NarutoStorm3D)
        {
            StormAlpha = 1.0f;
        }
        else if (CameraMode == ECameraMode3D::AutoHybrid)
        {
            const bool bDynamicAction = P1->CombatState == EFighterCombatState::ChakraDashHoming
                || P1->CombatState == EFighterCombatState::SubstitutionWarp
                || (P2.IsValid() && P2->CombatState == EFighterCombatState::Launched);
            const float DistFactor = FMath::GetMappedRangeValueClamped(FVector2D(260.0f, 540.0f), FVector2D(0.15f, 0.78f), Sep2D);
            StormAlpha = bDynamicAction ? FMath::Max(0.82f, DistFactor) : DistFactor;
            if (bDynamicAction)
            {
                DesiredFOV = ActionDashFOV;
            }
        }

        DesiredLoc = FMath::Lerp(TekkenCam, NarutoCam, StormAlpha);
        LookTarget = FMath::Lerp((P1Loc + P2Loc) * 0.5f, P2Loc, StormAlpha * 0.32f) + FVector(0.0f, 0.0f, 108.0f);
    }

    const FVector SmoothedLoc = FMath::VInterpTo(GetActorLocation(), DesiredLoc, DeltaSeconds, PositionInterpSpeed);
    const FRotator TargetRot = (LookTarget - SmoothedLoc).Rotation();
    const FRotator SmoothedRot = FMath::RInterpTo(GetActorRotation(), TargetRot, DeltaSeconds, RotationInterpSpeed);

    SetActorLocationAndRotation(SmoothedLoc, SmoothedRot);

    if (CameraComponent)
    {
        CameraComponent->SetFieldOfView(FMath::FInterpTo(CameraComponent->FieldOfView, DesiredFOV, DeltaSeconds, 7.5f));
    }
}
