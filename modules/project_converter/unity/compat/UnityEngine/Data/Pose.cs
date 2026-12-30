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
