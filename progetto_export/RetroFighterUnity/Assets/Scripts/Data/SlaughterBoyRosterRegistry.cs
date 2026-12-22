using System.Collections.Generic;
using UnityEngine;

namespace StreetRetroFighter.Data
{
    /// <summary>
    /// Official 7-Slot Registry for the 7 Slaughter-boy rappers who survived
    /// the post-nuclear winter inside the secret Bunker Slug.
    /// Loads slots 01..07 cleanly from Assets/Resources/Roster/.
    /// </summary>
    public static class SlaughterBoyRosterRegistry
    {
        public const int TotalSlaughterBoys = 7;

        public static readonly string[] OfficialSlotResourcePaths =
        {
            "Roster/01_nastysean",
            "Roster/02_slot_slaughterboy",
            "Roster/03_sansqlv",
            "Roster/04_slot_slaughterboy",
            "Roster/05_aledez",
            "Roster/06_slot_slaughterboy",
            "Roster/07_manuelito"
        };

        public static List<FighterProfileJson> LoadAllSevenSlots()
        {
            var result = new List<FighterProfileJson>(TotalSlaughterBoys);
            foreach (string path in OfficialSlotResourcePaths)
            {
                var profile = FighterDataAsset.LoadFromResources(path);
                if (profile != null)
                    result.Add(profile);
            }
            return result;
        }

        public static List<FighterProfileJson> LoadPlayableRoster()
        {
            var all = LoadAllSevenSlots();
            return all.FindAll(p => p != null && !p.IsPlaceholderSlot && p.IsUnlocked);
        }
    }
}
