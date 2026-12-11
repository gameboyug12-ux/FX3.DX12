using System;

namespace XWe
{
    /// <summary>Base class for user-authored managed game behaviours.</summary>
    public abstract class XWeBehaviour
    {
        public virtual void OnCreate() { }
        public virtual void OnStart() { }
        public virtual void OnUpdate(float deltaTime) { }
        public virtual void OnFixedUpdate(float fixedDeltaTime) { }
        public virtual void OnDestroy() { }
    }

    /// <summary>Engine-independent 3D vector used by managed scripts.</summary>
    public struct Vector3
    {
        public float X;
        public float Y;
        public float Z;

        public Vector3(float x, float y, float z)
        {
            X = x;
            Y = y;
            Z = z;
        }

        public static Vector3 Zero => new Vector3(0f, 0f, 0f);
        public static Vector3 One => new Vector3(1f, 1f, 1f);
    }

    /// <summary>Frame timing data exposed to managed game code.</summary>
    public readonly struct FrameTime
    {
        public float DeltaTime { get; }
        public double ElapsedTime { get; }

        public FrameTime(float deltaTime, double elapsedTime)
        {
            DeltaTime = deltaTime;
            ElapsedTime = elapsedTime;
        }
    }
}
