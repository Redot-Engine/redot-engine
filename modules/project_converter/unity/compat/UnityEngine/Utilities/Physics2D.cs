using System;

namespace UnityEngine
{
	public struct ContactFilter2D
	{
		public bool useTriggers;
		public bool useLayerMask;
		public bool useDepth;
		public bool useOutsideDepth;
		public bool useNormalAngle;
		public bool useOutsideNormalAngle;
		public LayerMask layerMask;
		public float minDepth;
		public float maxDepth;
		public float minNormalAngle;
		public float maxNormalAngle;
		public bool isFiltering => useTriggers || useLayerMask || useDepth || useNormalAngle;

		public ContactFilter2D NoFilter()
		{
			return default;
		}

		public void SetLayerMask(LayerMask layerMask)
		{
			this.layerMask = layerMask;
			useLayerMask = true;
		}

		public void ClearLayerMask()
		{
			useLayerMask = false;
		}

		public void SetDepth(float minDepth, float maxDepth)
		{
			this.minDepth = minDepth;
			this.maxDepth = maxDepth;
		}

		public void ClearDepth() { }
		public void SetNormalAngle(float minNormalAngle, float maxNormalAngle)
		{
			this.minNormalAngle = minNormalAngle;
			this.maxNormalAngle = maxNormalAngle;
		}
		public void ClearNormalAngle() { }
	}

	/// <summary>
	/// 2D physics queries. The compatibility layer keeps the API surface so
	/// converted scripts compile; queries that need physics space integration
	/// return empty results unless a matching Godot 2D space is present.
	/// </summary>
	public static class Physics2D
	{
		public const int DefaultRaycastLayers = -5;
		public const int AllLayers = -1;
		public const int IgnoreRaycastLayer = 4;

		public static Vector2 gravity { get; set; } = new Vector2(0f, -9.81f);
		public static bool queriesHitTriggers { get; set; } = true;
		public static bool queriesStartInColliders { get; set; } = true;
		public static bool autoSyncTransforms { get; set; } = false;
		public static bool callbacksOnDisable { get; set; } = true;
		public static int velocityIterations { get; set; } = 8;
		public static int positionIterations { get; set; } = 3;
		public static bool reuseCollisionCallbacks { get; set; } = true;

		public static void Simulate(float step) { }
		public static void SyncTransforms() { }
		public static bool IgnoreCollision(Collider2D collider1, Collider2D collider2, bool ignore = true) => false;
		public static bool GetIgnoreCollision(Collider2D collider1, Collider2D collider2) => false;
		public static void IgnoreLayerCollision(int layer1, int layer2, bool ignore = true) { }
		public static bool GetIgnoreLayerCollision(int layer1, int layer2) => false;

		private static RaycastHit2D EmptyHit() => default;

		public static Collider2D? OverlapCircle(Vector2 point, float radius, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D? OverlapCircle(Vector2 point, float radius, int layerMask, float minDepth) => null;
		public static Collider2D? OverlapCircle(Vector2 point, float radius, int layerMask, float minDepth, float maxDepth) => null;

		public static Collider2D[] OverlapCircleAll(Vector2 point, float radius, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();
		public static int OverlapCircle(Vector2 point, float radius, ContactFilter2D contactFilter, Collider2D[] results) => 0;
		public static int OverlapCircle(Vector2 point, float radius, ContactFilter2D contactFilter, System.Collections.Generic.List<Collider2D> results) => 0;
		public static int OverlapCircleNonAlloc(Vector2 point, float radius, Collider2D[] results, int layerMask = DefaultRaycastLayers) => 0;

		public static Collider2D? OverlapBox(Vector2 point, Vector2 size, float angle, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D? OverlapBox(Vector2 point, Vector2 size, float angle, int layerMask, float minDepth) => null;
		public static Collider2D? OverlapBox(Vector2 point, Vector2 size, float angle, int layerMask, float minDepth, float maxDepth) => null;
		public static Collider2D[] OverlapBoxAll(Vector2 point, Vector2 size, float angle, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();
		public static int OverlapBox(Vector2 point, Vector2 size, float angle, ContactFilter2D contactFilter, Collider2D[] results) => 0;
		public static int OverlapBoxNonAlloc(Vector2 point, Vector2 size, float angle, Collider2D[] results, int layerMask = DefaultRaycastLayers) => 0;

		public static Collider2D? OverlapArea(Vector2 pointA, Vector2 pointB, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D[] OverlapAreaAll(Vector2 pointA, Vector2 pointB, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();

		public static Collider2D? OverlapPoint(Vector2 point, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D[] OverlapPointAll(Vector2 point, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();

		public static Collider2D? OverlapCapsule(Vector2 point, Vector2 size, CapsuleDirection2D direction, float angle, int layerMask = DefaultRaycastLayers) => null;
		public static Collider2D[] OverlapCapsuleAll(Vector2 point, Vector2 size, CapsuleDirection2D direction, float angle, int layerMask = DefaultRaycastLayers) => Array.Empty<Collider2D>();

		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance, int layerMask) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance, int layerMask, float minDepth) => EmptyHit();
		public static RaycastHit2D Raycast(Vector2 origin, Vector2 direction, float distance, int layerMask, float minDepth, float maxDepth) => EmptyHit();
		public static int Raycast(Vector2 origin, Vector2 direction, ContactFilter2D contactFilter, RaycastHit2D[] results) => 0;
		public static int Raycast(Vector2 origin, Vector2 direction, ContactFilter2D contactFilter, RaycastHit2D[] results, float distance) => 0;
		public static int Raycast(Vector2 origin, Vector2 direction, ContactFilter2D contactFilter, System.Collections.Generic.List<RaycastHit2D> results, float distance = Mathf.Infinity) => 0;
		public static int RaycastNonAlloc(Vector2 origin, Vector2 direction, RaycastHit2D[] results) => 0;
		public static int RaycastNonAlloc(Vector2 origin, Vector2 direction, RaycastHit2D[] results, float distance) => 0;
		public static int RaycastNonAlloc(Vector2 origin, Vector2 direction, RaycastHit2D[] results, float distance, int layerMask) => 0;
		public static RaycastHit2D[] RaycastAll(Vector2 origin, Vector2 direction) => Array.Empty<RaycastHit2D>();
		public static RaycastHit2D[] RaycastAll(Vector2 origin, Vector2 direction, float distance) => Array.Empty<RaycastHit2D>();
		public static RaycastHit2D[] RaycastAll(Vector2 origin, Vector2 direction, float distance, int layerMask) => Array.Empty<RaycastHit2D>();

		public static RaycastHit2D Linecast(Vector2 start, Vector2 end) => EmptyHit();
		public static RaycastHit2D Linecast(Vector2 start, Vector2 end, int layerMask) => EmptyHit();
		public static RaycastHit2D Linecast(Vector2 start, Vector2 end, int layerMask, bool includeTriggers) => EmptyHit();
		public static RaycastHit2D[] LinecastAll(Vector2 start, Vector2 end, int layerMask = DefaultRaycastLayers) => Array.Empty<RaycastHit2D>();
		public static int LinecastNonAlloc(Vector2 start, Vector2 end, RaycastHit2D[] results, int layerMask = DefaultRaycastLayers) => 0;

		public static RaycastHit2D CircleCast(Vector2 origin, float radius, Vector2 direction) => EmptyHit();
		public static RaycastHit2D CircleCast(Vector2 origin, float radius, Vector2 direction, float distance) => EmptyHit();
		public static RaycastHit2D CircleCast(Vector2 origin, float radius, Vector2 direction, float distance, int layerMask) => EmptyHit();
		public static RaycastHit2D[] CircleCastAll(Vector2 origin, float radius, Vector2 direction, float distance = Mathf.Infinity, int layerMask = DefaultRaycastLayers) => Array.Empty<RaycastHit2D>();

		public static RaycastHit2D BoxCast(Vector2 origin, Vector2 size, float angle, Vector2 direction) => EmptyHit();
		public static RaycastHit2D BoxCast(Vector2 origin, Vector2 size, float angle, Vector2 direction, float distance) => EmptyHit();
		public static RaycastHit2D BoxCast(Vector2 origin, Vector2 size, float angle, Vector2 direction, float distance, int layerMask) => EmptyHit();
		public static RaycastHit2D[] BoxCastAll(Vector2 origin, Vector2 size, float angle, Vector2 direction, float distance = Mathf.Infinity, int layerMask = DefaultRaycastLayers) => Array.Empty<RaycastHit2D>();

		public static RaycastHit2D CapsuleCast(Vector2 origin, Vector2 size, CapsuleDirection2D direction, float angle, Vector2 castDirection, float distance = Mathf.Infinity, int layerMask = DefaultRaycastLayers) => EmptyHit();
	}
}
