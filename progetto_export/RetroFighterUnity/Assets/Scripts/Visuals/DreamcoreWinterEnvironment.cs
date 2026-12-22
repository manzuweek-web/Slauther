using UnityEngine;

namespace StreetRetroFighter.Visuals
{
    /// <summary>
    /// Drives the Modern High-Quality 3D Post-Nuclear Winter &amp; Dreamcore / Twin Peaks nocturnal atmosphere in Unity URP:
    /// - Real-time URP point/spot lights with subtle sodium streetlamp flicker and SlaughterHouse crimson pulse
    /// - Volumetric light cone material alpha/color sync (ModernVolumetricLight.shader)
    /// - Global PBR surface wetness sync (_Wetness) for rain-slick/wet stone &amp; marble reflections
    /// - Exponential atmospheric depth fog breathing &amp; wind-drifted nuclear winter snow particles
    /// </summary>
    public class DreamcoreWinterEnvironment : MonoBehaviour
    {
        [Header("Modern URP Real-Time Arena Lights")]
        public Light PrimaryStreetlampLight;
        public Light SlaughterHouseCrimsonLight;
        public float BaseStreetlampIntensity = 4.2f;
        public float BaseCrimsonIntensity = 2.8f;
        public Color StreetlampColor = new Color(1.0f, 0.74f, 0.38f, 1.0f);
        public Color TwinPeaksCrimsonColor = new Color(0.92f, 0.14f, 0.30f, 1.0f);
        [Range(0f, 0.25f)] public float LampFlickerAmount = 0.05f;

        [Header("Volumetric Beams & Wet PBR Surfaces")]
        public Renderer VolumetricConeRenderer;
        [Range(0f, 1f)] public float SurfaceWetness = 0.42f;
        public Material[] WetSurfaceMaterials;

        [Header("Post-Nuclear Winter Snow & Atmospheric Fog")]
        public ParticleSystem NuclearSnowParticles;
        public Color AtmosphericFogColor = new Color(0.06f, 0.08f, 0.16f, 1.0f);
        [Range(0.005f, 0.06f)] public float BaseFogDensity = 0.022f;
        public float BaseWindX = -1.65f;

        private static readonly int PropWetness = Shader.PropertyToID("_Wetness");
        private static readonly int PropVolColor = Shader.PropertyToID("_Color");

        private void Start()
        {
            RenderSettings.fog = true;
            RenderSettings.fogMode = FogMode.ExponentialSquared;
            RenderSettings.fogColor = AtmosphericFogColor;
            RenderSettings.fogDensity = BaseFogDensity;

            ApplyWetness();
        }

        private void Update()
        {
            float t = Time.time;
            float flicker = 1f + (Mathf.Sin(t * 23f) * 0.5f + Mathf.Sin(t * 53f) * 0.5f) * LampFlickerAmount;

            if (PrimaryStreetlampLight != null)
            {
                PrimaryStreetlampLight.color = StreetlampColor;
                PrimaryStreetlampLight.intensity = BaseStreetlampIntensity * flicker;
            }

            float crimsonPulse = 0.85f + 0.15f * Mathf.Sin(t * 1.8f);
            if (SlaughterHouseCrimsonLight != null)
            {
                SlaughterHouseCrimsonLight.color = TwinPeaksCrimsonColor;
                SlaughterHouseCrimsonLight.intensity = BaseCrimsonIntensity * crimsonPulse;
            }

            if (VolumetricConeRenderer != null && VolumetricConeRenderer.material != null)
            {
                Color c = StreetlampColor;
                c.a = 0.22f * flicker;
                VolumetricConeRenderer.material.SetColor(PropVolColor, c);
            }

            RenderSettings.fogDensity = BaseFogDensity * (1f + 0.08f * Mathf.Sin(t * 0.45f));

            if (NuclearSnowParticles != null)
            {
                var vel = NuclearSnowParticles.velocityOverLifetime;
                vel.enabled = true;
                vel.x = BaseWindX + Mathf.Sin(t * 0.6f) * 0.45f;
            }
        }

        public void SetWetness(float wetness)
        {
            SurfaceWetness = Mathf.Clamp01(wetness);
            ApplyWetness();
        }

        private void ApplyWetness()
        {
            if (WetSurfaceMaterials == null) return;
            foreach (var mat in WetSurfaceMaterials)
            {
                if (mat != null) mat.SetFloat(PropWetness, SurfaceWetness);
            }
        }
    }
}
