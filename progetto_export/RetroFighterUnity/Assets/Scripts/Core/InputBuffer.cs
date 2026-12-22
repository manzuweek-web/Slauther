using System;

namespace StreetRetroFighter.Core
{
    /// <summary>
    /// Deterministic 60Hz ring buffer for directional motions and button inputs.
    /// Tuned with forgiving windows for Android touchscreen controls without sacrificing precision.
    /// </summary>
    public sealed class InputBuffer
    {
        public const int BufferCapacity = 24; // 400ms at 60 FPS

        private readonly InputFrame[] _frames = new InputFrame[BufferCapacity];
        private int _head = -1;
        private int _count = 0;

        public InputFrame Latest => _count > 0 ? _frames[_head] : default;

        public void Clear()
        {
            _head = -1;
            _count = 0;
            Array.Clear(_frames, 0, _frames.Length);
        }

        public void Push(int frameIndex, RelativeDirection direction, CombatButton heldButtons)
        {
            CombatButton prevHeld = _count > 0 ? _frames[_head].HeldButtons : CombatButton.None;
            CombatButton risingEdge = heldButtons & ~prevHeld;

            _head = (_head + 1) % BufferCapacity;
            _frames[_head] = new InputFrame
            {
                FrameIndex = frameIndex,
                Direction = direction,
                HeldButtons = heldButtons,
                PressedButtons = risingEdge
            };

            if (_count < BufferCapacity)
                _count++;
        }

        public InputFrame GetAgo(int framesAgo)
        {
            if (framesAgo < 0 || framesAgo >= _count)
                return default;

            int idx = (_head - framesAgo + BufferCapacity) % BufferCapacity;
            return _frames[idx];
        }

        /// <summary>
        /// Checks whether all bits of a button mask were pressed within the last windowFrames.
        /// </summary>
        public bool WasButtonPressed(CombatButton requiredButtons, int windowFrames = 6)
        {
            if (requiredButtons == CombatButton.None)
                return false;

            int limit = Math.Min(windowFrames, _count);
            CombatButton accumulated = CombatButton.None;

            for (int i = 0; i < limit; i++)
            {
                accumulated |= GetAgo(i).PressedButtons;
                if ((accumulated & requiredButtons) == requiredButtons)
                    return true;
            }

            return false;
        }

        /// <summary>
        /// Recognizes directional motions with Android-friendly roll tolerance.
        /// </summary>
        public bool MatchesMotion(MotionCommand motion, int windowFrames = 14)
        {
            if (motion == MotionCommand.None)
                return true;

            int limit = Math.Min(windowFrames, _count);
            if (limit == 0)
                return false;

            switch (motion)
            {
                case MotionCommand.Forward:
                    return Latest.Direction == RelativeDirection.Forward ||
                           Latest.Direction == RelativeDirection.UpForward;

                case MotionCommand.Back:
                    return Latest.Direction == RelativeDirection.Back ||
                           Latest.Direction == RelativeDirection.DownBack;

                case MotionCommand.DownForward:
                {
                    // Accept direct 3 (DownForward) OR a fast Down -> Forward roll within 8 frames
                    if (Latest.Direction == RelativeDirection.DownForward)
                        return true;

                    bool sawForward = false;
                    int rollLimit = Math.Min(8, limit);
                    for (int i = 0; i < rollLimit; i++)
                    {
                        var dir = GetAgo(i).Direction;
                        if (dir == RelativeDirection.DownForward)
                            return true;
                        if (!sawForward && dir == RelativeDirection.Forward)
                            sawForward = true;
                        else if (sawForward && dir == RelativeDirection.Down)
                            return true;
                    }
                    return false;
                }

                case MotionCommand.DoubleForward:
                {
                    // Detects Forward -> Neutral/Other -> Forward within windowFrames (e.g. -> ->)
                    int phase = 0; // 0: looking for most recent F, 1: looking for non-F gap, 2: looking for earlier F
                    for (int i = 0; i < limit; i++)
                    {
                        bool isFwd = GetAgo(i).Direction == RelativeDirection.Forward ||
                                     GetAgo(i).Direction == RelativeDirection.DownForward;

                        if (phase == 0 && isFwd) phase = 1;
                        else if (phase == 1 && !isFwd) phase = 2;
                        else if (phase == 2 && isFwd) return true;
                    }
                    return false;
                }

                case MotionCommand.QuarterCircleF:
                {
                    // Detects Down (2) -> DownForward (3) -> Forward (6)
                    int phase = 0;
                    for (int i = 0; i < limit; i++)
                    {
                        var dir = GetAgo(i).Direction;
                        if (phase == 0 && dir == RelativeDirection.Forward) phase = 1;
                        else if (phase == 1 && (dir == RelativeDirection.DownForward || dir == RelativeDirection.Down))
                        {
                            if (dir == RelativeDirection.Down) return true;
                            phase = 2;
                        }
                        else if (phase == 2 && dir == RelativeDirection.Down) return true;
                    }
                    return false;
                }

                default:
                    return false;
            }
        }
    }
}
