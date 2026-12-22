using UnityEngine;
using StreetRetroFighter.Data;
using StreetRetroFighter.Systems;

namespace StreetRetroFighter.Core
{
    /// <summary>
    /// Base class for asymmetric per-character combat systems.
    /// Every fighter owns a dedicated subclass defining unique mechanics, stances,
    /// custom ammo/traps/armor, damage/reach modifiers, and Landscape HUD widgets.
    /// </summary>
    public abstract class CharacterCombatSystem
    {
        protected FighterController Owner { get; private set; }

        public abstract string SystemTitle { get; }

        public virtual void OnInitialize(FighterController owner)
        {
            Owner = owner;
        }

        public virtual void OnTick60Hz(float dt, FighterController opponent) { }

        /// <summary>
        /// Invoked when the player presses [STILE / FUMO].
        /// Returns true if a unique system action was executed.
        /// </summary>
        public abstract bool TryHandleUniqueAction(FighterController opponent, out string calloutMessage);

        /// <summary>
        /// Allows a fighter's system to gate moves (e.g., ammo check) or trigger stance changes.
        /// </summary>
        public virtual bool CanStartMove(MoveDefinition move) => true;

        /// <summary>
        /// Triggered as soon as a move begins. cancelFrameOffset >= 0 when chained during a cancel window.
        /// </summary>
        public virtual void OnMoveStarted(MoveDefinition move, int cancelFrameOffset) { }

        public virtual float GetMovementSpeedMultiplier() => 1.0f;
        public virtual float GetDamageMultiplier(MoveDefinition move) => 1.0f;
        public virtual float GetReachMultiplier(MoveDefinition move) => 1.0f;
        public virtual float GetRecoveryMultiplier(MoveDefinition move) => 1.0f;
        public virtual float GetChipDamageMultiplier(MoveDefinition move) => 1.0f;

        /// <summary>
        /// Returns true if the fighter absorbs the incoming hit without entering HitStun (e.g., SansQlv Weapon Super Armor).
        /// </summary>
        public virtual bool TryAbsorbHitWithArmor(MoveDefinition incomingMove, int damage) => false;

        /// <summary>
        /// Optional extra hitbox owned by an independent arena summon (e.g., Manuelito's Shadow Seal detonation).
        /// </summary>
        public virtual bool TryConsumeSummonAttack(out Bounds worldHitbox, out int damage, out float launchY, out string moveLabel)
        {
            worldHitbox = default;
            damage = 0;
            launchY = 0f;
            moveLabel = null;
            return false;
        }

        public virtual void OnDealHit(MoveDefinition move, FighterController defender, int damage, bool blocked) { }
        public virtual void OnTakeHit(MoveDefinition move, FighterController attacker, int damage, bool blocked) { }

        public abstract CharacterSystemHudData GetHudData();
    }

    public static class CharacterCombatSystemFactory
    {
        public static CharacterCombatSystem Create(SmokeTraitType trait)
        {
            return trait switch
            {
                SmokeTraitType.FastDrainRushdown => new NastyseanCombatSystem(),
                SmokeTraitType.StreetAdrenaline  => new SansQlvCombatSystem(),
                SmokeTraitType.ComaAwakening     => new AledezCombatSystem(),
                SmokeTraitType.OccultSoulDrain   => new ManuelitoCombatSystem(),
                _ => new NastyseanCombatSystem()
            };
        }
    }
}
