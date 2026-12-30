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
