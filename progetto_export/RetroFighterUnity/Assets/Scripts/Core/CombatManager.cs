using System;
using UnityEngine;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Core
{
    /// <summary>
    /// Orchestrates the 60Hz deterministic 1v1 match loop:
    /// - Fixed-timestep accumulator
    /// - Selective Slow-Mo time dilation for Blue Bar combos
    /// - Asymmetric character combat system hooks (Super Armor, Arena Summons/Traps, Life-Steal)
    /// - Pushbox separation & auto-facing in wide Landscape framing
    /// </summary>
    public class CombatManager : MonoBehaviour
    {
        public const float FixedDelta = 1f / 60f;
        private const float MinSeparation = 0.95f;

        [Header("Fighters")]
        public FighterController Player1;
        public FighterController Player2;

        public int CurrentFrame { get; private set; }
        public int RoundTimerFrames { get; private set; } = 99 * 60;
        public int HitStopFrames { get; private set; }
        public int SlowMoFramesRemaining { get; private set; }
        public int SlowMoInstigatorId { get; private set; } = -1;

        public event Action<CombatEvent> OnCombatEvent;

        private float _accumulator;
        private readonly MoveDefinition _summonSyntheticMove = new MoveDefinition
        {
            Id = "summon_shadow_claw",
            DisplayName = "Artiglio del Sigillo",
            HitLevel = HitLevel.Mid,
            HitStunFrames = 26,
            BlockStunFrames = 14,
            HitStopFrames = 7,
            Pushback = 0.8f,
            SpecialEffect = SpecialMoveEffect.ShadowClawTrap
        };

        public void StartMatch(FighterProfileJson p1Profile, FighterProfileJson p2Profile)
        {
            CurrentFrame = 0;
            RoundTimerFrames = 99 * 60;
            HitStopFrames = 0;
            SlowMoFramesRemaining = 0;
            SlowMoInstigatorId = -1;

            Player1.Initialize(1, p1Profile, new Vector3(-2.1f, 0f, 0f), +1);
            Player2.Initialize(2, p2Profile, new Vector3(+2.1f, 0f, 0f), -1);

            Player1.OnMoveStarted += m => HandleMoveStarted(Player1, m);
            Player2.OnMoveStarted += m => HandleMoveStarted(Player2, m);
        }

        private void HandleMoveStarted(FighterController fighter, MoveDefinition move)
        {
            if (move.SpecialEffect == SpecialMoveEffect.ElasticSlowMo || move.UsesBlueBar)
            {
                SlowMoFramesRemaining = 42;
                SlowMoInstigatorId = fighter.PlayerId;
            }
        }

        private void Update()
        {
            _accumulator += Mathf.Min(Time.deltaTime, 0.05f);
            while (_accumulator >= FixedDelta)
            {
                _accumulator -= FixedDelta;
                StepSimulationFrame();
            }
        }

        public void StepSimulationFrame()
        {
            CurrentFrame++;

            if (HitStopFrames > 0)
            {
                HitStopFrames--;
                return;
            }

            float p1Scale = 1f;
            float p2Scale = 1f;

            if (SlowMoFramesRemaining > 0)
            {
                SlowMoFramesRemaining--;
                p1Scale = SlowMoInstigatorId == 1 ? 0.65f : 0.35f;
                p2Scale = SlowMoInstigatorId == 2 ? 0.65f : 0.35f;
            }

            UpdateAutoFacing();

            Player1.Tick60Hz(p1Scale, Player2);
            Player2.Tick60Hz(p2Scale, Player1);

            ResolvePushboxSeparation();
            ResolveHit(Player1, Player2);
            ResolveHit(Player2, Player1);
            ResolveSummonHit(Player1, Player2);
            ResolveSummonHit(Player2, Player1);

            if (RoundTimerFrames > 0 && Player1.State != FighterState.KO && Player2.State != FighterState.KO)
                RoundTimerFrames--;
        }

        private void UpdateAutoFacing()
        {
            if (Player1.State == FighterState.Idle || Player1.State == FighterState.WalkForward || Player1.State == FighterState.WalkBackward)
                Player1.FacingSign = Player2.SimPosition.x >= Player1.SimPosition.x ? +1 : -1;

            if (Player2.State == FighterState.Idle || Player2.State == FighterState.WalkForward || Player2.State == FighterState.WalkBackward)
                Player2.FacingSign = Player1.SimPosition.x >= Player2.SimPosition.x ? +1 : -1;
        }

        private void ResolvePushboxSeparation()
        {
            Vector3 diff = Player2.SimPosition - Player1.SimPosition;
            diff.y = 0f;
            float distXZ = diff.magnitude;
            if (distXZ < MinSeparation && Mathf.Abs(Player1.SimPosition.y - Player2.SimPosition.y) < 1.2f)
            {
                Vector3 dir = distXZ > 0.001f ? (diff / distXZ) : Vector3.right;
                float push = (MinSeparation - distXZ) * 0.5f;

                var p1 = Player1.SimPosition - dir * push;
                var p2 = Player2.SimPosition + dir * push;
                p1.x = Mathf.Clamp(p1.x, -6.5f, 6.5f); p1.z = Mathf.Clamp(p1.z, -2.4f, 2.4f);
                p2.x = Mathf.Clamp(p2.x, -6.5f, 6.5f); p2.z = Mathf.Clamp(p2.z, -2.4f, 2.4f);
                Player1.SimPosition = p1;
                Player2.SimPosition = p2;
            }
        }

        private void ResolveHit(FighterController attacker, FighterController defender)
        {
            if (defender.IsSubstitutionInvulnerable || !attacker.TryGetActiveHitbox(out Bounds hitbox))
                return;

            Bounds hurtbox = defender.GetWorldHurtbox();
            if (!hitbox.Intersects(hurtbox))
                return;

            MoveDefinition move = attacker.ActiveMove;
            bool isUnblockableThrow = move.SpecialEffect == SpecialMoveEffect.CommandThrow ||
                                      (move.SpecialEffect == SpecialMoveEffect.BloodGrappleDrain && !move.UsesBlueBar);
            bool blocked = !isUnblockableThrow && defender.IsBlockingHit(move.HitLevel);

            float statRatio = (0.85f + attacker.Profile.AttackStat * 0.08f) /
                              (0.85f + defender.Profile.DefenseStat * 0.06f);
            float systemMul = attacker.CombatSystem != null ? attacker.CombatSystem.GetDamageMultiplier(move) : 1.0f;
            float minScale = (move.UsesBlueBar || move.UsesGreenBar) ? 0.50f : 0.35f;
            float comboProration = Mathf.Max(minScale, 1f - defender.ComboCounter * 0.10f);

            int finalDamage = Mathf.Max(1, Mathf.RoundToInt(move.Damage * statRatio * systemMul * comboProration));

            if (blocked)
                attacker.ActiveMoveWasBlocked = true;
            else
                attacker.ActiveMoveHasHit = true;

            bool absorbedByArmor = defender.ApplyIncomingHit(move, attacker, finalDamage, blocked);
            attacker.Meters.OnDealHit(blocked);
            attacker.CombatSystem?.OnDealHit(move, defender, finalDamage, blocked);

            HitStopFrames = Mathf.Max(HitStopFrames, blocked ? Mathf.Max(2, move.HitStopFrames - 2) : move.HitStopFrames);

            int remainingAttackerFrames = Mathf.Max(0, move.TotalFrames - attacker.StateFrame);
            int stunApplied = blocked ? move.BlockStunFrames : move.HitStunFrames;

            OnCombatEvent?.Invoke(new CombatEvent
            {
                FrameIndex = CurrentFrame,
                AttackerId = attacker.PlayerId,
                DefenderId = defender.PlayerId,
                MoveId = move.Id,
                WasBlocked = blocked,
                AbsorbedByArmor = absorbedByArmor,
                DamageDealt = blocked ? 0 : finalDamage,
                FrameAdvantage = stunApplied - remainingAttackerFrames,
                Effect = move.SpecialEffect
            });
        }

        /// <summary>
        /// Resolves independent arena summons/traps owned by a character's unique system (e.g., Manuelito's Shadow Seal).
        /// </summary>
        private void ResolveSummonHit(FighterController attacker, FighterController defender)
        {
            if (attacker.CombatSystem == null) return;
            if (!attacker.CombatSystem.TryConsumeSummonAttack(out Bounds summonHitbox, out int dmg, out float launchY, out string label))
                return;

            if (!summonHitbox.Intersects(defender.GetWorldHurtbox()))
                return;

            _summonSyntheticMove.DisplayName = label;
            _summonSyntheticMove.Damage = dmg;
            _summonSyntheticMove.LaunchVelocityY = launchY;

            bool blocked = defender.IsBlockingHit(HitLevel.Mid);
            bool absorbed = defender.ApplyIncomingHit(_summonSyntheticMove, attacker, dmg, blocked);
            attacker.Meters.OnDealHit(blocked);
            attacker.CombatSystem.OnDealHit(_summonSyntheticMove, defender, dmg, blocked);
            HitStopFrames = Mathf.Max(HitStopFrames, 6);

            OnCombatEvent?.Invoke(new CombatEvent
            {
                FrameIndex = CurrentFrame,
                AttackerId = attacker.PlayerId,
                DefenderId = defender.PlayerId,
                MoveId = _summonSyntheticMove.Id,
                WasBlocked = blocked,
                AbsorbedByArmor = absorbed,
                DamageDealt = blocked ? 0 : dmg,
                FrameAdvantage = 18,
                Effect = SpecialMoveEffect.ShadowClawTrap
            });
        }
    }
}
