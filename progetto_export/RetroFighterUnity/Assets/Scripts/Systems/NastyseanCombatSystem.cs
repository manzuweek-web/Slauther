using UnityEngine;
using StreetRetroFighter.Core;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Systems
{
    /// <summary>
    /// 01 Nastysean — Sistema "Mishima Just-Frame & Elastic Rush":
    /// - Rapid Smoke Burn (1.8x): gains +15% rush speed while Smoke > 20%, enters Short Breath if empty.
    /// - Just-Frame Electric Timing: chaining within the first 4 frames of a cancel window empowers the strike (+25% dmg, +20 Smoke).
    /// - Elastic Reach (Rufy Style): Blue Slow-Mo move stretches reach dynamically (1.85x).
    /// - [STILE / FUMO]: "Respiro Rush" — spends 20 Blue to spike Smoke back to 75%.
    /// </summary>
    public sealed class NastyseanCombatSystem : CharacterCombatSystem
    {
        public override string SystemTitle => "MISHIMA FLOW";

        private bool _lastMoveJustFrame;
        private int _justFrameStreak;
        private float _drainPerSecond = 6.3f; // 3.5 * 1.8

        public override void OnInitialize(FighterController owner)
        {
            base.OnInitialize(owner);
            float mul = Mathf.Max(1.0f, owner.Profile.SmokeDrainMultiplier);
            _drainPerSecond = 3.5f * mul;
            _lastMoveJustFrame = false;
            _justFrameStreak = 0;
        }

        public override void OnTick60Hz(float dt, FighterController opponent)
        {
            // Nastysean loses Smoke Bar faster than every other fighter
            Owner.Meters.AddSmoke(-_drainPerSecond * dt);

            bool exhausted = Owner.Meters.SmokeMeter <= 1f;
            if (!Owner.IsInAttackState())
                Owner.Meters.RegenerateStamina(dt, exhausted ? 8f : 19f);
        }

        public override bool TryHandleUniqueAction(FighterController opponent, out string calloutMessage)
        {
            if (Owner.Meters.TrySpendBlue(20f))
            {
                Owner.Meters.SetSmoke(Mathf.Max(Owner.Meters.SmokeMeter + 45f, 75f));
                calloutMessage = "RESPIRO RUSH (+FUMO)!";
                return true;
            }
            calloutMessage = "SERVE 20 BARRA BLU!";
            return false;
        }

        public override void OnMoveStarted(MoveDefinition move, int cancelFrameOffset)
        {
            // Just-Frame Electric window: pressed within first 4 frames of the cancel window
            _lastMoveJustFrame = cancelFrameOffset >= 0 && cancelFrameOffset <= 4;
            if (_lastMoveJustFrame)
            {
                _justFrameStreak++;
                Owner.Meters.AddSmoke(20f);
            }
            else if (cancelFrameOffset < 0)
            {
                _justFrameStreak = 0;
            }
        }

        public override float GetMovementSpeedMultiplier()
        {
            if (Owner.Meters.SmokeMeter <= 1f) return 0.90f;
            return Owner.Meters.SmokeMeter >= 20f ? 1.15f : 1.0f;
        }

        public override float GetDamageMultiplier(MoveDefinition move)
        {
            float mul = 1.0f;
            if (_lastMoveJustFrame) mul += 0.25f;
            if (Owner.Meters.SmokeMeter >= 50f) mul += 0.08f;
            return mul;
        }

        public override float GetReachMultiplier(MoveDefinition move)
        {
            return move.SpecialEffect == SpecialMoveEffect.ElasticSlowMo ? 1.85f : 1.0f;
        }

        public override void OnDealHit(MoveDefinition move, FighterController defender, int damage, bool blocked)
        {
            Owner.Meters.AddSmoke(blocked ? 6f : 14f);
        }

        public override CharacterSystemHudData GetHudData()
        {
            bool rushActive = Owner.Meters.SmokeMeter >= 20f;
            string status = _lastMoveJustFrame
                ? $"JUST-FRAME x{_justFrameStreak}!"
                : (rushActive ? "RUSH +15% SPD" : "AFFANNO (CARICA FUMO!)");

            return new CharacterSystemHudData
            {
                SystemTitle = SystemTitle,
                StatusText = status,
                ResourceCurrent = _justFrameStreak,
                ResourceMax = 3,
                IsSpecialModeActive = _lastMoveJustFrame || rushActive
            };
        }
    }
}
