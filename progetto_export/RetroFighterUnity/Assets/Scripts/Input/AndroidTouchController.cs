using UnityEngine;
using UnityEngine.EventSystems;
using StreetRetroFighter.Core;

namespace StreetRetroFighter.Input
{
    /// <summary>
    /// Ergonomic multi-touch virtual fighting pad for Android.
    /// Converts screen-space virtual stick vectors into relative numpad directions (1..9)
    /// and feeds rising-edge button bitflags directly into FighterController.Input.
    /// </summary>
    public class AndroidTouchController : MonoBehaviour
    {
        [Header("Target")]
        public FighterController TargetFighter;
        public CombatManager CombatManager;

        [Header("Stick Tuning")]
        [Range(0.1f, 0.4f)] public float DeadZone = 0.22f;

        private Vector2 _stickVector;
        private CombatButton _heldButtons;

        public void SetStickInput(Vector2 normalizedInput)
        {
            _stickVector = normalizedInput;
        }

        public void SetButtonState(CombatButton button, bool isPressed)
        {
            if (isPressed)
                _heldButtons |= button;
            else
                _heldButtons &= ~button;
        }

        // UI Button hooks for Unity EventTrigger (PointerDown / PointerUp)
        public void OnLP(bool down)    => SetButtonState(CombatButton.LP, down);
        public void OnRP(bool down)    => SetButtonState(CombatButton.RP, down);
        public void OnLK(bool down)    => SetButtonState(CombatButton.LK, down);
        public void OnRK(bool down)    => SetButtonState(CombatButton.RK, down);
        public void OnBlue(bool down)  => SetButtonState(CombatButton.Blue, down);
        public void OnGreen(bool down)        => SetButtonState(CombatButton.Green, down);
        public void OnSmoke(bool down)        => SetButtonState(CombatButton.Smoke, down);
        public void OnSubstitution(bool down) => SetButtonState(CombatButton.Substitution, down);
        public void OnChakraDash(bool down)   => SetButtonState(CombatButton.ChakraDash, down);

        private void FixedUpdate()
        {
            if (TargetFighter == null || CombatManager == null)
                return;

            RelativeDirection dir = QuantizeRelativeDirection(_stickVector, TargetFighter.FacingSign);
            TargetFighter.Input.Push(CombatManager.CurrentFrame, dir, _heldButtons);
        }

        private RelativeDirection QuantizeRelativeDirection(Vector2 v, int facingSign)
        {
            if (v.magnitude < DeadZone)
                return RelativeDirection.Neutral;

            // Flip X when facing left so Forward (6) is always toward the opponent
            float rx = v.x * facingSign;
            float ry = v.y;

            int col = rx > 0.35f ? 1 : (rx < -0.35f ? -1 : 0);
            int row = ry > 0.35f ? 1 : (ry < -0.35f ? -1 : 0);

            if (row < 0)
                return col < 0 ? RelativeDirection.DownBack : (col > 0 ? RelativeDirection.DownForward : RelativeDirection.Down);
            if (row > 0)
                return col < 0 ? RelativeDirection.UpBack : (col > 0 ? RelativeDirection.UpForward : RelativeDirection.Up);

            return col < 0 ? RelativeDirection.Back : (col > 0 ? RelativeDirection.Forward : RelativeDirection.Neutral);
        }
    }
}
