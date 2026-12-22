using UnityEngine;
using StreetRetroFighter.Core;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Visuals
{
    /// <summary>
    /// Bridges FighterController's deterministic 60Hz frame phases into realistic martial-arts
    /// skeletal animation curves on Unity Humanoid rigs:
    /// - Anticipation (Startup wind-up + hip/shoulder loading)
    /// - Explosive Snap (Active full torque + motion blur swoosh)
    /// - Follow-Through & Stance Recovery (weighted settling + breathing + hit recoil)
    /// </summary>
    [RequireComponent(typeof(FighterController))]
    public class FighterAnimationDriver : MonoBehaviour
    {
        [Header("Rig References")]
        public Animator Animator;
        public Transform SpineBone;
        public Transform HeadBone;
        public Transform SecondaryClothRoot; // e.g., Manuelito's cloak / Nastysean's chain
        public GameObject WeaponProp;        // e.g., SansQlv's crowbar

        [Header("Modern 3D Combat Kinematics")]
        [Range(0f, 35f)] public float MaxTorsoTwistDegrees = 26f;
        [Range(0f, 20f)] public float HitRecoilDegrees = 18f;

        private FighterController _fighter;
        private float _recoilBlend;
        private float _smoothedTwist;
        private float _lastPosX;

        private static readonly int ParamStateId       = Animator.StringToHash("StateId");
        private static readonly int ParamMovePhaseNorm = Animator.StringToHash("MovePhaseNorm");
        private static readonly int ParamSpeedNorm     = Animator.StringToHash("SpeedNorm");
        private static readonly int ParamStanceId      = Animator.StringToHash("StanceId");

        private void Awake()
        {
            _fighter = GetComponent<FighterController>();
            _lastPosX = transform.position.x;
        }

        private void LateUpdate()
        {
            if (_fighter == null || _fighter.Profile == null)
                return;

            float dt = Time.deltaTime;
            float velX = (transform.position.x - _lastPosX) / Mathf.Max(dt, 0.0001f);
            _lastPosX = transform.position.x;

            // 1. Feed normalized 3-phase martial arts curve into Unity Animator
            if (Animator != null)
            {
                Animator.SetInteger(ParamStateId, (int)_fighter.State);
                Animator.SetInteger(ParamStanceId, (int)_fighter.Profile.SmokeTrait);
                Animator.SetFloat(ParamSpeedNorm, Mathf.Clamp01(Mathf.Abs(velX) / 8f));

                if (_fighter.IsInAttackState() && _fighter.ActiveMove != null)
                {
                    float phaseNorm = ComputeEasePhase(_fighter.StateFrame, _fighter.ActiveMove);
                    Animator.SetFloat(ParamMovePhaseNorm, phaseNorm);
                }
            }

            // 2. Procedural Torso Hip-Torque (Wind-up -> Explosive Snap -> Recovery)
            float targetTwist = 0f;
            if (_fighter.IsInAttackState() && _fighter.ActiveMove != null)
            {
                MoveDefinition m = _fighter.ActiveMove;
                if (_fighter.State == FighterState.AttackStartup)
                {
                    float t = Mathf.Clamp01(_fighter.StateFrame / (float)Mathf.Max(1, m.StartupFrames));
                    targetTwist = -MaxTorsoTwistDegrees * 0.75f * EaseOutCubic(t); // Anticipation wind-up
                }
                else if (_fighter.State == FighterState.AttackActive)
                {
                    targetTwist = MaxTorsoTwistDegrees; // Explosive martial-arts hip snap!
                }
                else
                {
                    float t = Mathf.Clamp01((_fighter.StateFrame - (m.StartupFrames + m.ActiveFrames)) / (float)Mathf.Max(1, m.RecoveryFrames));
                    targetTwist = Mathf.Lerp(MaxTorsoTwistDegrees * 0.8f, 0f, EaseInOutQuad(t));
                }
            }

            _smoothedTwist = Mathf.Lerp(_smoothedTwist, targetTwist, 1f - Mathf.Exp(-24f * dt));

            // 3. Weighted Hit Recoil & Stagger
            float targetRecoil = _fighter.State == FighterState.HitStun ? 1f : 0f;
            _recoilBlend = Mathf.Lerp(_recoilBlend, targetRecoil, 1f - Mathf.Exp(-18f * dt));

            if (SpineBone != null)
            {
                SpineBone.localRotation *= Quaternion.Euler(
                    -_recoilBlend * HitRecoilDegrees,
                    _smoothedTwist * _fighter.FacingSign,
                    0f
                );
            }

            if (HeadBone != null && _recoilBlend > 0.05f)
            {
                HeadBone.localRotation *= Quaternion.Euler(-_recoilBlend * HitRecoilDegrees * 1.15f, 0f, 0f);
            }

            // 4. Secondary cloth/cloak sway reacting to fighter velocity
            if (SecondaryClothRoot != null)
            {
                float sway = Mathf.Clamp(-velX * 3.5f, -24f, 24f);
                SecondaryClothRoot.localRotation = Quaternion.Slerp(
                    SecondaryClothRoot.localRotation,
                    Quaternion.Euler(sway, 0f, 0f),
                    1f - Mathf.Exp(-10f * dt)
                );
            }

            // 5. Sync Weapon visibility for SansQlv's Dual Stance
            if (WeaponProp != null && _fighter.CombatSystem != null)
            {
                var hud = _fighter.CombatSystem.GetHudData();
                bool showWeapon = _fighter.Profile.SmokeTrait == SmokeTraitType.StreetAdrenaline && hud.IsSpecialModeActive;
                if (WeaponProp.activeSelf != showWeapon)
                    WeaponProp.SetActive(showWeapon);
            }
        }

        private static float ComputeEasePhase(int frame, MoveDefinition m)
        {
            int s = Mathf.Max(1, m.StartupFrames);
            int a = Mathf.Max(1, m.ActiveFrames);
            int r = Mathf.Max(1, m.RecoveryFrames);

            if (frame < s)
                return 0.33f * EaseOutCubic(frame / (float)s);
            if (frame < s + a)
                return 0.33f + 0.34f * ((frame - s) / (float)a);
            return 0.67f + 0.33f * EaseInOutQuad(Mathf.Clamp01((frame - s - a) / (float)r));
        }

        private static float EaseOutCubic(float t) => 1f - Mathf.Pow(1f - Mathf.Clamp01(t), 3f);
        private static float EaseInOutQuad(float t) => t < 0.5f ? 2f * t * t : 1f - Mathf.Pow(-2f * t + 2f, 2f) * 0.5f;
    }
}
