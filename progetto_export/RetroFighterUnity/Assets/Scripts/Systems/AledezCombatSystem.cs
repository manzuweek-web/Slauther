using UnityEngine;
using StreetRetroFighter.Core;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Systems
{
    /// <summary>
    /// 05 Aledez — Sistema "Gun Kata 6-Shot Magazine & Risveglio dal Coma (10s)":
    /// - Maintains a 6-round tactical magazine used by Gun Kata / Precision Beam attacks for extended range & power.
    /// - Landing acrobatic Capoeira/Kickboxing kicks (LK/RK) automatically reloads +2 rounds & charges Smoke.
    /// - [STILE / FUMO]:
    ///   - At 100% Smoke: triggers 10 seconds (600 frames) of "RISVEGLIO DAL COMA"
    ///     (infinite ammo, infinite stamina, +25% damage, 0.5x recovery, +22% speed!).
    ///   - Below 100% Smoke: executes Tactical Reload (+3 rounds, +10 Smoke).
    /// </summary>
    public sealed class AledezCombatSystem : CharacterCombatSystem
    {
        public override string SystemTitle => "GUN KATA";

        public const int MaxAmmo = 6;
        private int _ammo;
        private int _comaFramesRemaining;

        public bool IsComaAwakeningActive => _comaFramesRemaining > 0;
        public int Ammo => _ammo;

        public override void OnInitialize(FighterController owner)
        {
            base.OnInitialize(owner);
            _ammo = MaxAmmo;
            _comaFramesRemaining = 0;
        }

        public override void OnTick60Hz(float dt, FighterController opponent)
        {
            if (IsComaAwakeningActive)
            {
                _comaFramesRemaining--;
                _ammo = MaxAmmo;
                Owner.Meters.RegenerateStamina(dt, 0f, infinite: true);
                Owner.Meters.SetSmoke((_comaFramesRemaining / 600f) * MeterSystem.MaxMeter);
                return;
            }

            if (!Owner.IsInAttackState())
                Owner.Meters.RegenerateStamina(dt, 14f);

            // Steady tactical focus charges Smoke toward 100%
            Owner.Meters.AddSmoke(2.4f * dt);
        }

        public override bool TryHandleUniqueAction(FighterController opponent, out string calloutMessage)
        {
            // Signature rule from user mockup: "Se la barra del fumo e piena puoi attivare per 10s la modalita risveglio dal coma"
            if (Owner.Meters.SmokeMeter >= 99.5f && !IsComaAwakeningActive)
            {
                _comaFramesRemaining = 600; // 10 seconds at 60 FPS
                _ammo = MaxAmmo;
                calloutMessage = "RISVEGLIO DAL COMA (10s)!";
                return true;
            }

            if (_ammo < MaxAmmo)
            {
                _ammo = Mathf.Min(MaxAmmo, _ammo + 3);
                Owner.Meters.AddSmoke(10f);
                calloutMessage = $"RICARICA TATTICA ({_ammo}/{MaxAmmo})";
                return true;
            }

            calloutMessage = $"FUMO {Mathf.FloorToInt(Owner.Meters.SmokeMeter)}% (SERVE 100% PER COMA)";
            return false;
        }

        private bool IsGunMove(MoveDefinition move)
        {
            return (move.RequiredButtons & (CombatButton.LP | CombatButton.RP)) != 0 ||
                   move.SpecialEffect == SpecialMoveEffect.EnergyBeam;
        }

        private bool IsAcrobaticKick(MoveDefinition move)
        {
            return (move.RequiredButtons & (CombatButton.LK | CombatButton.RK)) != 0 && !move.UsesBlueBar;
        }

        public override void OnMoveStarted(MoveDefinition move, int cancelFrameOffset)
        {
            if (IsGunMove(move) && !IsComaAwakeningActive && _ammo > 0)
            {
                _ammo--;
            }
        }

        public override float GetMovementSpeedMultiplier()
        {
            return IsComaAwakeningActive ? 1.24f : 1.06f;
        }

        public override float GetDamageMultiplier(MoveDefinition move)
        {
            if (IsComaAwakeningActive) return 1.25f;
            if (IsGunMove(move)) return _ammo > 0 ? 1.15f : 0.85f;
            return 1.0f;
        }

        public override float GetReachMultiplier(MoveDefinition move)
        {
            if (IsComaAwakeningActive && IsGunMove(move)) return 1.45f;
            if (IsGunMove(move) && _ammo > 0) return 1.30f;
            return 1.0f;
        }

        public override float GetRecoveryMultiplier(MoveDefinition move)
        {
            // Hyper cancel flow during Risveglio dal Coma
            return IsComaAwakeningActive ? 0.50f : 1.0f;
        }

        public override void OnDealHit(MoveDefinition move, FighterController defender, int damage, bool blocked)
        {
            if (IsComaAwakeningActive) return;

            if (IsAcrobaticKick(move))
            {
                // Acrobatic Capoeira / Kickboxing hits reload the magazine and pump Smoke!
                _ammo = Mathf.Min(MaxAmmo, _ammo + 2);
                Owner.Meters.AddSmoke(blocked ? 8f : 18f);
            }
            else
            {
                Owner.Meters.AddSmoke(blocked ? 5f : 12f);
            }
        }

        public override CharacterSystemHudData GetHudData()
        {
            string status = IsComaAwakeningActive
                ? $"COMA AWAKENING {(_comaFramesRemaining / 60f):0.0}s!"
                : (Owner.Meters.SmokeMeter >= 99.5f
                    ? "FUMO 100%! PREMI [STILE]!"
                    : $"AMMO {_ammo}/{MaxAmmo}");

            return new CharacterSystemHudData
            {
                SystemTitle = SystemTitle,
                StatusText = status,
                ResourceCurrent = _ammo,
                ResourceMax = MaxAmmo,
                IsSpecialModeActive = IsComaAwakeningActive || Owner.Meters.SmokeMeter >= 99.5f
            };
        }
    }
}
