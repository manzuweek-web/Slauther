using UnityEngine;

namespace StreetRetroFighter.Core
{
    /// <summary>
    /// Universal resource pool shared across all fighters:
    /// - Blue Bar (Slow-Mo Drive)
    /// - Green Bar (Overdrive Flurry)
    /// - Smoke Bar (Barra del Fumo — manipulated by each character's unique CharacterCombatSystem)
    /// - Stamina
    /// </summary>
    public sealed class MeterSystem
    {
        public const float MaxMeter = 100f;
        public const float BlueMoveCost = 50f;
        public const float GreenMoveCost = 75f;

        public float BlueMeter { get; private set; }
        public float GreenMeter { get; private set; }
        public float SmokeMeter { get; private set; }
        public float Stamina { get; private set; }
        public float MaxStamina { get; private set; }

        public void Initialize(int staminaStat, float startingSmoke)
        {
            MaxStamina = 60f + staminaStat * 15f;
            Stamina = MaxStamina;
            BlueMeter = 45f;
            GreenMeter = 35f;
            SmokeMeter = Mathf.Clamp(startingSmoke, 0f, MaxMeter);
        }

        public void RegenerateStamina(float dt, float ratePerSecond, bool infinite = false)
        {
            if (infinite)
            {
                Stamina = MaxStamina;
                return;
            }
            Stamina = Mathf.Min(MaxStamina, Stamina + ratePerSecond * dt);
        }

        public void AddBlue(float delta)  => BlueMeter = Mathf.Clamp(BlueMeter + delta, 0f, MaxMeter);
        public void AddGreen(float delta) => GreenMeter = Mathf.Clamp(GreenMeter + delta, 0f, MaxMeter);
        public void AddSmoke(float delta) => SmokeMeter = Mathf.Clamp(SmokeMeter + delta, 0f, MaxMeter);
        public void SetSmoke(float value) => SmokeMeter = Mathf.Clamp(value, 0f, MaxMeter);

        public bool CanSpendBlue(float cost = BlueMoveCost) => BlueMeter >= cost;
        public bool CanSpendGreen(float cost = GreenMoveCost) => GreenMeter >= cost;
        public bool CanSpendSmoke(float cost) => SmokeMeter >= cost;

        public bool TrySpendBlue(float cost = BlueMoveCost)
        {
            if (BlueMeter < cost) return false;
            BlueMeter -= cost;
            return true;
        }

        public bool TrySpendGreen(float cost = GreenMoveCost)
        {
            if (GreenMeter < cost) return false;
            GreenMeter -= cost;
            return true;
        }

        public bool TrySpendSmoke(float cost)
        {
            if (SmokeMeter < cost) return false;
            SmokeMeter -= cost;
            return true;
        }

        public bool TryConsumeStamina(float amount, bool infinite = false)
        {
            if (infinite) return true;
            if (Stamina < amount) return false;
            Stamina -= amount;
            return true;
        }

        public void OnDealHit(bool blocked)
        {
            AddBlue(blocked ? 4f : 9f);
            AddGreen(blocked ? 3f : 7f);
        }

        public void OnTakeDamage(bool blocked)
        {
            AddGreen(blocked ? 4f : 11f);
            AddBlue(blocked ? 5f : 3f);
        }
    }
}
