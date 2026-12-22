using UnityEngine;
using StreetRetroFighter.Core;

namespace StreetRetroFighter.Visuals
{
    public enum CameraPerspectiveMode
    {
        AutoHybrid,            // Tekken 3D neutral + Naruto Storm dynamic swoops on Substitution/Launcher/Super
        Tekken3DClassic,       // 3/4 Tekken 5 3D arena framing with dynamic Z-sidestep yaw orbit
        NarutoStorm3D,         // Naruto Ultimate Ninja Storm over-the-shoulder 3D arena lock-on camera
        SelectTurntable3D,     // 360-degree interactive character turntable on Bunker Slug pedestal
        NuovoMondoThirdPerson, // Third-person over-the-shoulder exploration in post-nuclear winter hub
        SlugBunkerCorridor     // Subtle breathing 3D corridor camera behind Slug Bunker Terminal menu
    }

    /// <summary>
    /// Dynamic 3D Camera Rig uniting Tekken 5 3D framing and Naruto Ultimate Ninja Storm
    /// over-the-shoulder arena swoops, with interactive 360-degree Select turntable & ~Nuovo Mondo~ follow.
    /// </summary>
    public class NarutoTekken3DCameraRig : MonoBehaviour
    {
        [Header("Targets")]
        public Camera TargetCamera;
        public CombatManager Combat;
        public Transform ExploreAvatar;
        public Transform SelectPedestalAnchor;

        [Header("Mode & Tuning")]
        public CameraPerspectiveMode Mode = CameraPerspectiveMode.AutoHybrid;
        public float SmoothSpeed = 8.5f;
        public float TekkenBaseDistance = 5.4f;
        public float NarutoShoulderBack = 3.2f;
        public float NarutoShoulderSide = 1.55f;

        private float _swoopTimer;
        private int _swoopSide = 1;
        private bool _swoopForceStorm;
        private float _shakeTimer;
        private float _shakeAmp;

        private void OnEnable()
        {
            if (Combat != null)
            {
                Combat.OnCombatEvent += HandleCombatEvent;
                if (Combat.Player1 != null) Combat.Player1.OnSubstitutionTriggered += _ => TriggerSwoop(0.42f, 1, true);
                if (Combat.Player2 != null) Combat.Player2.OnSubstitutionTriggered += _ => TriggerSwoop(0.42f, -1, true);
            }
        }

        private void OnDisable()
        {
            if (Combat != null)
                Combat.OnCombatEvent -= HandleCombatEvent;
        }

        public void CycleCombatCameraMode()
        {
            Mode = Mode switch
            {
                CameraPerspectiveMode.AutoHybrid => CameraPerspectiveMode.Tekken3DClassic,
                CameraPerspectiveMode.Tekken3DClassic => CameraPerspectiveMode.NarutoStorm3D,
                _ => CameraPerspectiveMode.AutoHybrid
            };
        }

        public void TriggerSwoop(float durationSec, int side, bool useStormAngle)
        {
            _swoopTimer = Mathf.Max(_swoopTimer, durationSec);
            _swoopSide = side >= 0 ? 1 : -1;
            _swoopForceStorm = useStormAngle;
        }

        public void TriggerShake(float durationSec, float amplitude)
        {
            _shakeTimer = Mathf.Max(_shakeTimer, durationSec);
            _shakeAmp = Mathf.Max(_shakeAmp, amplitude);
        }

        private void HandleCombatEvent(CombatEvent evt)
        {
            if (evt.WasBlocked) return;
            bool isBig = evt.DamageDealt >= 75 || evt.Effect == SpecialMoveEffect.ElasticSlowMo ||
                         evt.Effect == SpecialMoveEffect.AbyssalOverdrive || evt.Effect == SpecialMoveEffect.CommandThrow;
            if (isBig)
            {
                TriggerSwoop(0.55f, evt.AttackerId == 1 ? 1 : -1, true);
                TriggerShake(0.22f, 0.14f);
            }
        }

        private void LateUpdate()
        {
            if (TargetCamera == null) return;
            float dt = Time.deltaTime;
            if (_swoopTimer > 0f) _swoopTimer = Mathf.Max(0f, _swoopTimer - dt);

            Vector3 wantPos = transform.position;
            Vector3 wantTarget = Vector3.up;
            float wantFov = 44f;

            switch (Mode)
            {
                case CameraPerspectiveMode.SlugBunkerCorridor:
                    wantPos = new Vector3(-0.45f + Mathf.Sin(Time.time * 0.7f) * 0.22f, 0.22f + Mathf.Cos(Time.time * 0.5f) * 0.10f, 2.2f);
                    wantTarget = new Vector3(0.55f, 0.15f, -10.5f);
                    wantFov = 54f;
                    break;

                case CameraPerspectiveMode.SelectTurntable3D:
                    Vector3 ped = SelectPedestalAnchor != null ? SelectPedestalAnchor.position : Vector3.zero;
                    wantPos = ped + new Vector3(-0.72f, 1.48f, 3.65f);
                    wantTarget = ped + new Vector3(-0.78f, 1.02f, 0f);
                    wantFov = 40f;
                    break;

                case CameraPerspectiveMode.NuovoMondoThirdPerson:
                    Vector3 av = ExploreAvatar != null ? ExploreAvatar.position : Vector3.zero;
                    wantPos = new Vector3(av.x * 0.85f, 2.75f + av.y * 0.3f, av.z + 5.1f);
                    wantTarget = new Vector3(av.x, 1.15f + av.y * 0.5f, av.z - 1.2f);
                    wantFov = 48f;
                    break;

                default:
                    ComputeCombatCamera(out wantPos, out wantTarget, out wantFov);
                    break;
            }

            Vector3 shakeOffset = Vector3.zero;
            if (_shakeTimer > 0f)
            {
                _shakeTimer -= dt;
                shakeOffset = Random.insideUnitSphere * _shakeAmp;
            }

            float t = 1f - Mathf.Exp(-SmoothSpeed * dt);
            transform.position = Vector3.Lerp(transform.position, wantPos, t) + shakeOffset;
            Quaternion lookRot = Quaternion.LookRotation((wantTarget - transform.position).normalized, Vector3.up);
            transform.rotation = Quaternion.Slerp(transform.rotation, lookRot, t);
            TargetCamera.fieldOfView = Mathf.Lerp(TargetCamera.fieldOfView, wantFov, t);
        }

        private void ComputeCombatCamera(out Vector3 wantPos, out Vector3 wantTarget, out float wantFov)
        {
            Vector3 p1 = Combat != null && Combat.Player1 != null ? Combat.Player1.SimPosition : new Vector3(-1.9f, 0f, 0f);
            Vector3 p2 = Combat != null && Combat.Player2 != null ? Combat.Player2.SimPosition : new Vector3(+1.9f, 0f, 0f);

            Vector3 mid = (p1 + p2) * 0.5f;
            float dist = Vector3.Distance(new Vector3(p1.x, 0f, p1.z), new Vector3(p2.x, 0f, p2.z));
            float midY = 1.0f + Mathf.Max(p1.y, p2.y) * 0.38f;
            bool slowMo = Combat != null && Combat.SlowMoFramesRemaining > 0;

            bool useStorm = Mode == CameraPerspectiveMode.NarutoStorm3D ||
                            (Mode == CameraPerspectiveMode.AutoHybrid && _swoopTimer > 0f && _swoopForceStorm);

            if (useStorm)
            {
                Vector3 dir = (p2 - p1); dir.y = 0f;
                if (dir.sqrMagnitude < 0.001f) dir = Vector3.right;
                dir.Normalize();
                Vector3 right = new Vector3(-dir.z, 0f, dir.x);
                float backD = Mathf.Clamp(NarutoShoulderBack + dist * 0.28f, 2.8f, 4.5f);
                float sideD = Mode == CameraPerspectiveMode.NarutoStorm3D ? NarutoShoulderSide : (_swoopSide * NarutoShoulderSide);
                wantPos = p1 - dir * backD + right * sideD + Vector3.up * (1.95f + p1.y * 0.35f);
                wantTarget = Vector3.Lerp(p1, p2, 0.62f) + Vector3.up * midY;
                wantFov = _swoopTimer > 0f ? 43f : 48f;
            }
            else
            {
                // Tekken 5 3D perspective framing that smoothly orbits along yaw when fighters sidestep on Z!
                float orbitYaw = Mathf.Clamp((p2.z - p1.z) * 0.28f, -0.52f, 0.52f);
                float radius = Mathf.Clamp(TekkenBaseDistance + dist * 0.55f, 4.8f, 7.8f) * (slowMo ? 0.86f : 1.0f);
                wantPos = new Vector3(
                    mid.x + Mathf.Sin(orbitYaw) * radius,
                    2.10f + dist * 0.08f,
                    mid.z + Mathf.Cos(orbitYaw) * radius
                );
                wantTarget = new Vector3(mid.x, midY, mid.z);
                wantFov = slowMo ? 38f : 42f;
            }
        }
    }
}
