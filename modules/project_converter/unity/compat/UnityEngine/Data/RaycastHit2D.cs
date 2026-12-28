namespace UnityEngine
{
	public struct RaycastHit2D
	{
		public Collider2D? collider { get; set; }
		public Vector2 point { get; set; }
		public Vector2 normal { get; set; }
		public float distance { get; set; }
		public float fraction { get; set; }
		public Vector2 centroid { get; set; }
		public Rigidbody2D? rigidbody { get; set; }
		public Transform? transform => collider?.transform;

		public static implicit operator bool(RaycastHit2D hit)
		{
			return hit.collider != null;
		}
	}
}
