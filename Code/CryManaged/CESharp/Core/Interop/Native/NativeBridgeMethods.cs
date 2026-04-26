using System.Runtime.CompilerServices;

namespace CryEngine.NativeInternals
{
    internal static class NativeBridge
    {
        [MethodImpl(MethodImplOptions.InternalCall)]
        extern public static void SendToNative(uint messageId, string payload);
    }
}