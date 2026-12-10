using System;
using System.Collections.Generic;
using CrashRoyale.Data;

namespace CrashRoyale.Battle
{
    /// <summary>
    /// Clash-style card cycle: a few cards in hand, the rest queued. A played card goes to the back of the queue,
    /// so you can never play the same card twice in a row.
    /// </summary>
    public class DeckCycle
    {
        private readonly int[] order;
        private readonly List<CardData> all;

        public DeckCycle(IList<CardData> cards, int handSize, Random rng)
        {
            var list = new List<CardData>();
            foreach (var card in cards)
            {
                if (card != null) list.Add(card);
            }

            if (list.Count == 0) throw new ArgumentException("A deck needs at least one card.", nameof(cards));
            all = list;

            order = new int[list.Count];
            for (int i = 0; i < order.Length; i++) order[i] = i;
            if (rng != null)
            {
                for (int i = list.Count - 1; i > 0; i--)
                {
                    int j = rng.Next(i + 1);
                    (order[i], order[j]) = (order[j], order[i]);
                }
            }

            HandSize = Math.Max(1, Math.Min(handSize, list.Count));
        }

        public event Action Changed;

        public int HandSize { get; }

        /// <summary>Every card in the deck, in no particular order.</summary>
        public IReadOnlyList<CardData> Cards => all;
        public CardData Next => HandSize < order.Length ? all[order[HandSize]] : null;

        public CardData Hand(int index) => index >= 0 && index < HandSize ? all[order[index]] : null;

        public int IndexOf(CardData card)
        {
            for (int i = 0; i < HandSize; i++)
                if (Hand(i) == card) return i;
            return -1;
        }

        public CardData Play(int index)
        {
            var played = Hand(index);
            if (played == null) return null;

            NativeRules.CR_Play(order, order.Length, HandSize, index);
            Changed?.Invoke();
            return played;
        }

        internal bool TryDeploy(ElixirBank bank, int index, int cost, bool legal)
        {
            if (!bank.CommitDeploy(order, HandSize, index, cost, legal)) return false;
            Changed?.Invoke();
            return true;
        }
    }
}
