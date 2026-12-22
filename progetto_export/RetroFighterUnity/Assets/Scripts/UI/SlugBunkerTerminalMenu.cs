using System;
using UnityEngine;
using UnityEngine.UI;
using StreetRetroFighter.Modes;

namespace StreetRetroFighter.UI
{
    /// <summary>
    /// Modern 3D Main Menu UI Controller for "The Slaughter~out!?" (Slug Bunker Tactical Command Hub):
    /// - Sleek translucent tactical panel with emerald neon highlight bar (#78FF2B)
    /// - [Stanza Chiusa] locked training-room entry unlocked via Bunker Protocol override
    /// - [•] Id|me corner action beside Impostazioni
    /// - 3 interactive CLASSIFIED / TOP SECRET dossier cards
    /// - Twin 16-segment live telemetry bars & ARCADE MODE ACTIVE quick launch
    /// </summary>
    public class SlugBunkerTerminalMenu : MonoBehaviour
    {
        public enum ClassifiedFolderType
        {
            SlaughterHouseResearchFiles,
            SlugBunkerProtocol,
            TopSecretBunkerFile
        }

        [Serializable]
        public struct TerminalMenuSlot
        {
            public SlaughterOutMode TargetMode;
            public Image HighlightBar;
            public Text Label;
            public bool StartsLocked;
        }

        [Header("Core Binding")]
        public SlaughterOutGameModeManager ModeManager;

        [Header("Modern Tactical Hub Palette")]
        public Color ActiveBarColor   = new Color(0.47f, 1.00f, 0.17f, 1f); // #78FF2B
        public Color ActiveTextColor  = new Color(0.02f, 0.07f, 0.02f, 1f);
        public Color NormalTextColor  = new Color(0.86f, 0.96f, 0.88f, 1f);
        public Color LockedTextColor  = new Color(0.49f, 0.54f, 0.50f, 1f);

        [Header("Menu Rows (Index 1 = Story Mode active by default)")]
        public TerminalMenuSlot[] MenuSlots;
        public int SelectedIndex = 1;
        public bool IsClosedRoomUnlocked;

        [Header("Top-Right Twin 16-Segment Status Bars")]
        public Image[] TopBarSegments;    // 10 / 16 active by default
        public Image[] BottomBarSegments; //  9 / 16 active by default

        public event Action<ClassifiedFolderType> OnClassifiedFolderOpened;
        public event Action OnClosedRoomLockedAttempt;

        private void OnEnable()
        {
            RefreshTerminalVisuals();
        }

        public void MoveCursor(int delta)
        {
            if (MenuSlots == null || MenuSlots.Length == 0) return;
            SelectedIndex = (SelectedIndex + delta + MenuSlots.Length) % MenuSlots.Length;
            RefreshTerminalVisuals();
        }

        public void SelectIndex(int index)
        {
            if (MenuSlots == null || index < 0 || index >= MenuSlots.Length) return;
            SelectedIndex = index;
            RefreshTerminalVisuals();
            ConfirmSelection();
        }

        public void ConfirmSelection()
        {
            if (MenuSlots == null || SelectedIndex < 0 || SelectedIndex >= MenuSlots.Length) return;
            var slot = MenuSlots[SelectedIndex];

            if (slot.StartsLocked && !IsClosedRoomUnlocked)
            {
                OnClosedRoomLockedAttempt?.Invoke();
                return;
            }

            ModeManager?.EnterMode(slot.TargetMode);
        }

        public void OpenIdMeProfile()
        {
            ModeManager?.EnterMode(SlaughterOutMode.IdMe);
        }

        public void OpenClassifiedFolder(ClassifiedFolderType folder)
        {
            OnClassifiedFolderOpened?.Invoke(folder);
        }

        public void UnlockClosedRoom()
        {
            IsClosedRoomUnlocked = true;
            ModeManager?.TryUnlockTrophy("TROPHY_BUNKER_OVERRIDE");
            RefreshTerminalVisuals();
        }

        public void TriggerArcadeModeQuickStart()
        {
            ModeManager?.EnterMode(SlaughterOutMode.AnticoTorneoShadowSlug);
        }

        public void RefreshTerminalVisuals()
        {
            if (MenuSlots != null)
            {
                for (int i = 0; i < MenuSlots.Length; i++)
                {
                    bool isSelected = i == SelectedIndex;
                    bool isLocked = MenuSlots[i].StartsLocked && !IsClosedRoomUnlocked;

                    if (MenuSlots[i].HighlightBar != null)
                    {
                        MenuSlots[i].HighlightBar.enabled = isSelected;
                        MenuSlots[i].HighlightBar.color = ActiveBarColor;
                    }

                    if (MenuSlots[i].Label != null)
                    {
                        if (MenuSlots[i].StartsLocked)
                            MenuSlots[i].Label.text = isLocked ? "• [Stanza Chiusa]" : "• Stanza dell'allenamento";

                        MenuSlots[i].Label.color = isSelected
                            ? ActiveTextColor
                            : (isLocked ? LockedTextColor : NormalTextColor);
                    }
                }
            }

            ApplySegmentedBar(TopBarSegments, 10);
            ApplySegmentedBar(BottomBarSegments, 9);
        }

        private void ApplySegmentedBar(Image[] segments, int litCount)
        {
            if (segments == null) return;
            for (int i = 0; i < segments.Length; i++)
            {
                if (segments[i] == null) continue;
                segments[i].color = i < litCount ? ActiveBarColor : new Color(0f, 0f, 0f, 0f);
            }
        }
    }
}
