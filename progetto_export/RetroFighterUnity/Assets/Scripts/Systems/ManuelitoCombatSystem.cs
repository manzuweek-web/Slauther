using UnityEngine;
using StreetRetroFighter.Core;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Systems
{
    /// <summary>
    /// 07 Manuelito El Cabron — Sistema "Grimorio Occulto (Sigilli d'Ombra & Grappling di Sangue)":
    /// - Setplay / Puppet + Grappler hybrid:
    ///   1. First [STILE / FUMO] press (25 Smoke): summons a persistent Shadow Seal on the arena floor near the opponent (6s).
    ///   2. Second [STILE / FUMO] press: detonates the Seal into an independent Shadow Claw pillar, launching & applying Curse Stacks (max 3).
    ///   3. Blood Grapple / Soul Grip hits consume Curse Stacks to drain massive HP (30% up to 55% life-steal!).
    /// </summary>
    public sealed class ManuelitoCombatSystem : CharacterCombatSystem
    {
        public override string SystemTitle => "GRIMORIO OCCULTO";

        private const int MaxCurseStacks = 3;
        private bool _sealActive;
        private Vector3 _sealWorldPos;
        private int _sealFramesRemaining;
        private bool _pendingDetonation;
        private int _curseStacks;

        public override void OnInitialize(FighterController owner)
        {
            base.OnInitialize(owner);
            _sealActive = false;
            _sealFramesRemaining = 0;
            _pendingDetonation = false;
            _curseStacks = 0;
        }

        public override void OnTick60Hz(float dt, FighterController opponent)
        {
            if (!Owner.IsInAttackState())
                Owner.Meters.RegenerateStamina(dt, 16f);

            // Dark Smoke slowly condenses up to 65% passively
            if (Owner.Meters.SmokeMeter < 65f)
                Owner.Meters.AddSmoke(2.4f * dt);

            if (_sealActive)
            {
                _sealFramesRemaining--;
                if (_sealFramesRemaining <= 0)
                    _sealActive = false;
            }
        }

        public override bool TryHandleUniqueAction(FighterController opponent, out string calloutMessage)
        {
            if (_sealActive)
            {
                // Detonate the arena Shadow Seal independently!
                _pendingDetonation = true;
                _sealActive = false;
                calloutMessage = "ARTIGLIO DEL SIGILLO!";
                return true;
            }

            if (!Owner.Meters.TrySpendSmoke(25f))
            {
                calloutMessage = "SERVE 25 FUMO OCCULTO!";
                return false;
            }

            // Place Shadow Seal right under or slightly ahead of the opponent
            float targetX = Mathf.Lerp(Owner.SimPosition.x + Owner.FacingSign * 1.8f, opponent.SimPosition.x, 0.75f);
            _sealWorldPos = new Vector3(Mathf.Clamp(targetX, -6.0f, 6.0f), 0f, 0f);
            _sealActive = true;
            _sealFramesRemaining = 360; // 6 seconds
            calloutMessage = "SIGILLO D'OMBRA EVOCATO!";
            return true;
        }

        public override bool TryConsumeSummonAttack(out Bounds worldHitbox, out int damage, out float launchY, out string moveLabel)
        {
            if (!_pendingDetonation)
                return base.TryConsumeSummonAttack(out worldHitbox, out damage, out launchY, out moveLabel);

            _pendingDetonation = false;
            worldHitbox = new Bounds(_sealWorldPos + new Vector3(0f, 1.1f, 0f), new Vector3(1.6f, 2.2f, 1.2f));
            damage = 75 + _curseStacks * 15;
            launchY = 7.5f;
            moveLabel = "Artiglio del Sigillo";
            return true;
        }

        public override float GetDamageMultiplier(MoveDefinition move)
        {
            if (move.SpecialEffect == SpecialMoveEffect.BloodGrappleDrain && _curseStacks > 0)
                return 1.0f + _curseStacks * 0.12f;
            return 1.0f;
        }

        public override void OnDealHit(MoveDefinition move, FighterController defender, int damage, bool blocked)
        {
            Owner.Meters.AddSmoke(blocked ? 5f : 11f);
            if (blocked) return;

            if (move.SpecialEffect == SpecialMoveEffect.ShadowClawTrap)
            {
                _curseStacks = Mathf.Min(MaxCurseStacks, _curseStacks + 1);
            }
            else if (move.SpecialEffect == SpecialMoveEffect.BloodGrappleDrain)
            {
                // Consume Curse Stacks for amplified Blood Life-Steal!
                float drainRatio = 0.30f + _curseStacks * 0.08f; // up to 54% life-steal
                int heal = Mathf.RoundToInt(damage * drainRatio);
                Owner.Heal(heal);
                _curseStacks = 0;
            }
        }

        public override CharacterSystemHudData GetHudData()
        {
            string status = _sealActive
                ? $"SIGILLO ATTIVO ({(_sealFramesRemaining / 60f):0.0}s) • MALED. {_curseStacks}/3"
                : $"MALEDIZIONI {_curseStacks}/{MaxCurseStacks} • [STILE] EVOCA";

            return new CharacterSystemHudData
            {
                SystemTitle = SystemTitle,
                StatusText = status,
                ResourceCurrent = _curseStacks,
                ResourceMax = MaxCurseStacks,
                IsSpecialModeActive = _sealActive || _curseStacks > 0,
                HasArenaEntity = _sealActive,
                ArenaEntityPos = _sealWorldPos
            };
        }
    }
}
