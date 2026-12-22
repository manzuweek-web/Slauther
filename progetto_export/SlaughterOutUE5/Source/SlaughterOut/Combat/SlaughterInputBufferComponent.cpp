#include "Combat/SlaughterInputBufferComponent.h"

USlaughterInputBufferComponent::USlaughterInputBufferComponent()
{
    PrimaryComponentTick.bCanEverTick = false;
    RingBuffer.SetNum(BufferCapacity);
}

void USlaughterInputBufferComponent::SetDirectionalInput(FVector2D StickAxis, bool bFacingRight)
{
    const float ForwardVal = bFacingRight ? StickAxis.X : -StickAxis.X;
    const float UpVal = StickAxis.Y;

    int32 Col = 2; // 1=back, 2=neutral, 3=forward
    if (ForwardVal > 0.35f) Col = 3;
    else if (ForwardVal < -0.35f) Col = 1;

    int32 Row = 1; // 0=down(1..3), 1=mid(4..6), 2=up(7..9)
    if (UpVal > 0.45f) Row = 2;
    else if (UpVal < -0.35f) Row = 0;

    StagedFrame.DirectionNumpad = static_cast<uint8>(Row * 3 + Col);
}

void USlaughterInputBufferComponent::QueueButtonPress(ESlaughterButtonMask Button)
{
    const int32 Bit = static_cast<int32>(Button);
    StagedFrame.PressedButtonsMask |= Bit;
    StagedFrame.HeldButtonsMask |= Bit;
}

void USlaughterInputBufferComponent::SetButtonHeld(ESlaughterButtonMask Button, bool bIsHeld)
{
    const int32 Bit = static_cast<int32>(Button);
    if (bIsHeld)
    {
        StagedFrame.HeldButtonsMask |= Bit;
    }
    else
    {
        StagedFrame.HeldButtonsMask &= ~Bit;
    }
}

void USlaughterInputBufferComponent::QueueSidestep(int32 DirectionSign)
{
    StagedFrame.SidestepRequest = FMath::Clamp(DirectionSign, -1, 1);
}

void USlaughterInputBufferComponent::QueueSubstitution()
{
    StagedFrame.bSubstitutionPressed = true;
}

void USlaughterInputBufferComponent::QueueChakraDash()
{
    StagedFrame.bChakraDashPressed = true;
}

void USlaughterInputBufferComponent::QueueThrow()
{
    StagedFrame.bThrowPressed = true;
}

void USlaughterInputBufferComponent::CommitCombatFrame()
{
    CurrentFrame = StagedFrame;
    RingBuffer[WriteIndex] = CurrentFrame;
    WriteIndex = (WriteIndex + 1) % BufferCapacity;

    // Reset edge-triggered inputs while keeping held state & direction
    StagedFrame.PressedButtonsMask = 0;
    StagedFrame.SidestepRequest = 0;
    StagedFrame.bSubstitutionPressed = false;
    StagedFrame.bChakraDashPressed = false;
    StagedFrame.bThrowPressed = false;
}

const FSlaughterInputFrame& USlaughterInputBufferComponent::GetFrameAgo(int32 FramesAgo) const
{
    const int32 Clamped = FMath::Clamp(FramesAgo, 0, BufferCapacity - 1);
    const int32 Idx = (WriteIndex - 1 - Clamped + BufferCapacity * 4) % BufferCapacity;
    return RingBuffer[Idx];
}

bool USlaughterInputBufferComponent::CheckMotionInHistory(EInputMotionType Motion, int32 WindowFrames) const
{
    const int32 Limit = FMath::Clamp(WindowFrames, 1, BufferCapacity);
    const uint8 CurDir = CurrentFrame.DirectionNumpad;

    switch (Motion)
    {
    case EInputMotionType::Neutral:
        return true;

    case EInputMotionType::Forward:
        return CurDir == 6 || CurDir == 3 || CurDir == 9;

    case EInputMotionType::DownForward:
        for (int32 i = 0; i < FMath::Min(4, Limit); ++i)
        {
            if (GetFrameAgo(i).DirectionNumpad == 3) return true;
        }
        return false;

    case EInputMotionType::Down:
        return CurDir == 2 || CurDir == 1 || CurDir == 3;

    case EInputMotionType::Back:
        return CurDir == 4 || CurDir == 1 || CurDir == 7;

    case EInputMotionType::QuarterCircleFwd:
    {
        // Sequence: 2 -> 3 -> 6 within WindowFrames
        bool bFound6 = false, bFound3 = false;
        for (int32 i = 0; i < Limit; ++i)
        {
            const uint8 D = GetFrameAgo(i).DirectionNumpad;
            if (!bFound6 && D == 6) { bFound6 = true; }
            else if (bFound6 && !bFound3 && (D == 3 || D == 2)) { bFound3 = true; }
            else if (bFound3 && D == 2) { return true; }
        }
        return false;
    }

    case EInputMotionType::MishimaCrouchDash:
    {
        // Tekken Mishima wavedash: 6 -> (5) -> 2 -> 3
        bool bFound3 = false, bFound2 = false;
        for (int32 i = 0; i < Limit; ++i)
        {
            const uint8 D = GetFrameAgo(i).DirectionNumpad;
            if (!bFound3 && D == 3) { bFound3 = true; }
            else if (bFound3 && !bFound2 && D == 2) { bFound2 = true; }
            else if (bFound2 && D == 6) { return true; }
        }
        return false;
    }

    default:
        return false;
    }
}

bool USlaughterInputBufferComponent::IsJustFrameElectricWindow() const
{
    // True when d/f (3) became active within 2 frames of RP/LP press
    const int32 PunchBits = static_cast<int32>(ESlaughterButtonMask::LP) | static_cast<int32>(ESlaughterButtonMask::RP);
    if ((CurrentFrame.PressedButtonsMask & PunchBits) == 0)
    {
        return false;
    }
    const bool bDFNow = (CurrentFrame.DirectionNumpad == 3 || GetFrameAgo(1).DirectionNumpad == 3);
    const bool bDFWasNotHeldLong = (GetFrameAgo(2).DirectionNumpad != 3);
    return bDFNow && bDFWasNotHeldLong;
}

bool USlaughterInputBufferComponent::IsHoldingBackGuard() const
{
    return CurrentFrame.DirectionNumpad == 4 || CurrentFrame.DirectionNumpad == 1;
}

bool USlaughterInputBufferComponent::IsHoldingCrouch() const
{
    return CurrentFrame.DirectionNumpad == 1 || CurrentFrame.DirectionNumpad == 2 || CurrentFrame.DirectionNumpad == 3;
}

const FSlaughterMoveData* USlaughterInputBufferComponent::ResolveBestMove(
    const FSlaughterFighterConfig& Config,
    const FSlaughterMetersState& Meters,
    FName CurrentMoveId,
    bool bInCancelWindow) const
{
    // Combine buttons pressed within a crisp 3-frame simultaneous chord window (e.g. LP+RP or d/f+RK+BLU)
    int32 ChordMask = CurrentFrame.PressedButtonsMask;
    if (ChordMask == 0)
    {
        return nullptr;
    }
    ChordMask |= GetFrameAgo(1).PressedButtonsMask;
    ChordMask |= GetFrameAgo(2).PressedButtonsMask;

    const FSlaughterMoveData* BestMove = nullptr;
    int32 BestScore = -1;

    for (const FSlaughterMoveData& Move : Config.Moves)
    {
        // Chain / combo follow-up validation
        if (!Move.RequiredPreviousMoveId.IsNone())
        {
            if (!bInCancelWindow || CurrentMoveId != Move.RequiredPreviousMoveId)
            {
                continue;
            }
        }
        else if (!CurrentMoveId.IsNone() && !bInCancelWindow)
        {
            continue;
        }

        // Required button chord check
        if ((ChordMask & Move.RequiredButtonsMask) != Move.RequiredButtonsMask)
        {
            continue;
        }

        // Resource checks (Blue / Green / Smoke bars)
        if (Move.bUsesBlueBar && Meters.BlueBar < 50.0f && !Meters.bBlueSlowMoActive)
        {
            continue;
        }
        if (Move.bUsesGreenBar && Meters.GreenBar < 100.0f && !Meters.bGreenOverdriveActive)
        {
            continue;
        }
        if (Move.SmokeCost > 0.0f && Meters.SmokeBar < Move.SmokeCost)
        {
            continue;
        }

        // Motion check
        if (!CheckMotionInHistory(Move.RequiredMotion, 12))
        {
            continue;
        }

        // Priority scoring: chain follow-ups > Green Overdrive > Blue Slow-Mo > complex motion > chord count
        int32 Score = 0;
        if (!Move.RequiredPreviousMoveId.IsNone()) Score += 500;
        if (Move.bUsesGreenBar) Score += 300;
        if (Move.bUsesBlueBar) Score += 200;
        if (Move.SmokeCost > 0.0f) Score += 120;
        if (Move.RequiredMotion != EInputMotionType::Neutral) Score += 80 + static_cast<int32>(Move.RequiredMotion) * 10;
        Score += FMath::CountBits(static_cast<uint32>(Move.RequiredButtonsMask)) * 25;

        if (Score > BestScore)
        {
            BestScore = Score;
            BestMove = &Move;
        }
    }

    return BestMove;
}
