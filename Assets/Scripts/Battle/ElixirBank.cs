using UnityEngine;

namespace CrashRoyale.Battle
{
    /// <summary>One side's elixir. The player and the AI each own one and follow exactly the same rules.</summary>
    public class ElixirBank
    {
        public const float Max = 10f;

        public ElixirBank(float start, float regenPerSecond)
        {
            state.Current = Mathf.Clamp(start, 0f, Max);
            RegenPerSecond = regenPerSecond;
        }

        private NativeRules.BankState state;
        public event System.Action Changed;
        public float Current => state.Current;
        public float RegenPerSecond { get; }
        public int Whole => Mathf.FloorToInt(Current + 0.0001f);
        public bool IsFull => Current >= Max - 0.0001f;

        /// <summary>Elixir that was lost while the bank was full (useful for AI tuning and stats).</summary>
        public float Wasted => state.Wasted;

        public void Tick(float deltaTime, float multiplier)
        {
            float previous = Current;
            NativeRules.CR_Tick(ref state, RegenPerSecond, deltaTime, multiplier);
            if (Current != previous) Changed?.Invoke();
        }

        public bool CanAfford(int cost) => NativeRules.CR_CanAfford(ref state, cost) != 0;

        public bool TrySpend(int cost)
        {
            if (NativeRules.CR_Spend(ref state, cost) == 0) return false;
            Changed?.Invoke();
            return true;
        }

        internal bool CommitDeploy(int[] order, int hand, int slot, int cost, bool legal)
        {
            if (NativeRules.CR_Deploy(ref state, order, order.Length, hand, slot, cost, legal ? 1 : 0) == 0)
                return false;
            Changed?.Invoke();
            return true;
        }

        internal void DebugSet(float value)
        {
            state.Current = Mathf.Clamp(value, 0f, Max);
            Changed?.Invoke();
        }

        /// <summary>Seconds until the bank holds <paramref name="cost"/> elixir at the given multiplier.</summary>
        public float SecondsUntil(int cost, float multiplier)
        {
            if (CanAfford(cost)) return 0f;
            return (cost - Current) / Mathf.Max(0.0001f, RegenPerSecond * multiplier);
        }
    }
}
