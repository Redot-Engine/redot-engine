using System;

namespace Unity.Mathematics
{
	public struct half
	{
		public float value;
		public half(float value) { this.value = value; }
		public static implicit operator float(half h) => h.value;
		public static implicit operator half(float f) => new half(f);
		public override string ToString() => value.ToString();
	}

	public struct bool2
	{
		public bool x, y;
		public bool2(bool x, bool y) { this.x = x; this.y = y; }
		public static bool2 operator &(bool2 a, bool2 b) => new bool2(a.x & b.x, a.y & b.y);
		public static bool2 operator |(bool2 a, bool2 b) => new bool2(a.x | b.x, a.y | b.y);
		public static implicit operator bool2(bool b) => new bool2(b, b);
	}

	public struct bool3
	{
		public bool x, y, z;
		public bool3(bool x, bool y, bool z) { this.x = x; this.y = y; this.z = z; }
		public static bool3 operator &(bool3 a, bool3 b) => new bool3(a.x & b.x, a.y & b.y, a.z & b.z);
		public static bool3 operator |(bool3 a, bool3 b) => new bool3(a.x | b.x, a.y | b.y, a.z | b.z);
	}

	public struct bool4
	{
		public bool x, y, z, w;
		public bool4(bool x, bool y, bool z, bool w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public static bool4 operator &(bool4 a, bool4 b) => new bool4(a.x & b.x, a.y & b.y, a.z & b.z, a.w & b.w);
		public static bool4 operator |(bool4 a, bool4 b) => new bool4(a.x | b.x, a.y | b.y, a.z | b.z, a.w | b.w);
	}

	public struct float2
	{
		public float x, y;
		public float2(float x, float y) { this.x = x; this.y = y; }
		public float2(float v) { x = v; y = v; }
		public static readonly float2 zero = new float2(0f, 0f);
		public static readonly float2 one = new float2(1f, 1f);
		public static readonly float2 up = new float2(0f, 1f);
		public static readonly float2 down = new float2(0f, -1f);
		public static readonly float2 left = new float2(-1f, 0f);
		public static readonly float2 right = new float2(1f, 0f);
		public static float2 operator +(float2 a, float2 b) => new float2(a.x + b.x, a.y + b.y);
		public static float2 operator -(float2 a, float2 b) => new float2(a.x - b.x, a.y - b.y);
		public static float2 operator -(float2 a) => new float2(-a.x, -a.y);
		public static float2 operator *(float2 a, float b) => new float2(a.x * b, a.y * b);
		public static float2 operator *(float a, float2 b) => new float2(a * b.x, a * b.y);
		public static float2 operator *(float2 a, float2 b) => new float2(a.x * b.x, a.y * b.y);
		public static float2 operator /(float2 a, float b) => new float2(a.x / b, a.y / b);
		public static float2 operator /(float2 a, float2 b) => new float2(a.x / b.x, a.y / b.y);
		public static implicit operator float2(UnityEngine.Vector2 v) => new float2(v.x, v.y);
		public static implicit operator UnityEngine.Vector2(float2 v) => new UnityEngine.Vector2(v.x, v.y);
		public static implicit operator float2(float v) => new float2(v, v);
		public override string ToString() => $"float2({x}, {y})";
	}

	public struct float3
	{
		public float x, y, z;
		public float3(float x, float y, float z) { this.x = x; this.y = y; this.z = z; }
		public float3(float v) { x = v; y = v; z = v; }
		public float3(float2 xy, float z) { x = xy.x; y = xy.y; this.z = z; }
		public static readonly float3 zero = new float3(0f, 0f, 0f);
		public static readonly float3 one = new float3(1f, 1f, 1f);
		public static readonly float3 up = new float3(0f, 1f, 0f);
		public static readonly float3 down = new float3(0f, -1f, 0f);
		public static readonly float3 forward = new float3(0f, 0f, 1f);
		public static readonly float3 back = new float3(0f, 0f, -1f);
		public static readonly float3 left = new float3(-1f, 0f, 0f);
		public static readonly float3 right = new float3(1f, 0f, 0f);
		public static float3 operator +(float3 a, float3 b) => new float3(a.x + b.x, a.y + b.y, a.z + b.z);
		public static float3 operator -(float3 a, float3 b) => new float3(a.x - b.x, a.y - b.y, a.z - b.z);
		public static float3 operator -(float3 a) => new float3(-a.x, -a.y, -a.z);
		public static float3 operator *(float3 a, float b) => new float3(a.x * b, a.y * b, a.z * b);
		public static float3 operator *(float a, float3 b) => new float3(a * b.x, a * b.y, a * b.z);
		public static float3 operator *(float3 a, float3 b) => new float3(a.x * b.x, a.y * b.y, a.z * b.z);
		public static float3 operator /(float3 a, float b) => new float3(a.x / b, a.y / b, a.z / b);
		public static float3 operator /(float3 a, float3 b) => new float3(a.x / b.x, a.y / b.y, a.z / b.z);
		public static implicit operator float3(UnityEngine.Vector3 v) => new float3(v.x, v.y, v.z);
		public static implicit operator UnityEngine.Vector3(float3 v) => new UnityEngine.Vector3(v.x, v.y, v.z);
		public static implicit operator float3(float v) => new float3(v, v, v);
		public override string ToString() => $"float3({x}, {y}, {z})";
	}

	public struct float4
	{
		public float x, y, z, w;
		public float4(float x, float y, float z, float w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public float4(float v) { x = v; y = v; z = v; w = v; }
		public float4(float3 xyz, float w) { x = xyz.x; y = xyz.y; z = xyz.z; this.w = w; }
		public float4(float2 xy, float2 zw) { x = xy.x; y = xy.y; z = zw.x; w = zw.y; }
		public static readonly float4 zero = new float4(0f);
		public static readonly float4 one = new float4(1f);
		public static float4 operator +(float4 a, float4 b) => new float4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
		public static float4 operator -(float4 a, float4 b) => new float4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
		public static float4 operator -(float4 a) => new float4(-a.x, -a.y, -a.z, -a.w);
		public static float4 operator *(float4 a, float b) => new float4(a.x * b, a.y * b, a.z * b, a.w * b);
		public static float4 operator *(float a, float4 b) => new float4(a * b.x, a * b.y, a * b.z, a * b.w);
		public static float4 operator *(float4 a, float4 b) => new float4(a.x * b.x, a.y * b.y, a.z * b.z, a.w * b.w);
		public static float4 operator /(float4 a, float b) => new float4(a.x / b, a.y / b, a.z / b, a.w / b);
		public static float4 operator /(float4 a, float4 b) => new float4(a.x / b.x, a.y / b.y, a.z / b.z, a.w / b.w);
		public static implicit operator float4(UnityEngine.Vector4 v) => new float4(v.x, v.y, v.z, v.w);
		public static implicit operator UnityEngine.Vector4(float4 v) => new UnityEngine.Vector4(v.x, v.y, v.z, v.w);
		public static implicit operator float4(float v) => new float4(v);
		public static implicit operator float4(UnityEngine.Color c) => new float4(c.r, c.g, c.b, c.a);
		public static implicit operator UnityEngine.Color(float4 v) => new UnityEngine.Color(v.x, v.y, v.z, v.w);
		public override string ToString() => $"float4({x}, {y}, {z}, {w})";
	}

	public struct double2
	{
		public double x, y;
		public double2(double x, double y) { this.x = x; this.y = y; }
		public static implicit operator double2(UnityEngine.Vector2 v) => new double2(v.x, v.y);
	}

	public struct double3
	{
		public double x, y, z;
		public double3(double x, double y, double z) { this.x = x; this.y = y; this.z = z; }
		public static implicit operator double3(UnityEngine.Vector3 v) => new double3(v.x, v.y, v.z);
	}

	public struct double4
	{
		public double x, y, z, w;
		public double4(double x, double y, double z, double w) { this.x = x; this.y = y; this.z = z; this.w = w; }
	}

	public struct int2
	{
		public int x, y;
		public int2(int x, int y) { this.x = x; this.y = y; }
		public int2(int v) { x = v; y = v; }
		public static readonly int2 zero = new int2(0);
		public static int2 operator +(int2 a, int2 b) => new int2(a.x + b.x, a.y + b.y);
		public static int2 operator -(int2 a, int2 b) => new int2(a.x - b.x, a.y - b.y);
		public static int2 operator *(int2 a, int b) => new int2(a.x * b, a.y * b);
		public static implicit operator int2(UnityEngine.Vector2Int v) => new int2(v.x, v.y);
		public static implicit operator UnityEngine.Vector2Int(int2 v) => new UnityEngine.Vector2Int(v.x, v.y);
		public override string ToString() => $"int2({x}, {y})";
	}

	public struct int3
	{
		public int x, y, z;
		public int3(int x, int y, int z) { this.x = x; this.y = y; this.z = z; }
		public int3(int v) { x = v; y = v; z = v; }
		public static readonly int3 zero = new int3(0);
		public static int3 operator +(int3 a, int3 b) => new int3(a.x + b.x, a.y + b.y, a.z + b.z);
		public static int3 operator -(int3 a, int3 b) => new int3(a.x - b.x, a.y - b.y, a.z - b.z);
		public static int3 operator *(int3 a, int b) => new int3(a.x * b, a.y * b, a.z * b);
		public static implicit operator int3(UnityEngine.Vector3Int v) => new int3(v.x, v.y, v.z);
		public static implicit operator UnityEngine.Vector3Int(int3 v) => new UnityEngine.Vector3Int(v.x, v.y, v.z);
		public override string ToString() => $"int3({x}, {y}, {z})";
	}

	public struct int4
	{
		public int x, y, z, w;
		public int4(int x, int y, int z, int w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public int4(int v) { x = v; y = v; z = v; w = v; }
		public static readonly int4 zero = new int4(0);
		public static int4 operator +(int4 a, int4 b) => new int4(a.x + b.x, a.y + b.y, a.z + b.z, a.w + b.w);
		public static int4 operator -(int4 a, int4 b) => new int4(a.x - b.x, a.y - b.y, a.z - b.z, a.w - b.w);
	}

	public struct uint2
	{
		public uint x, y;
		public uint2(uint x, uint y) { this.x = x; this.y = y; }
		public uint2(uint v) { x = v; y = v; }
	}

	public struct uint3
	{
		public uint x, y, z;
		public uint3(uint x, uint y, uint z) { this.x = x; this.y = y; this.z = z; }
		public uint3(uint v) { x = v; y = v; z = v; }
	}

	public struct uint4
	{
		public uint x, y, z, w;
		public uint4(uint x, uint y, uint z, uint w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public uint4(uint v) { x = v; y = v; z = v; w = v; }
	}

	public struct quaternion
	{
		public float x, y, z, w;
		public quaternion(float x, float y, float z, float w) { this.x = x; this.y = y; this.z = z; this.w = w; }
		public static readonly quaternion identity = new quaternion(0f, 0f, 0f, 1f);
		public static quaternion operator *(quaternion a, quaternion b)
		{
			return new quaternion(
					a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y,
					a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
					a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
					a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z);
		}
		public static quaternion operator *(quaternion q, float s) => new quaternion(q.x * s, q.y * s, q.z * s, q.w * s);
		public static float3 operator *(quaternion q, float3 v)
		{
			float x2 = q.x * 2f, y2 = q.y * 2f, z2 = q.z * 2f;
			float xx = q.x * x2, yy = q.y * y2, zz = q.z * z2;
			float xy = q.x * y2, xz = q.x * z2, yz = q.y * z2;
			float wx = q.w * x2, wy = q.w * y2, wz = q.w * z2;
			return new float3(
					(1f - (yy + zz)) * v.x + (xy - wz) * v.y + (xz + wy) * v.z,
					(xy + wz) * v.x + (1f - (xx + zz)) * v.y + (yz - wx) * v.z,
					(xz - wy) * v.x + (yz + wx) * v.y + (1f - (xx + yy)) * v.z);
		}
		public static implicit operator quaternion(UnityEngine.Quaternion q) => new quaternion(q.x, q.y, q.z, q.w);
		public static implicit operator UnityEngine.Quaternion(quaternion q) => new UnityEngine.Quaternion(q.x, q.y, q.z, q.w);
		public override string ToString() => $"quaternion({x}, {y}, {z}, {w})";
	}

	public struct float2x2
	{
		public float c0x, c0y, c1x, c1y;
		public float2x2(float m00, float m01, float m10, float m11) { c0x = m00; c0y = m10; c1x = m01; c1y = m11; }
		public static readonly float2x2 identity = new float2x2(1f, 0f, 0f, 1f);
	}

	public struct float3x3
	{
		public float3 c0, c1, c2;
		public float3x3(float3 c0, float3 c1, float3 c2) { this.c0 = c0; this.c1 = c1; this.c2 = c2; }
		public float3x3(float m00, float m01, float m02, float m10, float m11, float m12, float m20, float m21, float m22)
		{
			c0 = new float3(m00, m10, m20);
			c1 = new float3(m01, m11, m21);
			c2 = new float3(m02, m12, m22);
		}
		public static readonly float3x3 identity = new float3x3(1f, 0f, 0f, 0f, 1f, 0f, 0f, 0f, 1f);
		public static float3 operator *(float3x3 m, float3 v) => m.c0 * v.x + m.c1 * v.y + m.c2 * v.z;
	}

	public struct float4x4
	{
		public float4 c0, c1, c2, c3;
		public float4x4(float4 c0, float4 c1, float4 c2, float4 c3) { this.c0 = c0; this.c1 = c1; this.c2 = c2; this.c3 = c3; }
		public static readonly float4x4 identity = new float4x4(new float4(1f, 0f, 0f, 0f), new float4(0f, 1f, 0f, 0f), new float4(0f, 0f, 1f, 0f), new float4(0f, 0f, 0f, 1f));
	}

	public static class math
	{
		public const float PI = 3.14159265358979f;
		public const float TAU = 6.28318530717959f;
		public const float Infinity = float.PositiveInfinity;
		public const float NegativeInfinity = float.NegativeInfinity;
		public const float NaN = float.NaN;
		public const float Deg2Rad = PI / 180f;
		public const float Rad2Deg = 180f / PI;

		public static float clamp(float x, float a, float b) => x < a ? a : (x > b ? b : x);
		public static int clamp(int x, int a, int b) => x < a ? a : (x > b ? b : x);
		public static double clamp(double x, double a, double b) => x < a ? a : (x > b ? b : x);
		public static float2 clamp(float2 x, float2 a, float2 b) => new float2(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y));
		public static float3 clamp(float3 x, float3 a, float3 b) => new float3(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y), clamp(x.z, a.z, b.z));
		public static float4 clamp(float4 x, float4 a, float4 b) => new float4(clamp(x.x, a.x, b.x), clamp(x.y, a.y, b.y), clamp(x.z, a.z, b.z), clamp(x.w, a.w, b.w));
		public static float clamp01(float x) => clamp(x, 0f, 1f);

		public static float lerp(float a, float b, float t) => a + (b - a) * clamp01(t);
		public static float2 lerp(float2 a, float2 b, float t) => a + (b - a) * clamp01(t);
		public static float3 lerp(float3 a, float3 b, float t) => a + (b - a) * clamp01(t);
		public static float4 lerp(float4 a, float4 b, float t) => a + (b - a) * clamp01(t);
		public static float unlerp(float a, float b, float x) => Math.Abs(b - a) > 1e-12f ? (x - a) / (b - a) : 0f;
		public static float remap(float x, float a, float b, float c, float d) => lerp(c, d, unlerp(a, b, x));

		public static float min(float a, float b) => a < b ? a : b;
		public static float max(float a, float b) => a > b ? a : b;
		public static int min(int a, int b) => a < b ? a : b;
		public static int max(int a, int b) => a > b ? a : b;
		public static float2 min(float2 a, float2 b) => new float2(min(a.x, b.x), min(a.y, b.y));
		public static float3 min(float3 a, float3 b) => new float3(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z));
		public static float4 min(float4 a, float4 b) => new float4(min(a.x, b.x), min(a.y, b.y), min(a.z, b.z), min(a.w, b.w));
		public static float2 max(float2 a, float2 b) => new float2(max(a.x, b.x), max(a.y, b.y));
		public static float3 max(float3 a, float3 b) => new float3(max(a.x, b.x), max(a.y, b.y), max(a.z, b.z));
		public static float4 max(float4 a, float4 b) => new float4(max(a.x, b.x), max(a.y, b.y), max(a.z, b.z), max(a.w, b.w));

		public static float abs(float x) => Math.Abs(x);
		public static int abs(int x) => Math.Abs(x);
		public static float2 abs(float2 x) => new float2(abs(x.x), abs(x.y));
		public static float3 abs(float3 x) => new float3(abs(x.x), abs(x.y), abs(x.z));
		public static float4 abs(float4 x) => new float4(abs(x.x), abs(x.y), abs(x.z), abs(x.w));
		public static float sign(float x) => x > 0f ? 1f : (x < 0f ? -1f : 0f);
		public static float sin(float x) => (float)Math.Sin(x);
		public static float cos(float x) => (float)Math.Cos(x);
		public static float tan(float x) => (float)Math.Tan(x);
		public static float asin(float x) => (float)Math.Asin(x);
		public static float acos(float x) => (float)Math.Acos(x);
		public static float atan(float x) => (float)Math.Atan(x);
		public static float atan2(float y, float x) => (float)Math.Atan2(y, x);
		public static float sqrt(float x) => (float)Math.Sqrt(x);
		public static float rsqrt(float x) => 1f / (float)Math.Sqrt(x);
		public static float pow(float x, float y) => (float)Math.Pow(x, y);
		public static float exp(float x) => (float)Math.Exp(x);
		public static float log(float x) => (float)Math.Log(x);
		public static float log2(float x) => (float)Math.Log(x, 2);
		public static float log10(float x) => (float)Math.Log10(x);
		public static float floor(float x) => (float)Math.Floor(x);
		public static float ceil(float x) => (float)Math.Ceiling(x);
		public static float round(float x) => (float)Math.Round(x);
		public static float trunc(float x) => (float)Math.Truncate(x);
		public static float frac(float x) => x - floor(x);
		public static float fmod(float x, float y) => x % y;
		public static float saturate(float x) => clamp01(x);
		public static float radians(float x) => x * Deg2Rad;
		public static float degrees(float x) => x * Rad2Deg;
		public static float step(float y, float x) => x >= y ? 1f : 0f;
		public static float smoothstep(float a, float b, float x)
		{
			float t = clamp01((x - a) / (b - a));
			return t * t * (3f - 2f * t);
		}
		public static bool isfinite(float x) => !float.IsNaN(x) && !float.IsInfinity(x);
		public static bool isinf(float x) => float.IsInfinity(x);
		public static bool isnan(float x) => float.IsNaN(x);
		public static float dot(float2 a, float2 b) => a.x * b.x + a.y * b.y;
		public static float dot(float3 a, float3 b) => a.x * b.x + a.y * b.y + a.z * b.z;
		public static float dot(float4 a, float4 b) => a.x * b.x + a.y * b.y + a.z * b.z + a.w * b.w;
		public static float3 cross(float3 a, float3 b) => new float3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x);
		public static float length(float2 v) => sqrt(dot(v, v));
		public static float length(float3 v) => sqrt(dot(v, v));
		public static float length(float4 v) => sqrt(dot(v, v));
		public static float length(float v) => abs(v);
		public static float lengthsq(float2 v) => dot(v, v);
		public static float lengthsq(float3 v) => dot(v, v);
		public static float lengthsq(float4 v) => dot(v, v);
		public static float distance(float2 a, float2 b) => length(a - b);
		public static float distance(float3 a, float3 b) => length(a - b);
		public static float distance(float4 a, float4 b) => length(a - b);
		public static float2 normalize(float2 v) { float l = length(v); return l > 1e-12f ? v / l : float2.zero; }
		public static float3 normalize(float3 v) { float l = length(v); return l > 1e-12f ? v / l : float3.zero; }
		public static float4 normalize(float4 v) { float l = length(v); return l > 1e-12f ? v / l : float4.zero; }
		public static float3 mul(float3x3 m, float3 v) => m * v;
		public static float4 mul(float4x4 m, float4 v) => m.c0 * v.x + m.c1 * v.y + m.c2 * v.z + m.c3 * v.w;
		public static float3 mul(quaternion q, float3 v) => q * v;
		public static bool any(bool2 v) => v.x || v.y;
		public static bool any(bool3 v) => v.x || v.y || v.z;
		public static bool any(bool4 v) => v.x || v.y || v.z || v.w;
		public static bool all(bool2 v) => v.x && v.y;
		public static bool all(bool3 v) => v.x && v.y && v.z;
		public static bool all(bool4 v) => v.x && v.y && v.z && v.w;
		public static float3 forward(float3 v) => normalize(v);
		public static float select(float a, float b, bool c) => c ? b : a;
		public static float3 select(float3 a, float3 b, bool3 c) => new float3(c.x ? b.x : a.x, c.y ? b.y : a.y, c.z ? b.z : a.z);
		public static float3 project(float3 a, float3 b)
		{
			float denom = dot(b, b);
			return denom > 1e-12f ? b * (dot(a, b) / denom) : float3.zero;
		}
		public static float3 reflect(float3 i, float3 n) => i - 2f * dot(n, i) * n;
		public static float3 rotate(float3 v, quaternion q) => q * v;
		public static quaternion normalize(quaternion q)
		{
			float l = sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
			return l > 1e-12f ? new quaternion(q.x / l, q.y / l, q.z / l, q.w / l) : quaternion.identity;
		}
	}

	public struct Random
	{
		private uint _state;

		public Random(uint seed) { _state = seed == 0 ? 1u : seed; }

		private uint NextUInt()
		{
			_state = _state * 747796405u + 2891336453u;
			uint result = ((_state >> ((int)((_state >> 28) + 4u))) ^ _state) * 277803737u;
			return (result >> 22) ^ result;
		}

		public float NextFloat() => (NextUInt() & 0x00FFFFFFu) / 16777216f;
		public float NextFloat(float min, float max) => min + NextFloat() * (max - min);
		public int NextInt() => (int)(NextUInt() & 0x7FFFFFFFu);
		public int NextInt(int min, int max) => min + (int)(NextUInt() % (uint)Math.Max(1, max - min));
		public float2 NextFloat2() => new float2(NextFloat(), NextFloat());
		public float3 NextFloat3() => new float3(NextFloat(), NextFloat(), NextFloat());
		public float4 NextFloat4() => new float4(NextFloat(), NextFloat(), NextFloat(), NextFloat());
	}
}
