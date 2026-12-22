#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Data/SlaughterFighterTypes.h"
#include "NarutoTekkenCameraRig.generated.h"

class UCameraComponent;
class ASlaughterFighterCharacter;

/**
 * Dynamic 3D Fighting & Exploration Camera Rig for Unreal Engine 5.
 * Smoothly blends between:
 * - AutoHybrid: Tekken 8 technical side framing at close range <-> Naruto Storm 3/4 depth framing on dash/warp/juggle
 * - Tekken3DClassic: Orbital side-angle camera rotating cleanly around the XY fighting axis during 3D sidesteps
 * - NarutoStorm3D: Over-the-shoulder depth tracking behind P1 looking through P2
 * - SelectTurntable3D: Interactive 360-degree character showcase orbit
 * - NuovoMondoThirdPerson: Open-world third-person exploration camera
 */
UCLASS()
class SLAUGHTEROUT_API ANarutoTekkenCameraRig : public AActor
{
    GENERATED_BODY()

public:
    ANarutoTekkenCameraRig();

    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<USceneComponent> RigRoot;

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Camera")
    TObjectPtr<UCameraComponent> CameraComponent;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Mode")
    ECameraMode3D CameraMode = ECameraMode3D::AutoHybrid;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Tuning")
    float BaseFOV = 46.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Tuning")
    float ActionDashFOV = 54.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Tuning")
    float PositionInterpSpeed = 8.5f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Tuning")
    float RotationInterpSpeed = 11.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Camera|Turntable")
    float TurntableYawDegrees = 0.0f;

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Camera")
    void SetTrackedFighters(ASlaughterFighterCharacter* InP1, ASlaughterFighterCharacter* InP2);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Camera")
    void CycleCombatCameraMode();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Camera")
    void AddTurntableDragYaw(float DeltaDegrees);

private:
    TWeakObjectPtr<ASlaughterFighterCharacter> P1;
    TWeakObjectPtr<ASlaughterFighterCharacter> P2;
};
