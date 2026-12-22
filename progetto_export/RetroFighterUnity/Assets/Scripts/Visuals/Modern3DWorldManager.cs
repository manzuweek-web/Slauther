using System;
using UnityEngine;

namespace StreetRetroFighter.Visuals
{
    public enum ArenaWorld3DId
    {
        PostNuclearWinterPlaza, // Parco Innevato Post-Nucleare / Shadow Slug Plaza (Bunker Slug -> SlaughterHouse)
        SlaughterHouseRedHall,  // Sala Rossa SlaughterHouse (Interno surreale Twin Peaks con pavimento marmoreo riflettente)
        OrbitalCorporateRooftop // Tetto Corporativo Orbital (Eliporto grattacielo notturno pioggia/neve ad alta quota)
    }

    [Serializable]
    public struct ArenaWorld3DProfile
    {
        public ArenaWorld3DId WorldId;
        public string DisplayName;
        public GameObject WorldRootPrefab;
        public Color AmbientSkyColor;
        public Color FogColor;
        public float FogDensity;
        public Color KeyLightColor;
        public Color AccentLightColor;
        [Range(0f, 1f)] public float FloorWetness;
        public bool EnableSnowParticles;
    }

    /// <summary>
    /// Manages switching between multiple high-detail 3D playable Arena Worlds in "The Slaughter~out!?",
    /// synchronizing real-time lighting, atmospheric fog, surface wetness reflections, and snow VFX.
    /// </summary>
    public class Modern3DWorldManager : MonoBehaviour
    {
        [Header("Configured 3D Worlds")]
        public ArenaWorld3DProfile[] Worlds;
        public Light KeyDirectionalLight;
        public Light AccentPointLight;
        public ParticleSystem WinterSnowSystem;
        public Material[] ArenaFloorMaterials;

        public ArenaWorld3DId ActiveWorld { get; private set; } = ArenaWorld3DId.PostNuclearWinterPlaza;
        public event Action<ArenaWorld3DId> OnWorldChanged;

        private static readonly int PropWetness = Shader.PropertyToID("_Wetness");

        private void Start()
        {
            LoadWorld(ActiveWorld);
        }

        public void CycleNextWorld()
        {
            int next = ((int)ActiveWorld + 1) % Enum.GetValues(typeof(ArenaWorld3DId)).Length;
            LoadWorld((ArenaWorld3DId)next);
        }

        public void LoadWorld(ArenaWorld3DId worldId)
        {
            ActiveWorld = worldId;
            if (Worlds == null) return;

            foreach (var w in Worlds)
            {
                bool active = w.WorldId == worldId;
                if (w.WorldRootPrefab != null)
                    w.WorldRootPrefab.SetActive(active);

                if (!active) continue;

                RenderSettings.ambientSkyColor = w.AmbientSkyColor;
                RenderSettings.fog = true;
                RenderSettings.fogMode = FogMode.ExponentialSquared;
                RenderSettings.fogColor = w.FogColor;
                RenderSettings.fogDensity = w.FogDensity;

                if (KeyDirectionalLight != null) KeyDirectionalLight.color = w.KeyLightColor;
                if (AccentPointLight != null) AccentPointLight.color = w.AccentLightColor;

                if (WinterSnowSystem != null)
                {
                    if (w.EnableSnowParticles) WinterSnowSystem.Play();
                    else WinterSnowSystem.Stop();
                }

                if (ArenaFloorMaterials != null)
                {
                    foreach (var mat in ArenaFloorMaterials)
                        if (mat != null) mat.SetFloat(PropWetness, w.FloorWetness);
                }
            }

            OnWorldChanged?.Invoke(worldId);
        }
    }
}
