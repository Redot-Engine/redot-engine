using System;

namespace UnityEngine
{
    public struct Vector3
    {
		Godot.Vector3 vec;

		public const float kEpsilon = 1E-05f;

		public static readonly Vector3 positiveInfinity = new Vector3 (float.PositiveInfinity, float.PositiveInfinity, float.PositiveInfinity);
		public static readonly Vector3 negativeInfinity = new Vector3 (float.NegativeInfinity, float.NegativeInfinity, float.NegativeInfinity);
		public static readonly Vector3 back = new Vector3 (0f, 0f, -1f);
		public static readonly Vector3 forward = new Vector3 (0f, 0f, 1f);
		public static readonly Vector3 right = new Vector3 (1f, 0f, 0f);
		public static readonly Vector3 left = new Vector3 (-1f, 0f, 0f);
		public static readonly Vector3 down = new Vector3 (0f, -1f, 0f);
		public static readonly Vector3 one = new Vector3 (1f, 1f, 1f);
		public static readonly Vector3 zero = new Vector3 (0f, 0f, 0f);
		public static readonly Vector3 up = new Vector3 (0f, 1f, 0f);


		public float x { get { return vec.X; } set { vec.X = value; } }
		public float y { get { return vec.Y; } set { vec.Y = value; } }
		public float z { get { return vec.Z; } set { vec.Z = value; } }


		//
		// Constructors
		//
		public Vector3 (float x, float y)
		{
			vec.X = x;
			vec.Y = y;
			vec.Z = 0f;
		}


		public Vector3(float x, float y, float z)
        {
            vec.X = x;
            vec.Y = y;
            vec.Z = z;
        }


		//
		// Conversion Methods
		//
		public static implicit operator Godot.Vector3 (Vector3 vec)
		{
			return new Godot.Vector3(vec.x, vec.y, vec.z);
		}


		public static implicit operator Vector3 (Godot.Vector3 vec)
		{
			return new Vector3(vec.X, vec.Y, vec.Z);
		}


		//
		// Indexer
		//
		public float this [int index] {
			get {
				float result;
				switch (index) {
					case 0:
						result = vec.X;
						break;
					case 1:
						result = vec.Y;
						break;
					case 2:
						result = vec.Z;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector3 index!");
				}
				return result;
			}
			set {
				switch (index) {
					case 0:
						vec.X = value;
						break;
					case 1:
						vec.Y = value;
						break;
					case 2:
						vec.Z = value;
						break;
					default:
						throw new IndexOutOfRangeException ("Invalid Vector3 index!");
				}
			}
		}


		//
		// Operators
		//
		public static Vector3 operator + (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x + b.x, a.y + b.y, a.z + b.z);
		}

		public static Vector3 operator / (Vector3 a, float d)
		{
			return new Vector3 (a.x / d, a.y / d, a.z / d);
		}

		public static bool operator == (Vector3 lhs, Vector3 rhs)
		{
			return Vector3.SqrMagnitude (lhs - rhs) < 9.99999944E-11f;
		}

		public static bool operator != (Vector3 lhs, Vector3 rhs)
		{
			return !(lhs == rhs);
		}

		public static Vector3 operator * (Vector3 a, float d)
		{
			return new Vector3 (a.x * d, a.y * d, a.z * d);
		}

		public static Vector3 operator * (float d, Vector3 a)
		{
			return new Vector3 (a.x * d, a.y * d, a.z * d);
		}

		public static Vector3 operator * (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x * b.x, a.y * b.y, a.z * b.z);
		}

		public static Vector3 operator - (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x - b.x, a.y - b.y, a.z - b.z);
		}

		public static Vector3 operator - (Vector3 a)
		{
			return new Vector3 (-a.x, -a.y, -a.z);
		}


		//
		// Properties
		//
		public float magnitude
		{
			get
			{
				return Mathf.Sqrt (vec.X * vec.X + vec.Y * vec.Y + vec.Z * vec.Z);
			}
		}

		public Vector3 normalized
		{
			get
			{
				return Vector3.Normalize (this);
			}
		}

		public float sqrMagnitude
		{
			get
			{
				return vec.X * vec.X + vec.Y * vec.Y + vec.Z * vec.Z;
			}
		}


		//
		// Static Methods
		//
		public static float Angle (Vector3 from, Vector3 to)
		{
			return Mathf.Acos (Mathf.Clamp (Vector3.Dot (from.normalized, to.normalized), -1f, 1f)) * 57.29578f;
		}


		public static Vector3 ClampMagnitude (Vector3 vector, float maxLength)
		{
			Vector3 result;
			if (vector.sqrMagnitude > maxLength * maxLength) {
				result = vector.normalized * maxLength;
			} else {
				result = vector;
			}
			return result;
		}

		public static Vector3 Cross (Vector3 lhs, Vector3 rhs)
		{
			return new Vector3 (lhs.y * rhs.z - lhs.z * rhs.y, lhs.z * rhs.x - lhs.x * rhs.z, lhs.x * rhs.y - lhs.y * rhs.x);
		}

		public static float Distance (Vector3 a, Vector3 b)
		{
			Vector3 vector = new Vector3 (a.x - b.x, a.y - b.y, a.z - b.z);
			return Mathf.Sqrt (vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
		}

		public static float Dot (Vector3 lhs, Vector3 rhs)
		{
			return lhs.x * rhs.x + lhs.y * rhs.y + lhs.z * rhs.z;
		}

		public static Vector3 Lerp (Vector3 a, Vector3 b, float t)
		{
			t = Mathf.Clamp01 (t);
			return new Vector3 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
		}

		public static Vector3 LerpUnclamped (Vector3 a, Vector3 b, float t)
		{
			return new Vector3 (a.x + (b.x - a.x) * t, a.y + (b.y - a.y) * t, a.z + (b.z - a.z) * t);
		}

		public static float Magnitude (Vector3 vector)
		{
			return Mathf.Sqrt (vector.x * vector.x + vector.y * vector.y + vector.z * vector.z);
		}

		public static Vector3 Max (Vector3 lhs, Vector3 rhs)
		{
			return new Vector3 (Mathf.Max (lhs.x, rhs.x), Mathf.Max (lhs.y, rhs.y), Mathf.Max (lhs.z, rhs.z));
		}

		public static Vector3 Min (Vector3 lhs, Vector3 rhs)
		{
			return new Vector3 (Mathf.Min (lhs.x, rhs.x), Mathf.Min (lhs.y, rhs.y), Mathf.Min (lhs.z, rhs.z));
		}

		public static Vector3 MoveTowards (Vector3 current, Vector3 target, float maxDistanceDelta)
		{
			Vector3 a = target - current;
			float magnitude = a.magnitude;
			Vector3 result;
			if (magnitude <= maxDistanceDelta || magnitude < 1.401298E-45f) {
				result = target;
			} else {
				result = current + a / magnitude * maxDistanceDelta;
			}
			return result;
		}

		public static Vector3 Normalize (Vector3 value)
		{
			float num = Vector3.Magnitude (value);
			Vector3 result;
			if (num > 1E-05f) {
				result = value / num;
			} else {
				result = Vector3.zero;
			}
			return result;
		}

		/*public static void OrthoNormalize (ref Vector3 normal, ref Vector3 tangent)
		{
			Vector3.Internal_OrthoNormalize2 (ref normal, ref tangent);
		}

		public static void OrthoNormalize (ref Vector3 normal, ref Vector3 tangent, ref Vector3 binormal)
		{
			Vector3.Internal_OrthoNormalize3 (ref normal, ref tangent, ref binormal);
		}*/

		public static Vector3 Project (Vector3 vector, Vector3 onNormal)
		{
			float num = Vector3.Dot (onNormal, onNormal);
			Vector3 result;
			if (num < Mathf.Epsilon) {
				result = Vector3.zero;
			} else {
				result = onNormal * Vector3.Dot (vector, onNormal) / num;
			}
			return result;
		}

		public static Vector3 ProjectOnPlane (Vector3 vector, Vector3 planeNormal)
		{
			return vector - Vector3.Project (vector, planeNormal);
		}

		public static Vector3 Reflect (Vector3 inDirection, Vector3 inNormal)
		{
			return -2f * Vector3.Dot (inNormal, inDirection) * inNormal + inDirection;
		}

		/*public static Vector3 RotateTowards (Vector3 current, Vector3 target, float maxRadiansDelta, float maxMagnitudeDelta)
		{
			Vector3 result;
			Vector3.INTERNAL_CALL_RotateTowards (ref current, ref target, maxRadiansDelta, maxMagnitudeDelta, out result);
			return result;
		}*/

		public static Vector3 Scale (Vector3 a, Vector3 b)
		{
			return new Vector3 (a.x * b.x, a.y * b.y, a.z * b.z);
		}

		public static float SignedAngle (Vector3 from, Vector3 to, Vector3 axis)
		{
			Vector3 normalized = from.normalized;
			Vector3 normalized2 = to.normalized;
			float num = Mathf.Acos (Mathf.Clamp (Vector3.Dot (normalized, normalized2), -1f, 1f)) * 57.29578f;
			float num2 = Mathf.Sign (Vector3.Dot (axis, Vector3.Cross (normalized, normalized2)));
			return num * num2;
		}


		public static Vector3 Slerp (Vector3 a, Vector3 b, float t)
		{
			return SlerpUnclamped (a, b, Mathf.Clamp01 (t));
		}

		public static Vector3 SlerpUnclamped (Vector3 a, Vector3 b, float t)
		{
			float ma = a.magnitude;
			float mb = b.magnitude;
			if (ma < 1e-6f || mb < 1e-6f)
			{
				return LerpUnclamped (a, b, t);
			}
			Vector3 na = a / ma;
			Vector3 nb = b / mb;
			float dot = Mathf.Clamp (Dot (na, nb), -1f, 1f);
			float angle = Mathf.Acos (dot);
			if (angle < 1e-6f)
			{
				return LerpUnclamped (a, b, t);
			}
			if (Mathf.Abs (angle - Mathf.PI) < 1e-5f)
			{
				Vector3 perp = Cross (na, Mathf.Abs (na.x) < 0.9f ? Vector3.right : Vector3.up).normalized;
				float sinAngle = Mathf.Sin (angle);
				Vector3 dir = na * Mathf.Cos ((1f - t) * angle) + perp * Mathf.Sin ((1f - t) * angle);
				Vector3 dirB = nb * Mathf.Cos (t * angle) + perp * Mathf.Sin (t * angle);
				return LerpUnclamped (a, b, t).normalized * Mathf.LerpUnclamped (ma, mb, t) * 0.5f
					+ (dir * ma * (1f - t) + dirB * mb * t) * 0.5f;
			}
			float invSin = 1f / Mathf.Sin (angle);
			float wa = Mathf.Sin ((1f - t) * angle) * invSin;
			float wb = Mathf.Sin (t * angle) * invSin;
			return (na * wa + nb * wb) * Mathf.LerpUnclamped (ma, mb, t);
		}

		public static Vector3 SmoothDamp (Vector3 current, Vector3 target, ref Vector3 currentVelocity, float smoothTime)
		{
			float deltaTime = Time.deltaTime;
			float maxSpeed = float.PositiveInfinity;
			return Vector3.SmoothDamp (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		public static Vector3 SmoothDamp (Vector3 current, Vector3 target, ref Vector3 currentVelocity, float smoothTime, float maxSpeed)
		{
			float deltaTime = Time.deltaTime;
			return Vector3.SmoothDamp (current, target, ref currentVelocity, smoothTime, maxSpeed, deltaTime);
		}

		public static Vector3 SmoothDamp (Vector3 current, Vector3 target, ref Vector3 currentVelocity, float smoothTime, float maxSpeed, float deltaTime)
		{
			smoothTime = Mathf.Max (0.0001f, smoothTime);
			float num = 2f / smoothTime;
			float num2 = num * deltaTime;
			float d = 1f / (1f + num2 + 0.48f * num2 * num2 + 0.235f * num2 * num2 * num2);
			Vector3 vector = current - target;
			Vector3 vector2 = target;
			float maxLength = maxSpeed * smoothTime;
			vector = Vector3.ClampMagnitude (vector, maxLength);
			target = current - vector;
			Vector3 vector3 = (currentVelocity + num * vector) * deltaTime;
			currentVelocity = (currentVelocity - num * vector3) * d;
			Vector3 vector4 = target + (vector + vector3) * d;
			if (Vector3.Dot (vector2 - current, vector4 - vector2) > 0f) {
				vector4 = vector2;
				currentVelocity = (vector4 - vector2) / deltaTime;
			}
			return vector4;
		}

		public static float SqrMagnitude (Vector3 vector)
		{
			return vector.x * vector.x + vector.y * vector.y + vector.z * vector.z;
		}

		//
		// Methods
		//
		public override bool Equals (object other)
		{
			bool result;
			if (!(other is Vector3)) {
				result = false;
			} else {
				Vector3 vector = (Vector3)other;
				result = (vec.X.Equals (vector.x) && vec.Y.Equals (vector.y) && vec.Z.Equals (vector.z));
			}
			return result;
		}

		public override int GetHashCode ()
		{
			return vec.X.GetHashCode () ^ vec.Y.GetHashCode () << 2 ^ vec.Z.GetHashCode () >> 2;
		}

		public void Normalize ()
		{
			float num = Vector3.Magnitude (this);
			if (num > 1E-05f) {
				vec.X /= num;
				vec.Y /= num;
				vec.Z /= num;
			} else {
				vec = Godot.Vector3.Zero;
			}
		}

		public void Scale (Vector3 scale)
		{
			vec.X *= scale.x;
			vec.Y *= scale.y;
			vec.Z *= scale.z;
		}

		public void Set (float newX, float newY, float newZ)
		{
			vec.X = newX;
			vec.Y = newY;
			vec.Z = newZ;
		}

		public string ToString (string format)
		{
			return string.Format ("({0}, {1}, {2})", vec.X.ToString (format), vec.Y.ToString (format), vec.Z.ToString (format));
		}

		public bool Compare(Vector3 other, float precision = 0.0001f)
		{
			float tolerance = precision > 0f ? 1f / precision : 0.0001f;
			Vector3 delta = this - other;
			return delta.sqrMagnitude < tolerance * tolerance;
		}

		public override string ToString ()
		{
			return string.Format ("({0:F1}, {1:F1}, {2:F1})", vec.X, vec.Y, vec.Z);
		}
	}
}

namespace UnityEngine
{
	/// <summary>
	/// A mathematical plane in 3D space. Mirrors UnityEngine.Plane so geometry
	/// queries in converted scripts (camera collision, clipping, ray tests) work.
	/// </summary>
	public struct Plane
	{
		private Vector3 m_Normal;
		private float m_Distance;

		public Vector3 normal
		{
			get => m_Normal;
			set
			{
				m_Normal = value.normalized;
			}
		}

		public float distance
		{
			get => m_Distance;
			set => m_Distance = value;
		}

		public Plane(Vector3 inNormal, Vector3 inPoint)
		{
			m_Normal = inNormal.normalized;
			m_Distance = -Vector3.Dot(m_Normal, inPoint);
		}

		public Plane(Vector3 inNormal, float d)
		{
			m_Normal = inNormal.normalized;
			m_Distance = d;
		}

		public Plane(Vector3 a, Vector3 b, Vector3 c)
		{
			m_Normal = Vector3.Cross(b - a, c - a).normalized;
			m_Distance = -Vector3.Dot(m_Normal, a);
		}

		public void SetNormalAndPosition(Vector3 inNormal, Vector3 inPoint)
		{
			m_Normal = inNormal.normalized;
			m_Distance = -Vector3.Dot(m_Normal, inPoint);
		}

		public void Set3Points(Vector3 a, Vector3 b, Vector3 c)
		{
			m_Normal = Vector3.Cross(b - a, c - a).normalized;
			m_Distance = -Vector3.Dot(m_Normal, a);
		}

		public void Flip()
		{
			m_Normal = -m_Normal;
			m_Distance = -m_Distance;
		}

		public void Translate(Vector3 translation)
		{
			m_Distance += Vector3.Dot(m_Normal, translation);
		}

		public static Plane Translate(Plane plane, Vector3 translation)
		{
			plane.Translate(translation);
			return plane;
		}

		public Vector3 ClosestPointOnPlane(Vector3 point)
		{
			float dist = Vector3.Dot(m_Normal, point) + m_Distance;
			return point - m_Normal * dist;
		}

		public float GetDistanceToPoint(Vector3 point)
		{
			return Vector3.Dot(m_Normal, point) + m_Distance;
		}

		public bool GetSide(Vector3 point)
		{
			return GetDistanceToPoint(point) > 0f;
		}

		public bool SameSide(Vector3 inPt0, Vector3 inPt1)
		{
			float d0 = GetDistanceToPoint(inPt0);
			float d1 = GetDistanceToPoint(inPt1);
			return (d0 > 0f && d1 > 0f) || (d0 <= 0f && d1 <= 0f);
		}

		public bool Raycast(Ray ray, out float enter)
		{
			float vdot = Vector3.Dot(ray.direction, m_Normal);
			float ndot = -Vector3.Dot(ray.origin, m_Normal) - m_Distance;
			if (Mathf.Approximately(vdot, 0f))
			{
				enter = 0f;
				return false;
			}
			enter = ndot / vdot;
			return enter > 0f;
		}
	}
}

namespace UnityEngine
{
	public struct Pose
	{
		public Vector3 position;
		public Quaternion rotation;

		public Vector3 forward => rotation * Vector3.forward;
		public Vector3 up => rotation * Vector3.up;
		public Vector3 right => rotation * Vector3.right;

		public Pose(Vector3 position, Quaternion rotation)
		{
			this.position = position;
			this.rotation = rotation;
		}

		public Pose(Vector3 position)
			: this(position, Quaternion.identity) { }

		public Pose(Transform transform)
			: this(transform != null ? transform.position : Vector3.zero,
				transform != null ? transform.rotation : Quaternion.identity) { }

		public static Pose identity => new Pose(Vector3.zero, Quaternion.identity);

		public Vector3 GetTransformedBy(Pose lhs)
		{
			return lhs.position + lhs.rotation * position;
		}

		public static Pose operator *(Pose lhs, Pose rhs)
		{
			return new Pose(lhs.position + lhs.rotation * rhs.position, lhs.rotation * rhs.rotation);
		}

		public override string ToString() => $"Position: {position}, Rotation: {rotation}";
	}
}

namespace UnityEngine
{
	public struct RectInt : IEquatable<RectInt>
	{
		private int m_XMin;
		private int m_YMin;
		private int m_Width;
		private int m_Height;

		public int x
		{
			get => m_XMin;
			set => m_XMin = value;
		}

		public int y
		{
			get => m_YMin;
			set => m_YMin = value;
		}

		public int width
		{
			get => m_Width;
			set => m_Width = value;
		}

		public int height
		{
			get => m_Height;
			set => m_Height = value;
		}

		public int xMin
		{
			get => Math.Min(m_XMin, m_XMin + m_Width);
			set
			{
				int xMax = this.xMax;
				m_XMin = value;
				m_Width = xMax - m_XMin;
			}
		}

		public int yMin
		{
			get => Math.Min(m_YMin, m_YMin + m_Height);
			set
			{
				int yMax = this.yMax;
				m_YMin = value;
				m_Height = yMax - m_YMin;
			}
		}

		public int xMax
		{
			get => m_XMin + m_Width;
			set => m_Width = value - m_XMin;
		}

		public int yMax
		{
			get => m_YMin + m_Height;
			set => m_Height = value - m_YMin;
		}

		public Vector2Int position
		{
			get => new Vector2Int(m_XMin, m_YMin);
			set
			{
				m_XMin = value.x;
				m_YMin = value.y;
			}
		}

		public Vector2Int size
		{
			get => new Vector2Int(m_Width, m_Height);
			set
			{
				m_Width = value.x;
				m_Height = value.y;
			}
		}

		public Vector2Int min
		{
			get => new Vector2Int(xMin, yMin);
			set
			{
				xMin = value.x;
				yMin = value.y;
			}
		}

		public Vector2Int max
		{
			get => new Vector2Int(xMax, yMax);
			set
			{
				xMax = value.x;
				yMax = value.y;
			}
		}

		public Vector2 center => new Vector2(m_XMin + m_Width / 2f, m_YMin + m_Height / 2f);

		public RectInt(int xMin, int yMin, int width, int height)
		{
			m_XMin = xMin;
			m_YMin = yMin;
			m_Width = width;
			m_Height = height;
		}

		public RectInt(Vector2Int position, Vector2Int size)
		{
			m_XMin = position.x;
			m_YMin = position.y;
			m_Width = size.x;
			m_Height = size.y;
		}

		public void SetMinMax(Vector2Int minPosition, Vector2Int maxPosition)
		{
			min = minPosition;
			max = maxPosition;
		}

		public bool Contains(Vector2Int position) => position.x >= xMin && position.x < xMax && position.y >= yMin && position.y < yMax;

		public bool Overlaps(RectInt other) => other.xMin < xMax && other.xMax > xMin && other.yMin < yMax && other.yMax > yMin;

		public bool Equals(RectInt other) => m_XMin == other.m_XMin && m_YMin == other.m_YMin && m_Width == other.m_Width && m_Height == other.m_Height;

		public override bool Equals(object obj) => obj is RectInt other && Equals(other);

		public override int GetHashCode() => HashCode.Combine(m_XMin, m_YMin, m_Width, m_Height);

		public static bool operator ==(RectInt left, RectInt right) => left.Equals(right);

		public static bool operator !=(RectInt left, RectInt right) => !left.Equals(right);

		public override string ToString() => $"(x:{x}, y:{y}, width:{width}, height:{height})";

		public static RectInt zero => new RectInt(0, 0, 0, 0);
	}
}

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
