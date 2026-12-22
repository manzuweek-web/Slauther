#pragma once

#include "CoreMinimal.h"
#include "GameFramework/GameModeBase.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterCombatGameMode.generated.h"

class ASlaughterFighterCharacter;
class ANarutoTekkenCameraRig;
class ASlaughterWorldManager;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnRoundStateChanged, int32, RoundNumber, const FString&, BannerText);

/**
 * Core 60 Hz deterministic 3D fighting game manager for "The Slaughter~out!?".
 * Coordinates P1 vs P2 combat stepping, radial 3D XY pushbox separation, Best-of-3 rounds,
 * 99-second round timer, KO slow-motion, and real-time 3D combat impact light flashes.
 */
UCLASS()
class SLAUGHTEROUT_API ASlaughterCombatGameMode : public AGameModeBase
{
    GENERATED_BODY()

public:
    ASlaughterCombatGameMode();

    virtual void BeginPlay() override;
    virtual void Tick(float DeltaSeconds) override;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SlaughterOut|Match")
    TSubclassOf<ASlaughterFighterCharacter> FighterPawnClass;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Match")
    FName P1FighterId = TEXT("01_nastysean");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Match")
    FName P2FighterId = TEXT("03_sansqlv");

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Match")
    float PushboxMinDistanceCm = 86.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Match")
    float RoundDurationSeconds = 99.0f;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    TObjectPtr<ASlaughterFighterCharacter> Player1;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    TObjectPtr<ASlaughterFighterCharacter> Player2;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    TObjectPtr<ANarutoTekkenCameraRig> ActiveCameraRig;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    TObjectPtr<ASlaughterWorldManager> WorldManager;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    int32 CurrentRound = 1;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    int32 P1RoundsWon = 0;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    int32 P2RoundsWon = 0;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    float RemainingRoundTime = 99.0f;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Match")
    bool bTrainingModeActive = false;

    UPROPERTY(BlueprintAssignable, Category = "SlaughterOut|Events")
    FOnRoundStateChanged OnRoundBanner;

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Match")
    void StartMatch(FName InP1Id, FName InP2Id, bool bIsTraining = false);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Match")
    void StartNextRound();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|VFX")
    void TriggerDynamicCombatLightFlash(const FVector& WorldLocation, const FLinearColor& LightColor, float Intensity = 3.0f);

private:
    void StepFixedCombat60Hz(float FixedDt);
    void ResolveRadialPushboxSeparation3D();
    void CheckRoundEndConditions();

    static constexpr float FixedStepSec = 1.0f / 60.0f;
    float FixedAccumulator = 0.0f;
    bool bRoundActive = false;
    float RoundResetDelayTimer = 0.0f;
};
