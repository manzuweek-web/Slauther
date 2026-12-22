using UnityEngine;

namespace StreetRetroFighter.Android
{
    /// <summary>
    /// Enforces Landscape orientation (Orizzontale) and deterministic 60 FPS lock on Android devices.
    /// Attach to the Boot/GameManager object in the first scene.
    /// </summary>
    public class LandscapeOrientationSetup : MonoBehaviour
    {
        [Header("Android Display Settings")]
        public int TargetFrameRate = 60;
        public bool AllowAutoRotateLandscape = true;

        private void Awake()
        {
            // Lock strictly to horizontal orientation (16:9 / 20:9 wide footsies & dual-thumb ergonomics)
            Screen.autorotateToPortrait = false;
            Screen.autorotateToPortraitUpsideDown = false;
            Screen.autorotateToLandscapeLeft = true;
            Screen.autorotateToLandscapeRight = AllowAutoRotateLandscape;
            Screen.orientation = AllowAutoRotateLandscape
                ? ScreenOrientation.AutoRotation
                : ScreenOrientation.LandscapeLeft;

            // Keep screen awake during matches and cap cleanly at 60Hz
            Screen.sleepTimeout = SleepTimeout.NeverSleep;
            QualitySettings.vSyncCount = 0;
            Application.targetFrameRate = TargetFrameRate;
        }
    }
}
