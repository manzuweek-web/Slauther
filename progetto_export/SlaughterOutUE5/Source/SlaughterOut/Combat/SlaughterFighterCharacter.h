#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterFighterCharacter.generated.h"

class USlaughterInputBufferComponent;
class ASubstitutionLogActor;
class UNiagaraSystem;
class UAnimMontage;
class UMaterialInstanceDynamic;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_ThreeParams(FOnFighterHitEvent, ASlaughterFighterCharacter*, Attacker, ASlaughterFighterCharacter*, Defender, const FSlaughterMoveData&, Move);
DECLARE_DYNAMIC_MULTICAST_DELEGATE_TwoParams(FOnFighterCalloutEvent, ASlaughterFighterCharacter*, Fighter, const FString&, CalloutText);

/**
 * Playable 3D Slaughter-boy fighter character for Unreal Engine 5 (Tekken 8 x Naruto Storm).
 * Uses native UE5 Z-Up centimeters (+X/+Y arena ground plane, +Z vertical launch/juggle).
 * Features:
 * - Deterministic 60 Hz frame-data state machine (Startup / Active / Recovery / Cancel Windows)
 * - Orbital 3D lateral Sidestep around opponent ("3D EVADE!" against linear attacks)
 * - Naruto-style 3D Substitution (4 recharging bars, usable in Hitstun/Launched, spawns 3D log decoy)
 * - 3D Homing Smoke/Chakra Dash Cancel (full XY + aerial tracking)
 * - Tripla Barra (Blue Slow-Mo Drive, Green Ultimate Overdrive, Smoke asymmetric character trait)
 */
UCLASS()
class SLAUGHTEROUT_API ASlaughterFighterCharacter : public ACharacter
{
    GENERATED_BODY()

public:
    ASlaughterFighterCharacter();

    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "SlaughterOut|Components")
    TObjectPtr<USlaughterInputBufferComponent> InputBuffer;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Combat")
    FName StartingFighterId = TEXT("01_nastysean");

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    FSlaughterFighterConfig FighterConfig;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    EFighterCombatState CombatState = EFighterCombatState::Idle;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    FSlaughterMetersState Meters;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    float CurrentHealth = 1000.0f;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    float MaxHealth = 1000.0f;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    int32 ComboCounter = 0;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    bool bStanceWeaponActive = false;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    int32 MishimaFlowStacks = 0;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    bool bPowerArmorActive = false;

    UPROPERTY(BlueprintReadOnly, Category = "SlaughterOut|Combat")
    TWeakObjectPtr<ASlaughterFighterCharacter> Opponent;

    /** Map AnimationTrigger (from Roster JSON) -> UE5 AnimMontage */
    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SlaughterOut|Animation")
    TMap<FName, TObjectPtr<UAnimMontage>> MoveMontageMap;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SlaughterOut|VFX")
    TSubclassOf<ASubstitutionLogActor> SubstitutionLogClass;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SlaughterOut|VFX")
    TObjectPtr<UNiagaraSystem> HitSparkNiagara;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SlaughterOut|VFX")
    TObjectPtr<UNiagaraSystem> ElectricBurstNiagara;

    UPROPERTY(EditDefaultsOnly, BlueprintReadOnly, Category = "SlaughterOut|VFX")
    TObjectPtr<UNiagaraSystem> ChakraDashTrailNiagara;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Movement")
    float WalkSpeedCmPerSec = 360.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Movement")
    float SidestepSpeedCmPerSec = 680.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Movement")
    float ChakraDashSpeedCmPerSec = 1480.0f;

    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "SlaughterOut|Movement")
    float ArenaRadiusLimitCm = 540.0f;

    UPROPERTY(BlueprintAssignable, Category = "SlaughterOut|Events")
    FOnFighterHitEvent OnHitLanded;

    UPROPERTY(BlueprintAssignable, Category = "SlaughterOut|Events")
    FOnFighterCalloutEvent OnCombatCallout;

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    void InitializeFromRosterId(FName FighterId);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    void ResetForNewRound(const FVector& SpawnLocation, const FRotator& SpawnRotation);

    /** Deterministic 60 Hz combat frame step driven by ASlaughterCombatGameMode */
    void StepCombatFrame(float FixedDeltaTime);

    /** 3D orbital sidestep around opponent (-1 = left/in, +1 = right/out) */
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    bool TrySidestep3D(int32 DirectionSign);

    /** Naruto-style 3D Substitution escape (costs 1.0 of 4.0 bars, works during Hitstun/Launched) */
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    bool TrySubstitution3D();

    /** 3D Homing Smoke/Chakra Dash Cancel (homes across XY + aerial height) */
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    bool TryChakraDash3D();

    /** Activates Blue Bar Slow-Mo Drive or Green Bar Ultimate Overdrive */
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    bool TryActivateBlueSlowMo();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    bool TryActivateGreenOverdrive();

    /** Activates the fighter's asymmetric Smoke Bar trait (Mishima Flow / Stance / Overclock / Armor) */
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Combat")
    bool TryActivateUniqueSmokeTrait();

    /** Called by AnimNotifyState_SlaughterHitbox or frame window fallback */
    void SetMontageHitboxActive(bool bActive, FName SocketName, const FVector& OverrideHalfExtents, bool bUseOverride);
    void EvaluateActiveHitbox3D();

    /** Receives incoming hit from opponent and resolves High/Mid/Low guard, 3D Sidestep evade, Power Armor, Launch, and HitStop */
    void ReceiveIncomingHit(ASlaughterFighterCharacter* Attacker, const FSlaughterMoveData& Move, bool bJustFrameElectric);

    bool IsInSidestepEvadeWindow() const { return CombatState == EFighterCombatState::Sidestepping && SidestepFramesRemaining > 3; }
    bool IsAirborne() const;
    float GetFacingYawDegrees() const { return GetActorRotation().Yaw; }

protected:
    virtual void BeginPlay() override;

private:
    void FaceOpponentSmoothly(float DeltaTime, float InterpSpeed = 14.0f);
    void StartMove(const FSlaughterMoveData& Move, bool bJustFrameElectric);
    void UpdateActiveMoveFrame();
    void UpdateMetersAndTimers(float FixedDeltaTime);
    void UpdateMaterialFeedback(float FixedDeltaTime);
    void ClampToArenaBounds();
    bool CanActFreely() const;
    bool IsInMoveCancelWindow() const;

    bool bHasActiveMove = false;
    FSlaughterMoveData ActiveMove;
    bool bCurrentMoveJustFrame = false;
    bool bCurrentMoveHasConnected = false;
    int32 MoveElapsedFrames = 0;

    int32 StunFramesRemaining = 0;
    int32 HitStopFramesRemaining = 0;
    int32 SidestepFramesRemaining = 0;
    int32 SidestepDirSign = 0;
    int32 ChakraDashFramesRemaining = 0;

    bool bMontageHitboxActive = false;
    FName MontageHitboxSocket = NAME_None;
    FVector MontageHitboxOverrideExtents = FVector::ZeroVector;
    bool bUseMontageOverrideExtents = false;

    float HitFlashAlpha = 0.0f;

    UPROPERTY(Transient)
    TArray<TObjectPtr<UMaterialInstanceDynamic>> DynamicBodyMaterials;
};
