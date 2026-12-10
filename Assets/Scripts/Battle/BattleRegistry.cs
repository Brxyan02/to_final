using System.Collections.Generic;
using UnityEngine;

namespace CrashRoyale.Battle
{
    /// <summary>Every troop and tower currently in the battle. Queries filter by team so registration order never matters.</summary>
    public static class BattleRegistry
    {
        private static readonly List<Combatant> all = new List<Combatant>(64);
        private static readonly List<Combatant> scratch = new List<Combatant>(64);
        private static NativeRules.Target[] candidates = new NativeRules.Target[64];

        public static IReadOnlyList<Combatant> All => all;

        public static void Add(Combatant combatant)
        {
            if (combatant != null && !all.Contains(combatant)) all.Add(combatant);
        }

        public static void Remove(Combatant combatant) => all.Remove(combatant);

        public static void Clear() => all.Clear();

        /// <summary>Drops entries whose objects are gone. Safe at any time, unlike Clear().</summary>
        public static void Prune() => all.RemoveAll(c => c == null);

        /// <summary>Copy of the live list, safe to iterate while things die.</summary>
        public static List<Combatant> Snapshot()
        {
            scratch.Clear();
            for (int i = 0; i < all.Count; i++)
            {
                if (all[i] != null) scratch.Add(all[i]);
            }

            return scratch;
        }

        public static Combatant FindNearestEnemy(Team team, Vector2 from, float maxEdgeDistance, bool troops, bool buildings)
        {
            if (candidates.Length < all.Count) System.Array.Resize(ref candidates, all.Count * 2);
            for (int i = 0; i < all.Count; i++)
            {
                var c = all[i];
                if (c == null || !c.IsAlive)
                {
                    candidates[i] = default;
                    continue;
                }
                var p = c.Position;
                candidates[i] = new NativeRules.Target {
                    X = p.x, Y = p.y, Radius = c.Radius, Team = (int)c.Team, Type = c.IsBuilding ? 2 : 1
                };
            }
            int types = (troops ? 1 : 0) | (buildings ? 2 : 0);
            int best = NativeRules.CR_Nearest(candidates, all.Count, from.x, from.y, (int)team, types, maxEdgeDistance);
            return best >= 0 ? all[best] : null;
        }

        public static int CountUnits(Team team)
        {
            int count = 0;
            for (int i = 0; i < all.Count; i++)
            {
                var c = all[i];
                if (c != null && c.Team == team && !c.IsBuilding && c.IsAlive) count++;
            }

            return count;
        }

        public static void GetUnits(Team team, List<Unit> results)
        {
            results.Clear();
            for (int i = 0; i < all.Count; i++)
            {
                if (all[i] is Unit u && u.Team == team && u.IsAlive) results.Add(u);
            }
        }

        public static void GetTowers(Team team, List<Tower> results, bool aliveOnly = true)
        {
            results.Clear();
            for (int i = 0; i < all.Count; i++)
            {
                if (all[i] is Tower t && t.Team == team && (!aliveOnly || t.IsAlive)) results.Add(t);
            }
        }
    }
}
