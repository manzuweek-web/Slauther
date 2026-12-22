#pragma once

#include "CoreMinimal.h"
#include "Components/ActorComponent.h"
#include "Data/SlaughterFighterTypes.h"
#include "SlaughterInputBufferComponent.generated.h"

/** Snapshot of one 60 Hz fighting-game input frame (Numpad 1..9 + action bitmasks) */
USTRUCT(BlueprintType)
struct FSlaughterInputFrame
{
    GENERATED_BODY()

    /** Numpad notation relative to opponent facing (1..9, 5=neutral) */
    UPROPERTY(BlueprintReadOnly, Category = "Input")
    uint8 DirectionNumpad = 5;

    /** Raw bitmask of ESlaughterButtonMask pressed on this exact frame */
    UPROPERTY(BlueprintReadOnly, Category = "Input")
    int32 PressedButtonsMask = 0;

    /** Held buttons mask */
    UPROPERTY(BlueprintReadOnly, Category = "Input")
    int32 HeldButtonsMask = 0;

    /** -1 = sidestep left/in, +1 = sidestep right/out, 0 = none */
    UPROPERTY(BlueprintReadOnly, Category = "Input")
    int32 SidestepRequest = 0;

    UPROPERTY(BlueprintReadOnly, Category = "Input")
    bool bSubstitutionPressed = false;

    UPROPERTY(BlueprintReadOnly, Category = "Input")
    bool bChakraDashPressed = false;

    UPROPERTY(BlueprintReadOnly, Category = "Input")
    bool bThrowPressed = false;
};

/**
 * Deterministic 12-frame fighting-game input ring buffer supporting Enhanced Input (Gamepad/Keyboard)
 * and Android Landscape Dual-Thumb Touch overlays, including Just-Frame Electric (2-frame window)
 * and Tekken/Naruto Storm directional motion detection.
 */
UCLASS(ClassGroup = (SlaughterOut), meta = (BlueprintSpawnableComponent))
class SLAUGHTEROUT_API USlaughterInputBufferComponent : public UActorComponent
{
    GENERATED_BODY()

public:
    USlaughterInputBufferComponent();

    static constexpr int32 BufferCapacity = 16;

    /** Called by Enhanced Input or Android Touch HUD before each 60 Hz combat step */
    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Input")
    void SetDirectionalInput(FVector2D StickAxis, bool bFacingRight);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Input")
    void QueueButtonPress(ESlaughterButtonMask Button);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Input")
    void SetButtonHeld(ESlaughterButtonMask Button, bool bIsHeld);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Input")
    void QueueSidestep(int32 DirectionSign);

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Input")
    void QueueSubstitution();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Input")
    void QueueChakraDash();

    UFUNCTION(BlueprintCallable, Category = "SlaughterOut|Input")
    void QueueThrow();

    /** Commits staged inputs into the 60 Hz ring buffer and clears one-frame edge triggers */
    void CommitCombatFrame();

    const FSlaughterInputFrame& GetCurrentFrame() const { return CurrentFrame; }

    /** Checks whether a required motion (Neutral, Forward, d/f, QCF, Mishima Crouch Dash) occurred within WindowFrames */
    bool CheckMotionInHistory(EInputMotionType Motion, int32 WindowFrames = 12) const;

    /** True if d/f and RP (or LP) were pressed within 2 frames for Tekken Just-Frame Electric (+25% damage) */
    bool IsJustFrameElectricWindow() const;

    /** True if opponent-away direction (4 or 1) is currently held */
    bool IsHoldingBackGuard() const;

    /** True if low direction (1, 2, or 3) is currently held */
    bool IsHoldingCrouch() const;

    /** Evaluates best matching move from fighter's move list (longest chain & special priority first) */
    const FSlaughterMoveData* ResolveBestMove(
        const FSlaughterFighterConfig& Config,
        const FSlaughterMetersState& Meters,
        FName CurrentMoveId,
        bool bInCancelWindow) const;

private:
    const FSlaughterInputFrame& GetFrameAgo(int32 FramesAgo) const;

    TArray<FSlaughterInputFrame> RingBuffer;
    int32 WriteIndex = 0;

    FSlaughterInputFrame StagedFrame;
    FSlaughterInputFrame CurrentFrame;
};
