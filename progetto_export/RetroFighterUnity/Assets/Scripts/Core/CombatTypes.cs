using System;
using UnityEngine;

namespace StreetRetroFighter.Core
{
    /// <summary>
    /// 4-limb Tekken-inspired attack layout plus the 3 resource/signature actions.
    /// Smoke/Style triggers each fighter's unique asymmetric combat system.
    /// </summary>
    [Flags]
    public enum CombatButton : uint
    {
        None         = 0,
        LP           = 1 << 0, // Left Punch (Tekken 4-Limb)
        RP           = 1 << 1, // Right Punch
        LK           = 1 << 2, // Left Kick
        RK           = 1 << 3, // Right Kick
        Blue         = 1 << 4, // Barra Blu (Slow-Mo Drive)
        Green        = 1 << 5, // Barra Verde (Overdrive / Ougi)
        Smoke        = 1 << 6, // [STILE / FUMO] — Character-Unique Combat System Action
        Substitution = 1 << 7, // [SOST.] — Naruto Kawarimi Substitution Teleport Behind Rival
        ChakraDash   = 1 << 8  // [SCATTO] — Naruto Storm Homing Smoke Dash / Juggle Cancel
    }

    public enum RelativeDirection : byte
    {
        DownBack    = 1,
        Down        = 2,
        DownForward = 3,
        Back        = 4,
        Neutral     = 5,
        Forward     = 6,
        UpBack      = 7,
        Up          = 8,
        UpForward   = 9
    }

    public enum MotionCommand : byte
    {
        None           = 0,
        Forward        = 1,
        DownForward    = 2,
        DoubleForward  = 3,
        QuarterCircleF = 4,
        Back           = 5
    }

    public enum HitLevel : byte
    {
        High = 0,
        Mid  = 1,
        Low  = 2
    }

    public enum FighterState : byte
    {
        Idle,
        WalkForward,
        WalkBackward,
        Crouch,
        DashForward,
        DashBackward,
        ChakraDash,      // Naruto Storm homing Smoke Dash (neutral or juggle cancel)
        AttackStartup,
        AttackActive,
        AttackRecovery,
        BlockStunHigh,
        BlockStunLow,
        HitStun,
        Launched,
        Knockdown,
        WakeUp,
        KO
    }

    public enum SmokeTraitType : byte
    {
        FastDrainRushdown = 0, // 01 Nastysean: Just-Frame Electric & Elastic Flow
        StreetAdrenaline  = 1, // 03 SansQlv: Dual Stance CQC / Arma + Super Armor
        ComaAwakening     = 2, // 05 Aledez: Gun Kata 6-Shot Ammo + Risveglio dal Coma 10s
        OccultSoulDrain   = 3  // 07 Manuelito: Arena Shadow Seals + Blood Grapple Life-Steal
    }

    public enum SpecialMoveEffect : byte
    {
        None               = 0,
        ElectricShock      = 1,  // Nastysean Mishima spark & Just-Frame bonus
        ElasticSlowMo      = 2,  // Nastysean Gomu-Gomu elastic reach in Slow-Mo
        OverdriveLauncher  = 3,  // Green Bar multi-hit launcher
        GuardBreak         = 4,  // SansQlv heavy weapon Guard Crush
        EnergyBeam         = 5,  // Aledez Precision Beam / Laser projectile
        ShadowClawTrap     = 6,  // Manuelito shadow claw + Curse Stack
        BloodGrappleDrain  = 7,  // Manuelito vampiric life-steal throw/grip
        CommandThrow       = 8,  // Unblockable Judo Seoi-Nage / Powerbomb / Hurricanrana
        ArmoredStrike      = 9,  // SansQlv built-in Super Armor boot/lariat
        BackflipEvadeShot  = 10, // Aledez evasive Ginga backflip + angled shot
        PullSnare          = 11, // Manuelito negative-pushback Shadow Tendril pull
        HomingCursedOrb    = 12, // Manuelito belt goat-skull purple orb projectile
        GroundSpikeErupt   = 13  // Manuelito Necro ground eruption beneath rival
    }

    [Serializable]
    public struct InputFrame
    {
        public int FrameIndex;
        public RelativeDirection Direction;
        public CombatButton HeldButtons;
        public CombatButton PressedButtons;
    }

    [Serializable]
    public struct HitboxVolume
    {
        public Vector3 LocalCenter;
        public Vector3 HalfExtents;
    }

    /// <summary>
    /// Character-specific HUD payload rendered below each player's meters in Android Landscape layout.
    /// Zero heap allocations when updated at 60Hz.
    /// </summary>
    [Serializable]
    public struct CharacterSystemHudData
    {
        public string SystemTitle;      // e.g. "GUN KATA", "ARMA DA STRADA", "MISHIMA FLOW", "SIGILLO OSCURO"
        public string StatusText;       // e.g. "AMMO 6/6", "CROWBAR [ARMOR]", "JUST-FRAME!", "SIGILLO ATTIVO"
        public int ResourceCurrent;     // e.g. bullets left, weapon durability, curse stacks
        public int ResourceMax;         // e.g. 6, 4, 3
        public bool IsSpecialModeActive;// Highlights HUD in gold/neon (Coma Awakening, Weapon Drawn, Seal Armed)
        public bool HasArenaEntity;     // True when Manuelito's Shadow Seal is placed on the stage
        public Vector3 ArenaEntityPos;  // World position of summoned trap/entity
    }

    [Serializable]
    public struct CombatEvent
    {
        public int FrameIndex;
        public int AttackerId;
        public int DefenderId;
        public string MoveId;
        public bool WasBlocked;
        public bool AbsorbedByArmor;
        public int DamageDealt;
        public int FrameAdvantage;
        public SpecialMoveEffect Effect;
    }
}
