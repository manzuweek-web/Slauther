using System;
using System.Collections.Generic;
using UnityEngine;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Modes
{
    /// <summary>
    /// Official 8 Main Menu modes of "The Slaughter~out!?" (Modern High-Quality 3D Action Fighter).
    /// Each mode activates distinct gameplay rules while sharing the unified modern 3D PBR character core.
    /// </summary>
    public enum SlaughterOutMode
    {
        SchermataIniziale,          // Main Title & Tactical Hub
        NuovoMondo,                 // ~Nuovo Mondo~ (Open 3D World exploration: Bunker Slug -> SlaughterHouse)
        StoryMode,                  // Story Mode (7 Slaughter-boy post-nuclear winter campaign)
        AnticoTorneoShadowSlug,     // Antico torneo Shadow Slug (Modern 1v1 3D Fighting Tournament)
        StanzaAllenamento,          // Stanza dell'allenamento (Training Lab: Hitboxes, Frame Data, Dummy/Guard/AI)
        MinigameOnline,             // Minigame online (Multiplayer / Co-op 3D challenges)
        AlbumTrofei,                // Album, trofei, e altra roba da collezione
        Impostazioni,               // Quality 720p/1080p/Ultra HDR, PBR Bloom, Rim, Audio, Touch HUD
        IdMe                        // • Id|me (Player Profile & Online Slug Tag)
    }

    [Serializable]
    public class PlayerIdMeProfile
    {
        public string SlugTag = "SLUG-PLAYER-01";
        public string OnlineCode = "SLG#2099-WINTER";
        public string FavoriteFighterId = "01_nastysean";
        public int MatchesPlayed;
        public int TournamentWins;
        public int TotalKOs;
        public int BestComboHits;
        public List<string> UnlockedTrophies = new List<string>();
        public List<string> UnlockedAlbumTracks = new List<string>
        {
            "01 - Bunker Slug Intro (Master #01)",
            "02 - Neon Snow Over SlaughterHouse"
        };
    }

    [Serializable]
    public struct ModeMetadata
    {
        public SlaughterOutMode Mode;
        public string MenuLabel;
        public string GenreTag;
        public string Description;
    }

    /// <summary>
    /// Central controller for switching between the 8 hybrid 3D game modes of
    /// "The Slaughter~out!?", persisting the "• Id|me" profile,
    /// and unlocking Album & Trophy collectibles across modes.
    /// </summary>
    public class SlaughterOutGameModeManager : MonoBehaviour
    {
        public const string GameTitle = "The Slaughter~out!?";
        public const string SettingTagline = "Inverno Post-Nucleare • 7 Slaughter-boy • Mondi 3D PBR";

        public SlaughterOutMode CurrentMode { get; private set; } = SlaughterOutMode.SchermataIniziale;
        public PlayerIdMeProfile PlayerProfile = new PlayerIdMeProfile();

        [Header("Training Room Flags (Stanza dell'allenamento)")]
        public bool ShowHitboxesInTraining = true;
        public bool AutoRefillMetersInTraining = true;
        public string SelectedP1Id = "01_nastysean";
        public string SelectedP2Id = "03_sansqlv";

        public event Action<SlaughterOutMode> OnModeChanged;
        public event Action<string> OnTrophyUnlocked;

        public static readonly ModeMetadata[] OfficialMenuEntries =
        {
            new ModeMetadata
            {
                Mode = SlaughterOutMode.NuovoMondo,
                MenuLabel = "~Nuovo Mondo~",
                GenreTag = "Mondi 3D Open-Hub & Avventura",
                Description = "Esplora in terza persona 3D il perimetro innevato del Bunker Slug, la SlaughterHouse e il Tetto Corporativo."
            },
            new ModeMetadata
            {
                Mode = SlaughterOutMode.StoryMode,
                MenuLabel = "Story Mode",
                GenreTag = "Campagna Cinematografica 3D",
                Description = "Segui i 7 rapper sopravvissuti all'apocalisse nucleare nel bunker segreto Slug."
            },
            new ModeMetadata
            {
                Mode = SlaughterOutMode.AnticoTorneoShadowSlug,
                MenuLabel = "Antico torneo Shadow Slug",
                GenreTag = "Picchiaduro 3D Moderno 1v1",
                Description = "Torneo 3D in arene ad alta qualità con 4 arti Tekken, Sostituzione 3D, Sidestep Z e sistemi asimmetrici unici."
            },
            new ModeMetadata
            {
                Mode = SlaughterOutMode.StanzaAllenamento,
                MenuLabel = "Stanza dell'allenamento",
                GenreTag = "Training Lab 3D 60Hz",
                Description = "Testa combo 3D, Frame Data, Hitbox/Hurtbox e meccaniche uniche contro Dummy, Guard o CPU."
            },
            new ModeMetadata
            {
                Mode = SlaughterOutMode.MinigameOnline,
                MenuLabel = "Minigame online",
                GenreTag = "Multiplayer 3D Co-op",
                Description = "Sfide veloci online e co-op in mondi 3D contro ondate di mutanti e prove a tempo."
            },
            new ModeMetadata
            {
                Mode = SlaughterOutMode.AlbumTrofei,
                MenuLabel = "Album, trofei, e altra roba da collezione",
                GenreTag = "Collezione & Lore",
                Description = "Schede dei 7 Slaughter-boy, trofei sbloccati, tracce rap e documenti della SlaughterHouse."
            },
            new ModeMetadata
            {
                Mode = SlaughterOutMode.Impostazioni,
                MenuLabel = "Impostazioni",
                GenreTag = "Grafica HD/Ultra HDR • Audio • Touch",
                Description = "Configura qualità 3D PBR (720p / 1080p / Ultra HDR), Bloom HDR, illuminazione, audio e pad Android."
            },
            new ModeMetadata
            {
                Mode = SlaughterOutMode.IdMe,
                MenuLabel = "• Id|me",
                GenreTag = "Profilo & Slug ID",
                Description = "Personalizza il tuo Slug Tag, consulta vittorie, K.O. e miglior combo."
            }
        };

        public void EnterMode(SlaughterOutMode nextMode)
        {
            CurrentMode = nextMode;
            OnModeChanged?.Invoke(nextMode);
        }

        public bool TryUnlockTrophy(string trophyId)
        {
            if (string.IsNullOrEmpty(trophyId) || PlayerProfile.UnlockedTrophies.Contains(trophyId))
                return false;

            PlayerProfile.UnlockedTrophies.Add(trophyId);
            OnTrophyUnlocked?.Invoke(trophyId);
            return true;
        }

        public void RecordMatchOutcome(bool playerWon, int maxComboHits)
        {
            PlayerProfile.MatchesPlayed++;
            if (playerWon)
            {
                PlayerProfile.TournamentWins++;
                PlayerProfile.TotalKOs++;
                TryUnlockTrophy("TROPHY_FIRST_KO");
            }
            if (maxComboHits > PlayerProfile.BestComboHits)
                PlayerProfile.BestComboHits = maxComboHits;
        }
    }
}
