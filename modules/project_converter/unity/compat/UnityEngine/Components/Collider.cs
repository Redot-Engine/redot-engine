namespace UnityEngine
{
	/// <summary>
	/// Base wrapper for physics colliders attached to a GameObject. The importer
	/// represents Unity colliders as Godot CollisionShape3D children; scripts can
	/// still query and toggle the wrapper through GetComponent&lt;Collider&gt;().
	/// </summary>
	public class Collider : ComponentBase
	{
		public bool isTrigger { get; set; } = false;

		public Rigidbody? attachedRigidbody => gameObject?.GetComponent<Rigidbody>();

		public Bounds bounds
		{
			get
			{
				Vector3 center = transform.position;
				return new Bounds(center, Vector3.one);
			}
		}

		public Vector3 ClosestPoint(Vector3 position) => bounds.center;
		public bool Raycast(Ray ray, out RaycastHit hitInfo, float maxDistance)
		{
			hitInfo = default;
			return false;
		}
	}

	public class BoxCollider : Collider
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public Vector3 size { get; set; } = Vector3.one;
	}

	public class SphereCollider : Collider
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public float radius { get; set; } = 0.5f;
	}

	public class CapsuleCollider : Collider
	{
		public Vector3 center { get; set; } = Vector3.zero;
		public float radius { get; set; } = 0.5f;
		public float height { get; set; } = 2f;
		public int direction { get; set; } = 1;
	}
}
