namespace UnityEngine
{
	/// <summary>Axis-aligned bounding box.</summary>
	public struct Bounds
	{
		public Vector3 center;
		public Vector3 size;
		public Vector3 extents
		{
			get => size * 0.5f;
			set => size = value * 2f;
		}

		public Vector3 min
		{
			get => center - extents;
			set
			{
				Vector3 oldMax = max;
				center = (value + oldMax) * 0.5f;
				size = oldMax - value;
			}
		}

		public Vector3 max
		{
			get => center + extents;
			set
			{
				Vector3 oldMin = min;
				center = (oldMin + value) * 0.5f;
				size = value - oldMin;
			}
		}

		public Bounds(Vector3 center, Vector3 size)
		{
			this.center = center;
			this.size = size;
		}

		public bool Contains(Vector3 point)
		{
			return point.x >= min.x && point.x <= max.x &&
			       point.y >= min.y && point.y <= max.y &&
			       point.z >= min.z && point.z <= max.z;
		}

		public bool Intersects(Bounds other)
		{
			return min.x <= other.max.x && max.x >= other.min.x &&
			       min.y <= other.max.y && max.y >= other.min.y &&
			       min.z <= other.max.z && max.z >= other.min.z;
		}

		public float SqrDistance(Vector3 point) => Vector3.SqrMagnitude(Vector3.Max(min - point, Vector3.Max(Vector3.zero, point - max)));

		public Vector3 ClosestPoint(Vector3 point)
		{
			float cx = point.x < min.x ? min.x : (point.x > max.x ? max.x : point.x);
			float cy = point.y < min.y ? min.y : (point.y > max.y ? max.y : point.y);
			float cz = point.z < min.z ? min.z : (point.z > max.z ? max.z : point.z);
			return new Vector3(cx, cy, cz);
		}

		public void SetMinMax(Vector3 min, Vector3 max)
		{
			center = (min + max) * 0.5f;
			size = max - min;
		}

		public void Encapsulate(Vector3 point)
		{
			Vector3 lo = Vector3.Min(min, point);
			Vector3 hi = Vector3.Max(max, point);
			SetMinMax(lo, hi);
		}

		public void Encapsulate(Bounds bounds)
		{
			Encapsulate(bounds.center - bounds.extents);
			Encapsulate(bounds.center + bounds.extents);
		}

		public void Expand(float amount)
		{
			size += Vector3.one * (amount * 2f);
		}

		public void Expand(Vector3 amount)
		{
			size += amount * 2f;
		}

		public bool IntersectRay(Ray ray, out float distance)
		{
			distance = 0f;
			Vector3 dir = ray.direction;
			Vector3 origin = ray.origin;
			float tmin = float.NegativeInfinity;
			float tmax = float.PositiveInfinity;
			for (int axis = 0; axis < 3; axis++)
			{
				float o = origin[axis];
				float d = dir[axis];
				float lo = min[axis];
				float hi = max[axis];
				if (Mathf.Abs(d) < 1e-6f)
				{
					if (o < lo || o > hi)
					{
						return false;
					}
				}
				else
				{
					float t1 = (lo - o) / d;
					float t2 = (hi - o) / d;
					if (t1 > t2)
					{
						float tmp = t1;
						t1 = t2;
						t2 = tmp;
					}
					if (t1 > tmin) tmin = t1;
					if (t2 < tmax) tmax = t2;
					if (tmin > tmax) return false;
				}
			}
			if (tmax < 0f)
			{
				return false;
			}
			distance = tmin >= 0f ? tmin : tmax;
			return true;
		}

		public bool IntersectRay(Ray ray) => IntersectRay(ray, out _);

		public override string ToString() => $"Center: {center}, Extents: {extents}";
	}
}
