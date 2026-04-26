using System;
using System.Collections.Generic;
using CryEngine.NativeInternals;

namespace CryEngine
{
    public delegate void ManagedBridgeHandler(string payload);

    public static class ManagedBridge
    {
        private static readonly Dictionary<uint, List<ManagedBridgeHandler>> _handlers =
            new Dictionary<uint, List<ManagedBridgeHandler>>();

        public static void SendToNative(uint messageId, string payload = "")
        {
            NativeBridge.SendToNative(messageId, payload ?? "");
        }

        public static void Subscribe(uint messageId, ManagedBridgeHandler handler)
        {
            if (handler == null)
            {
                return;
            }

            lock (_handlers)
            {
                List<ManagedBridgeHandler> list;
                if (!_handlers.TryGetValue(messageId, out list))
                {
                    list = new List<ManagedBridgeHandler>();
                    _handlers.Add(messageId, list);
                }

                if (!list.Contains(handler))
                {
                    list.Add(handler);
                }
            }
        }

        public static void Unsubscribe(uint messageId, ManagedBridgeHandler handler)
        {
            if (handler == null)
            {
                return;
            }

            lock (_handlers)
            {
                List<ManagedBridgeHandler> list;
                if (_handlers.TryGetValue(messageId, out list))
                {
                    list.Remove(handler);

                    if (list.Count == 0)
                    {
                        _handlers.Remove(messageId);
                    }
                }
            }
        }

        // C++ 会通过 CMonoMethod::Invoke 调这个方法
        public static void DispatchFromNative(uint messageId, string payload)
        {
            ManagedBridgeHandler[] copiedHandlers = null;

            lock (_handlers)
            {
                List<ManagedBridgeHandler> list;
                if (_handlers.TryGetValue(messageId, out list))
                {
                    copiedHandlers = list.ToArray();
                }
            }

            if (copiedHandlers == null)
            {
                return;
            }

            foreach (var handler in copiedHandlers)
            {
                try
                {
                    handler(payload);
                }
                catch (Exception ex)
                {
                    Log.Error("[ManagedBridge] Handler exception: " + ex);
                }
            }
        }
    }
}