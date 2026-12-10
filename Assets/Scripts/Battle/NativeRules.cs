using System.Runtime.InteropServices;

namespace CrashRoyale.Battle
{
    // Adaptador de datos: solo cruzan la frontera enteros, flotantes y arreglos
    // contiguos. Las referencias a CardData, Transform y sprites viven en Unity.
    internal static class NativeRules
    {
#if (UNITY_WEBGL || UNITY_ANDROID) && !UNITY_EDITOR
        private const string Library = "__Internal";
#else
        private const string Library = "CrashRules";
#endif
        [StructLayout(LayoutKind.Sequential)]
        internal struct BankState
        {
            public float Current, Wasted;
        }

        [StructLayout(LayoutKind.Sequential)]
        internal struct Target
        {
            public float X, Y, Radius;
            public int Team, Type;
        }

        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern void CR_Tick(ref BankState bank, float rate, float dt, float multiplier);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int CR_CanAfford(ref BankState bank, int cost);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int CR_Spend(ref BankState bank, int cost);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int CR_Play([In, Out] int[] order, int count, int hand, int slot);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int CR_Deploy(ref BankState bank, [In, Out] int[] order, int count,
            int hand, int slot, int cost, int legal);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int CR_DeploymentZone(float dx, float dy, float halfWidth, float halfHeight,
            float margin, float river, float pocketDepth, int blue, int pocketOpen);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int CR_Nearest([In] Target[] targets, int count, float x, float y,
            int team, int types, float range);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern int CR_HealthAfterHit(int health, int damage);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern float CR_CardScore(int defend, int role, int count, int tank, int backline);
        [DllImport(Library, CallingConvention = CallingConvention.Cdecl)]
        internal static extern float CR_ExpectedDamage(float health, float defense, float distance,
            float speed, float dps, float burst);
    }
}
