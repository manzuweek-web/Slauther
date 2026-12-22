using System;
using System.Collections.Generic;
using UnityEngine;
using StreetRetroFighter.Data;

namespace StreetRetroFighter.Core
{
    /// <summary>
    /// Deterministic frame-driven 3D fighter controller.
    /// Delegates character-specific combat rules (stances, ammo, Just-Frame timing,
    /// summons, super armor, Coma Awakening) to its attached CharacterCombatSystem.
    /// </summary>
    public class FighterController : MonoBehaviour
    {
        public const int MaxHealth = 1000;
        public const float MaxSubstitutionBars = 4f;
        private const float Gravity = -36f;
        private const float WalkForwardSpeed = 4.2f;
        private const float WalkBackSpeed = 3.1f;
        private const float DashSpeed = 9.5f;
        private const float ChakraDashSpeed = 14.5f;

        [Header("Bindings")]
        public Animator Animator;
        public FighterDataAsset DataAsset;

        public int PlayerId { get; private set; }
        public FighterProfileJson Profile { get; private set; }
        public InputBuffer Input { get; } = new InputBuffer();
        public MeterSystem Meters { get; } = new MeterSystem();
        public CharacterCombatSystem CombatSystem { get; private set; }

        public FighterState State { get; private set; } = FighterState.Idle;
        public int FacingSign { get; set; } = 1;
        public int Health { get; private set; } = MaxHealth;
        public float SubstitutionBars { get; private set; } = MaxSubstitutionBars;
        public int SubstitutionInvulnFrames { get; private set; }
        public bool IsSubstitutionInvulnerable => SubstitutionInvulnFrames > 0;
        public int StateFrame { get; private set; }
        public int StunFramesRemaining { get; private set; }
        public int ComboCounter { get; private set; }

        public MoveDefinition ActiveMove { get; private set; }
        public bool ActiveMoveHasHit { get; set; }
        public bool ActiveMoveWasBlocked { get; set; }

        public Vector3 SimPosition { get; set; }
        public float VerticalVelocity { get; private set; }
        public bool IsGrounded => SimPosition.y <= 0.001f;

        public event Action<MoveDefinition> OnMoveStarted;
        public event Action<string> OnSystemCallout;
        public event Action<Vector3> OnSubstitutionTriggered; // Spawns Bunker Slug decoy + smoke poof VFX

        private readonly Dictionary<string, List<MoveDefinition>> _chainMap = new();
        private readonly List<MoveDefinition> _starterMoves = new();

        public void Initialize(int playerId, FighterProfileJson profile, Vector3 startPos, int facingSign)
        {
            PlayerId = playerId;
            Profile = profile;
            SimPosition = startPos;
            FacingSign = facingSign;
            Health = MaxHealth;
            SubstitutionBars = MaxSubstitutionBars;
            SubstitutionInvulnFrames = 0;
            State = FighterState.Idle;
            StateFrame = 0;
            StunFramesRemaining = 0;
            ComboCounter = 0;
            ActiveMove = null;
            VerticalVelocity = 0f;

            Input.Clear();

            float startSmoke = profile.SmokeTrait == SmokeTraitType.FastDrainRushdown ? 85f :
                               profile.SmokeTrait == SmokeTraitType.ComaAwakening ? 50f : 55f;
            Meters.Initialize(profile.StaminaStat, startSmoke);

            CombatSystem = CharacterCombatSystemFactory.Create(profile.SmokeTrait);
            CombatSystem.OnInitialize(this);

            BuildMoveLookup();
            SyncTransform();
        }

        private void BuildMoveLookup()
        {
            _chainMap.Clear();
            _starterMoves.Clear();

            if (Profile?.Moves == null) return;

            foreach (var move in Profile.Moves)
            {
                if (string.IsNullOrEmpty(move.RequiredPreviousMoveId))
                {
                    _starterMoves.Add(move);
                }
                else
                {
                    if (!_chainMap.TryGetValue(move.RequiredPreviousMoveId, out var list))
                    {
                        list = new List<MoveDefinition>();
                        _chainMap[move.RequiredPreviousMoveId] = list;
                    }
                    list.Add(move);
                }
            }

            int Priority(MoveDefinition m) =>
                (m.UsesGreenBar ? 100 : 0) +
                (m.UsesBlueBar ? 80 : 0) +
                (m.RequiredMotion != MotionCommand.None ? 20 : 0);

            _starterMoves.Sort((a, b) => Priority(b).CompareTo(Priority(a)));
            foreach (var list in _chainMap.Values)
                list.Sort((a, b) => Priority(b).CompareTo(Priority(a)));
        }

        public void Heal(int amount)
        {
            if (State == FighterState.KO || amount <= 0) return;
            Health = Mathf.Min(MaxHealth, Health + amount);
        }

        public bool TrySubstitution(FighterController opponent)
        {
            if (State == FighterState.KO || SubstitutionBars < 1f || opponent == null)
                return false;

            SubstitutionBars = Mathf.Max(0f, SubstitutionBars - 1f);
            Vector3 decoyOrigin = SimPosition;

            float behindX = Mathf.Clamp(opponent.SimPosition.x - opponent.FacingSign * 1.25f, -6.2f, 6.2f);
            SimPosition = new Vector3(behindX, 0f, SimPosition.z);
            VerticalVelocity = 0f;
            FacingSign = opponent.SimPosition.x >= SimPosition.x ? +1 : -1;
            ActiveMove = null;
            StunFramesRemaining = 0;
            ComboCounter = 0;
            SubstitutionInvulnFrames = 16;
            EnterState(FighterState.Idle);

            OnSubstitutionTriggered?.Invoke(decoyOrigin);
            OnSystemCallout?.Invoke("SOSTITUZIONE 3D! (ALLE SPALLE!)");
            SyncTransform();
            return true;
        }

        public int SidestepFramesRemaining { get; private set; }
        public float SidestepVelocityZ { get; private set; }
        public float FacingYawDegrees { get; private set; } = 90f;

        /// <summary>
        /// Tekken 5 / Naruto Storm 3D Z-axis lateral sidestep to evade linear strikes in 3D space.
        /// </summary>
        public bool TrySidestep(float zDirection)
        {
            if (!CanAct() || SidestepFramesRemaining > 0 || Mathf.Abs(zDirection) < 0.1f)
                return false;

            SidestepFramesRemaining = 14;
            SidestepVelocityZ = Mathf.Sign(zDirection) * 7.8f;
            OnSystemCallout?.Invoke(zDirection < 0f ? "SIDESTEP 3D ↑" : "SIDESTEP 3D ↓");
            return true;
        }

        public bool TryChakraDash(FighterController opponent, bool isJuggleCancel)
        {
            if (opponent == null) return false;
            if (isJuggleCancel && !Meters.TrySpendBlue(12f) && !Meters.TrySpendSmoke(12f))
                return false;

            ActiveMove = null;
            FacingSign = opponent.SimPosition.x >= SimPosition.x ? +1 : -1;
            EnterState(FighterState.ChakraDash);
            if (isJuggleCancel)
                OnSystemCallout?.Invoke("SMOKE DASH CANCEL 3D! (JUGGLE!)");
            return true;
        }

        public void Tick60Hz(float simScale, FighterController opponent)
        {
            if (State == FighterState.KO)
                return;

            float dt = (1f / 60f) * simScale;
            if (SubstitutionInvulnFrames > 0) SubstitutionInvulnFrames--;
            SubstitutionBars = Mathf.Min(MaxSubstitutionBars, SubstitutionBars + 0.25f * dt);

            // 3D Z-axis Sidestep motion & smooth 3D FacingYaw tracking toward opponent
            if (SidestepFramesRemaining > 0)
            {
                SidestepFramesRemaining--;
                Vector3 zp = SimPosition;
                zp.z = Mathf.Clamp(zp.z + SidestepVelocityZ * dt, -2.4f, 2.4f);
                SimPosition = zp;
                SidestepVelocityZ *= 0.90f;
            }
            if (opponent != null)
            {
                Vector3 toOpp = opponent.SimPosition - SimPosition;
                if (toOpp.x * toOpp.x + toOpp.z * toOpp.z > 0.001f)
                {
                    float wantYaw = Mathf.Atan2(toOpp.x, toOpp.z) * Mathf.Rad2Deg;
                    FacingYawDegrees = Mathf.MoveTowardsAngle(FacingYawDegrees, wantYaw, 540f * dt);
                }
            }

            CombatSystem?.OnTick60Hz(dt, opponent);

            // NARUTO x TEKKEN 1: Substitution works even during HitStun / Launched / Block!
            if (Input.WasButtonPressed(CombatButton.Substitution, 4) && TrySubstitution(opponent))
                return;

            // NARUTO x TEKKEN 2: Smoke/Chakra Homing Dash (neutral or hit-confirm juggle cancel!)
            if (Input.WasButtonPressed(CombatButton.ChakraDash, 4))
            {
                if (IsInAttackState() && ActiveMoveHasHit && !ActiveMoveWasBlocked && TryChakraDash(opponent, true))
                    return;
                if (CanAct() && State != FighterState.ChakraDash && TryChakraDash(opponent, false))
                    return;
            }

            // Unique character system button ([STILE / FUMO])
            if (Input.WasButtonPressed(CombatButton.Smoke, 4) &&
                (CanAct() || State == FighterState.AttackRecovery))
            {
                if (CombatSystem != null && CombatSystem.TryHandleUniqueAction(opponent, out string msg) && !string.IsNullOrEmpty(msg))
                    OnSystemCallout?.Invoke(msg);
            }

            // Airborne juggle gravity
            if (!IsGrounded || VerticalVelocity > 0f)
            {
                VerticalVelocity += Gravity * dt;
                Vector3 pos = SimPosition;
                pos.y += VerticalVelocity * dt;
                if (pos.y <= 0f)
                {
                    pos.y = 0f;
                    VerticalVelocity = 0f;
                    if (State == FighterState.Launched)
                    {
                        EnterState(FighterState.Knockdown);
                        StunFramesRemaining = 28;
                    }
                }
                SimPosition = pos;
            }

            StateFrame++;

            switch (State)
            {
                case FighterState.ChakraDash:
                    if (opponent != null)
                    {
                        Vector3 d3 = opponent.SimPosition - SimPosition;
                        d3.y = 0f;
                        float dist3 = d3.magnitude;
                        FacingSign = d3.x >= 0f ? +1 : -1;
                        if (dist3 > 0.01f)
                        {
                            Vector3 step = (d3 / dist3) * (ChakraDashSpeed * dt);
                            Vector3 np = SimPosition + step;
                            np.x = Mathf.Clamp(np.x, -6.5f, 6.5f);
                            np.z = Mathf.Clamp(np.z, -2.4f, 2.4f);
                            SimPosition = np;
                        }
                        TryStartMove(_starterMoves, -1);
                        if (State == FighterState.ChakraDash && (StateFrame >= 16 || dist3 < 1.15f))
                            EnterState(FighterState.Idle);
                    }
                    else
                    {
                        MoveHorizontal(ChakraDashSpeed * FacingSign * dt);
                        if (StateFrame >= 16) EnterState(FighterState.Idle);
                    }
                    break;

                case FighterState.Idle:
                case FighterState.WalkForward:
                case FighterState.WalkBackward:
                case FighterState.Crouch:
                case FighterState.DashForward:
                    UpdateNeutralAndMovement(dt);
                    TryStartMove(_starterMoves, -1);
                    break;

                case FighterState.AttackStartup:
                case FighterState.AttackActive:
                case FighterState.AttackRecovery:
                    UpdateAttackState(dt);
                    break;

                case FighterState.HitStun:
                case FighterState.BlockStunHigh:
                case FighterState.BlockStunLow:
                case FighterState.Knockdown:
                    StunFramesRemaining--;
                    if (StunFramesRemaining <= 0 && IsGrounded)
                    {
                        ComboCounter = 0;
                        EnterState(FighterState.Idle);
                    }
                    break;
            }

            SyncTransform();
        }

        public bool CanAct()
        {
            return State == FighterState.Idle ||
                   State == FighterState.WalkForward ||
                   State == FighterState.WalkBackward ||
                   State == FighterState.Crouch ||
                   State == FighterState.DashForward ||
                   State == FighterState.ChakraDash;
        }

        public bool IsInAttackState()
        {
            return State == FighterState.AttackStartup ||
                   State == FighterState.AttackActive ||
                   State == FighterState.AttackRecovery;
        }

        private void UpdateNeutralAndMovement(float dt)
        {
            var dir = Input.Latest.Direction;
            float speedMul = CombatSystem != null ? CombatSystem.GetMovementSpeedMultiplier() : 1.0f;

            if (State != FighterState.DashForward && Input.MatchesMotion(MotionCommand.DoubleForward, 14) &&
                Meters.TryConsumeStamina(12f))
            {
                EnterState(FighterState.DashForward);
                return;
            }

            if (State == FighterState.DashForward)
            {
                MoveHorizontal(DashSpeed * speedMul * FacingSign * dt);
                if (StateFrame >= 12)
                    EnterState(FighterState.Idle);
                return;
            }

            if (dir == RelativeDirection.Down || dir == RelativeDirection.DownBack || dir == RelativeDirection.DownForward)
            {
                EnterState(FighterState.Crouch);
            }
            else if (dir == RelativeDirection.Forward || dir == RelativeDirection.UpForward)
            {
                EnterState(FighterState.WalkForward);
                MoveHorizontal(WalkForwardSpeed * speedMul * FacingSign * dt);
            }
            else if (dir == RelativeDirection.Back || dir == RelativeDirection.UpBack)
            {
                EnterState(FighterState.WalkBackward);
                MoveHorizontal(-WalkBackSpeed * speedMul * FacingSign * dt);
            }
            else
            {
                EnterState(FighterState.Idle);
            }
        }

        private void UpdateAttackState(float dt)
        {
            if (ActiveMove == null)
            {
                EnterState(FighterState.Idle);
                return;
            }

            if (StateFrame <= ActiveMove.StartupFrames + ActiveMove.ActiveFrames && ActiveMove.ForwardAdvance != 0f)
            {
                float step = (ActiveMove.ForwardAdvance / Mathf.Max(1, ActiveMove.StartupFrames + ActiveMove.ActiveFrames)) * FacingSign;
                MoveHorizontal(step * (dt * 60f));
            }

            if (StateFrame >= ActiveMove.CancelWindowStart && StateFrame <= ActiveMove.CancelWindowEnd)
            {
                int cancelOffset = StateFrame - ActiveMove.CancelWindowStart;
                if (_chainMap.TryGetValue(ActiveMove.Id, out var followUps))
                {
                    if (TryStartMove(followUps, cancelOffset))
                        return;
                }
            }

            int startupEnd = ActiveMove.StartupFrames;
            int activeEnd = startupEnd + ActiveMove.ActiveFrames;
            float recMul = CombatSystem != null ? CombatSystem.GetRecoveryMultiplier(ActiveMove) : 1.0f;
            int totalEnd = activeEnd + Mathf.Max(4, Mathf.RoundToInt(ActiveMove.RecoveryFrames * recMul));

            if (StateFrame < startupEnd) State = FighterState.AttackStartup;
            else if (StateFrame < activeEnd) State = FighterState.AttackActive;
            else if (StateFrame < totalEnd) State = FighterState.AttackRecovery;
            else
            {
                ActiveMove = null;
                EnterState(FighterState.Idle);
            }
        }

        private bool TryStartMove(List<MoveDefinition> candidates, int cancelFrameOffset)
        {
            if (candidates == null || candidates.Count == 0)
                return false;

            foreach (var move in candidates)
            {
                if (!Input.WasButtonPressed(move.RequiredButtons, 6)) continue;
                if (!Input.MatchesMotion(move.RequiredMotion, 14)) continue;
                if (move.UsesBlueBar && !Meters.CanSpendBlue()) continue;
                if (move.UsesGreenBar && !Meters.CanSpendGreen()) continue;
                if (CombatSystem != null && !CombatSystem.CanStartMove(move)) continue;

                if ((move.UsesBlueBar || move.UsesGreenBar) &&
                    !string.IsNullOrEmpty(move.RequiredPreviousMoveId) &&
                    !ActiveMoveHasHit && !ActiveMoveWasBlocked)
                {
                    continue;
                }

                if (move.UsesBlueBar) Meters.TrySpendBlue();
                if (move.UsesGreenBar) Meters.TrySpendGreen();

                StartMove(move, cancelFrameOffset);
                return true;
            }

            return false;
        }

        private void StartMove(MoveDefinition move, int cancelFrameOffset)
        {
            ActiveMove = move;
            ActiveMoveHasHit = false;
            ActiveMoveWasBlocked = false;
            State = FighterState.AttackStartup;
            StateFrame = 0;

            CombatSystem?.OnMoveStarted(move, cancelFrameOffset);

            if (Animator != null && !string.IsNullOrEmpty(move.AnimationTrigger))
                Animator.SetTrigger(move.AnimationTrigger);

            OnMoveStarted?.Invoke(move);
        }

        public bool IsBlockingHit(HitLevel hitLevel)
        {
            if (!CanAct() && State != FighterState.BlockStunHigh && State != FighterState.BlockStunLow)
                return false;

            var dir = Input.Latest.Direction;
            bool holdingBack = dir == RelativeDirection.Back;
            bool holdingDownBack = dir == RelativeDirection.DownBack;

            return hitLevel switch
            {
                HitLevel.High => holdingBack || holdingDownBack,
                HitLevel.Mid  => holdingBack,
                HitLevel.Low  => holdingDownBack,
                _ => false
            };
        }

        public bool ApplyIncomingHit(MoveDefinition move, FighterController attacker, int scaledDamage, bool blocked)
        {
            if (blocked)
            {
                float chipMul = attacker?.CombatSystem != null ? attacker.CombatSystem.GetChipDamageMultiplier(move) : 1f;
                int chipDamage = (move.UsesBlueBar || move.UsesGreenBar || chipMul > 1.05f)
                    ? Mathf.Max(1, Mathf.RoundToInt((scaledDamage / 8f) * chipMul))
                    : 0;
                Health = Mathf.Max(1, Health - chipDamage);
                StunFramesRemaining = move.BlockStunFrames;
                EnterState(move.HitLevel == HitLevel.Low ? FighterState.BlockStunLow : FighterState.BlockStunHigh);
                MoveHorizontal(move.Pushback * 0.65f * (attacker != null ? attacker.FacingSign : -FacingSign));
                Meters.OnTakeDamage(true);
                CombatSystem?.OnTakeHit(move, attacker, chipDamage, true);
                return false;
            }

            // Check Character Super Armor (e.g., SansQlv Street Weapon stance!)
            if (CombatSystem != null && CombatSystem.TryAbsorbHitWithArmor(move, scaledDamage))
            {
                int armorChip = Mathf.Max(1, scaledDamage / 2);
                Health = Mathf.Max(1, Health - armorChip);
                Meters.OnTakeDamage(false);
                OnSystemCallout?.Invoke("SUPER ARMOR!");
                return true; // Absorbed without flinching!
            }

            Health = Mathf.Max(0, Health - scaledDamage);
            ComboCounter++;
            ActiveMove = null;
            Meters.OnTakeDamage(false);
            CombatSystem?.OnTakeHit(move, attacker, scaledDamage, false);
            MoveHorizontal(move.Pushback * (attacker != null ? attacker.FacingSign : -FacingSign));

            if (Health <= 0)
            {
                EnterState(FighterState.KO);
                return false;
            }

            if (move.LaunchVelocityY > 0.1f)
            {
                VerticalVelocity = move.LaunchVelocityY;
                Vector3 pos = SimPosition;
                pos.y = Mathf.Max(pos.y, 0.05f);
                SimPosition = pos;
                EnterState(FighterState.Launched);
            }
            else
            {
                StunFramesRemaining = move.HitStunFrames;
                EnterState(FighterState.HitStun);
            }
            return false;
        }

        public Bounds GetWorldHurtbox()
        {
            float height = State == FighterState.Crouch ? 1.15f : 1.8f;
            Vector3 center = SimPosition + new Vector3(0f, height * 0.5f, 0f);
            return new Bounds(center, new Vector3(0.85f, height, 0.85f));
        }

        public bool TryGetActiveHitbox(out Bounds worldBounds)
        {
            if (State != FighterState.AttackActive || ActiveMove == null || ActiveMoveHasHit)
            {
                worldBounds = default;
                return false;
            }

            float reachMul = CombatSystem != null ? CombatSystem.GetReachMultiplier(ActiveMove) : 1.0f;
            Vector3 local = ActiveMove.Hitbox.LocalCenter;
            local.x *= FacingSign * reachMul;

            Vector3 halfExt = ActiveMove.Hitbox.HalfExtents;
            halfExt.x *= reachMul;

            worldBounds = new Bounds(SimPosition + local, halfExt * 2f);
            return true;
        }

        public void MoveHorizontal(float deltaX)
        {
            Vector3 pos = SimPosition;
            pos.x = Mathf.Clamp(pos.x + deltaX, -6.5f, 6.5f);
            SimPosition = pos;
        }

        private void EnterState(FighterState next)
        {
            if (State == next) return;
            State = next;
            StateFrame = 0;
        }

        private void SyncTransform()
        {
            transform.position = SimPosition;
            transform.rotation = Quaternion.Euler(0f, FacingYawDegrees, 0f);
        }
    }
}
