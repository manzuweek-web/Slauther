using UnityEngine;
using StreetRetroFighter.Core;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Systems
{
    /// <summary>
    /// 03 SansQlv — Sistema "Dual Stance CQC / Street Weapons & Super Armor":
    /// - [STILE / FUMO] toggles between Bare-Handed CQC (fast, high Smoke gain in close range)
    ///   and Street Weapon Drawn (Crowbar/Bat: +35% reach, +22% damage, Guard Crush chip, 1-Hit Super Armor!).
    /// - Weapon holds 4 durability charges; each heavy swing or absorbed armor hit consumes durability & Smoke.
    /// </summary>
    public sealed class SansQlvCombatSystem : CharacterCombatSystem
    {
        public override string SystemTitle => "STREET STANCE";

        private const int MaxWeaponCharges = 4;
        private bool _weaponDrawn;
        private int _weaponCharges;
        private bool _armorUsedThisMove;

        public bool IsWeaponDrawn => _weaponDrawn;

        public override void OnInitialize(FighterController owner)
        {
            base.OnInitialize(owner);
            _weaponDrawn = false;
            _weaponCharges = MaxWeaponCharges;
            _armorUsedThisMove = false;
        }

        public override void OnTick60Hz(float dt, FighterController opponent)
        {
            float dist = Mathf.Abs(Owner.SimPosition.x - opponent.SimPosition.x);
            if (!Owner.IsInAttackState())
                Owner.Meters.RegenerateStamina(dt, 16f);

            if (_weaponDrawn)
            {
                // Holding weapon slowly burns adrenaline; sheathes if empty
                Owner.Meters.AddSmoke(-1.6f * dt);
                if (Owner.Meters.SmokeMeter <= 1f || _weaponCharges <= 0)
                    _weaponDrawn = false;
            }
            else
            {
                // CQC Brawler stance gains Smoke naturally at close range
                Owner.Meters.AddSmoke((dist < 2.2f ? 4.2f : -0.8f) * dt);
            }
        }

        public override bool TryHandleUniqueAction(FighterController opponent, out string calloutMessage)
        {
            if (_weaponDrawn)
            {
                _weaponDrawn = false;
                calloutMessage = "STANCE: CQC MANI NUDE";
                return true;
            }

            if (Owner.Meters.SmokeMeter < 20f)
            {
                calloutMessage = "SERVE 20 FUMO PER L'ARMA!";
                return false;
            }

            _weaponDrawn = true;
            _weaponCharges = MaxWeaponCharges;
            calloutMessage = "ARMA ESTRATTA (SUPER ARMOR)!";
            return true;
        }

        public override void OnMoveStarted(MoveDefinition move, int cancelFrameOffset)
        {
            _armorUsedThisMove = false;
        }

        public override float GetMovementSpeedMultiplier()
        {
            return _weaponDrawn ? 0.92f : 1.10f;
        }

        public override float GetDamageMultiplier(MoveDefinition move)
        {
            return _weaponDrawn ? 1.22f : 1.0f;
        }

        public override float GetReachMultiplier(MoveDefinition move)
        {
            return _weaponDrawn ? 1.35f : 1.0f;
        }

        public override float GetChipDamageMultiplier(MoveDefinition move)
        {
            // Street Weapons shatter guards (Guard Crush)
            return _weaponDrawn ? 2.2f : 1.0f;
        }

        public override bool TryAbsorbHitWithArmor(MoveDefinition incomingMove, int damage)
        {
            if (_armorUsedThisMove)
                return false;

            if (Owner.State != FighterState.AttackStartup && Owner.State != FighterState.AttackActive)
                return false;

            // Overdrive Green launchers & throws break Super Armor
            if (incomingMove.UsesGreenBar || incomingMove.SpecialEffect == SpecialMoveEffect.CommandThrow)
                return false;

            // Built-in Armor on Bouncer Big Boot / Armored Lariat even bare-handed!
            bool innateArmorMove = Owner.ActiveMove != null &&
                                   Owner.ActiveMove.SpecialEffect == SpecialMoveEffect.ArmoredStrike;

            if (!innateArmorMove && (!_weaponDrawn || _weaponCharges <= 0))
                return false;

            _armorUsedThisMove = true;
            if (!innateArmorMove)
            {
                _weaponCharges--;
                Owner.Meters.TrySpendSmoke(14f);
                if (_weaponCharges <= 0)
                    _weaponDrawn = false;
            }

            return true;
        }

        public override void OnDealHit(MoveDefinition move, FighterController defender, int damage, bool blocked)
        {
            if (_weaponDrawn)
            {
                _weaponCharges = Mathf.Max(0, _weaponCharges - 1);
                if (_weaponCharges <= 0) _weaponDrawn = false;
            }
            else
            {
                Owner.Meters.AddSmoke(blocked ? 6f : 13f);
            }
        }

        public override void OnTakeHit(MoveDefinition move, FighterController attacker, int damage, bool blocked)
        {
            if (!blocked)
                Owner.Meters.AddSmoke(10f); // Street toughness builds adrenaline when brawling
        }

        public override CharacterSystemHudData GetHudData()
        {
            return new CharacterSystemHudData
            {
                SystemTitle = SystemTitle,
                StatusText = _weaponDrawn ? $"ARMA [{_weaponCharges}/{MaxWeaponCharges}] ARMOR" : "CQC MANI NUDE (+SPD)",
                ResourceCurrent = _weaponDrawn ? _weaponCharges : Mathf.FloorToInt(Owner.Meters.SmokeMeter / 25f),
                ResourceMax = MaxWeaponCharges,
                IsSpecialModeActive = _weaponDrawn
            };
        }
    }
}
