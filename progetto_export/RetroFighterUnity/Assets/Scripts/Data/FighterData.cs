using System;
using System.Collections.Generic;
using UnityEngine;
using StreetRetroFighter.Core;

namespace StreetRetroFighter.Data
{
    [Serializable]
    public class MoveDefinition
    {
        public string Id;
        public string DisplayName;
        public string Notation;            // e.g. "LP, RP, RK + [BLU]"
        public string StyleTag;            // e.g. "Mishima/Boxe", "Rufy Style"
        public string Description;

        [Header("Input Trigger")]
        public MotionCommand RequiredMotion;
        public CombatButton RequiredButtons;
        public string RequiredPreviousMoveId; // Empty for starter moves, MoveId for combo chains

        [Header("Meter Costs")]
        public bool UsesBlueBar;
        public bool UsesGreenBar;
        public float SmokeCost;

        [Header("Frame Data (60 FPS)")]
        public int StartupFrames = 8;
        public int ActiveFrames = 4;
        public int RecoveryFrames = 14;
        public int CancelWindowStart = 10;
        public int CancelWindowEnd = 22;

        [Header("Impact Properties")]
        public HitLevel HitLevel = HitLevel.Mid;
        public int Damage = 12;
        public int HitStunFrames = 18;
        public int BlockStunFrames = 10;
        public int HitStopFrames = 5;
        public float Pushback = 1.1f;
        public float LaunchVelocityY = 0f;
        public float ForwardAdvance = 0.6f;

        [Header("Special & Visual")]
        public SpecialMoveEffect SpecialEffect = SpecialMoveEffect.None;
        public string AnimationTrigger;
        public HitboxVolume Hitbox;

        public int TotalFrames => StartupFrames + ActiveFrames + RecoveryFrames;
    }

    [Serializable]
    public class FighterProfileJson
    {
        public string Id;
        public int RosterNumber;
        public string DisplayName;
        public string Archetype;
        public string[] FightingStyles;

        // 1..5 stat scale displayed in the Modern 3D Character Select HUD
        public int AttackStat;
        public int DefenseStat;
        public int StaminaStat;

        public SmokeTraitType SmokeTrait;
        public float SmokeDrainMultiplier = 1.0f;
        public string SmokeNote;

        public string PrimaryColorHex;
        public string AccentColorHex;

        // 7 Slaughter-boy Roster Slot Metadata (Bunker Slug / SlaughterHouse)
        public bool IsUnlocked = true;
        public bool IsPlaceholderSlot = false;
        public string BunkerBio = "";
        public string SignatureStage = "Bunker Slug — Parco Invernale";

        public List<MoveDefinition> Moves = new List<MoveDefinition>();
    }

    /// <summary>
    /// Unity ScriptableObject wrapper allowing designers to tweak characters in Inspector
    /// or import/export directly from JSON files under Assets/Resources/Roster/.
    /// </summary>
    [CreateAssetMenu(fileName = "NewFighterData", menuName = "StreetRetroFighter/Fighter Data")]
    public class FighterDataAsset : ScriptableObject
    {
        public FighterProfileJson Profile = new FighterProfileJson();

        public static FighterProfileJson LoadFromResources(string resourcePath)
        {
            TextAsset jsonAsset = Resources.Load<TextAsset>(resourcePath);
            if (jsonAsset == null)
            {
                Debug.LogError($"[FighterDataAsset] Missing roster JSON at Resources/{resourcePath}");
                return null;
            }
            return JsonUtility.FromJson<FighterProfileJson>(jsonAsset.text);
        }
    }
}
