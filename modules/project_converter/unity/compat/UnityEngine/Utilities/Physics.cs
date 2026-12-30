using System;
using System.Collections.Generic;
using Godot;

namespace UnityEngine
{
	public enum QueryTriggerInteraction
	{
		UseGlobal = 0,
		Ignore = 1,
		Collide = 2
	}

	public static class Physics
	{
		public const int DefaultRaycastLayers = ~(1 << 5);
		public const int AllLayers = ~0;
		public static Vector3 gravity { get; set; } = new Vector3(0f, -9.81f, 0f);
		public static bool queriesHitTriggers { get; set; } = true;
		public static bool queriesHitBackfaces { get; set; } = false;

		private static Godot.World3D? GetWorld3D()
		{
			SceneTree? tree = Engine.GetMainLoop() as SceneTree;
			Window? root = tree?.Root;
			return root?.FindWorld3D();
		}

		internal static bool ShouldCollideTriggers(QueryTriggerInteraction queryTriggerInteraction)
		{
			if (queryTriggerInteraction == QueryTriggerInteraction.Ignore)
			{
				return false;
			}
			if (queryTriggerInteraction == QueryTriggerInteraction.Collide)
			{
				return true;
			}
			return queriesHitTriggers;
		}

		private static bool MatchesLayerMask(Node node, int layerMask)
		{
			if (layerMask == ~0 || layerMask == AllLayers)
			{
				return true;
			}
			if (node is CollisionObject3D collisionObject)
			{
				ulong layers = collisionObject.CollisionLayer;
				if (layers == 0)
				{
					return true;
				}
				for (int i = 0; i < 32; i++)
				{
					if ((layerMask & (1 << i)) != 0 && (layers & (1UL << i)) != 0)
					{
						return true;
					}
				}
				return false;
			}
			return true;
		}

		private static bool TryRaycastInternal(Ray ray, out RaycastHit hitInfo, float maxDistance, bool collideTriggers, int layerMask, HashSet<Godot.Rid>? exclude)
		{
			hitInfo = default;
			Godot.World3D? world = GetWorld3D();
			if (world == null)
			{
				return false;
			}
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			float distance = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			Godot.Vector3 from = Transform.ToGodotPosition(ray.origin);
			Godot.Vector3 to = Transform.ToGodotPosition(ray.origin + direction * distance);
			Godot.PhysicsRayQueryParameters3D query = Godot.PhysicsRayQueryParameters3D.Create(from, to);
			query.CollideWithAreas = collideTriggers;
			query.CollideWithBodies = true;
			query.CollisionMask = (uint)layerMask;
			if (exclude != null && exclude.Count > 0)
			{
				query.Exclude = new Godot.Collections.Array<Godot.Rid>(exclude);
			}
			Godot.Collections.Dictionary result = world.DirectSpaceState.IntersectRay(query);
			if (result.Count == 0)
			{
				return false;
			}
			Godot.Vector3 hitPosition = result["position"].AsVector3();
			Godot.Vector3 hitNormal = result.Count > 0 && result.ContainsKey("normal") ? result["normal"].AsVector3() : Godot.Vector3.Up;
			GodotObject? colliderObject = result.ContainsKey("collider") ? result["collider"].AsGodotObject() : null;
			Vector3 unityPoint = Transform.FromGodotPosition(hitPosition);
			hitInfo = new RaycastHit
			{
				point = unityPoint,
				normal = Transform.FromGodotDirection(hitNormal),
				distance = (unityPoint - ray.origin).magnitude,
				collider = colliderObject is Node colliderNode ? GameObject.ForNode(colliderNode)?.GetComponent<Collider>() : null
			};
			return true;
		}

		private static bool TryRaycast(Ray ray, out RaycastHit hitInfo, float maxDistance, bool ignoreTriggers)
		{
			return TryRaycastInternal(ray, out hitInfo, maxDistance, !ignoreTriggers, DefaultRaycastLayers, null);
		}

		public static bool Raycast(Ray ray, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return TryRaycastInternal(ray, out hitInfo, maxDistance, ShouldCollideTriggers(queryTriggerInteraction), layerMask, null);
		}

		public static bool Raycast(Vector3 origin, Vector3 direction, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Raycast(new Ray(origin, direction), out hitInfo, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool Raycast(Ray ray, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Raycast(ray, out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool Raycast(Vector3 origin, Vector3 direction, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Raycast(new Ray(origin, direction), out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static RaycastHit[] RaycastAll(Ray ray)
		{
			return RaycastAll(ray, float.PositiveInfinity, DefaultRaycastLayers, QueryTriggerInteraction.UseGlobal);
		}

		public static RaycastHit[] RaycastAll(Ray ray, float distance)
		{
			return RaycastAll(ray, distance, DefaultRaycastLayers, QueryTriggerInteraction.UseGlobal);
		}

		public static RaycastHit[] RaycastAll(Ray ray, float distance, int layerMask)
		{
			return RaycastAll(ray, distance, layerMask, QueryTriggerInteraction.UseGlobal);
		}

		public static RaycastHit[] RaycastAll(Ray ray, float distance, int layerMask, QueryTriggerInteraction queryTriggerInteraction)
		{
			List<RaycastHit> hits = new List<RaycastHit>();
			HashSet<Godot.Rid> exclude = new HashSet<Godot.Rid>();
			Godot.World3D? world = GetWorld3D();
			if (world == null)
			{
				return Array.Empty<RaycastHit>();
			}
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			float remaining = float.IsInfinity(distance) || distance <= 0f ? 10000f : distance;
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			for (int guard = 0; guard < 256; guard++)
			{
				if (!TryRaycastInternal(ray, out RaycastHit hit, remaining, collideTriggers, layerMask, exclude))
				{
					break;
				}
				hits.Add(hit);
				GodotObject? colliderObject = hit.collider?.gameObject?.godot;
				if (colliderObject is CollisionObject3D collisionObject)
				{
					exclude.Add(collisionObject.GetRid());
				}
				else
				{
					break;
				}
				float advance = hit.distance + 0.001f;
				if (advance > remaining)
				{
					break;
				}
				ray = new Ray(ray.origin + direction * advance, direction);
				remaining -= advance;
			}
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			return hits.ToArray();
		}

		public static RaycastHit[] RaycastAll(Vector3 origin, Vector3 direction, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return RaycastAll(new Ray(origin, direction), maxDistance, layerMask, queryTriggerInteraction);
		}

		private static bool CheckColliderOverlap(Vector3 center, Vector3 halfExtents, int layerMask, QueryTriggerInteraction queryTriggerInteraction)
		{
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			foreach (Collider collider in CollectColliders())
			{
				if (collider == null)
				{
					continue;
				}
				if (!collideTriggers && collider.isTrigger)
				{
					continue;
				}
				if (collider.gameObject?.godot is Node node && !MatchesLayerMask(node, layerMask))
				{
					continue;
				}
				Vector3 delta = collider.transform.position - center;
				float radius = EstimateColliderRadius(collider);
				Vector3 extents = halfExtents + new Vector3(radius, radius, radius);
				if (Mathf.Abs(delta.x) <= extents.x && Mathf.Abs(delta.y) <= extents.y && Mathf.Abs(delta.z) <= extents.z)
				{
					return true;
				}
			}
			return false;
		}

		public static bool CheckBox(Vector3 center, Vector3 halfExtents, Quaternion orientation, int layerMask = AllLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return CheckColliderOverlap(center, halfExtents, layerMask, queryTriggerInteraction);
		}

		public static bool CheckBox(Vector3 center, Vector3 halfExtents, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return CheckColliderOverlap(center, halfExtents, layerMask, queryTriggerInteraction);
		}

		public static bool CheckSphere(Vector3 position, float radius, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return CheckColliderOverlap(position, new Vector3(radius, radius, radius), layerMask, queryTriggerInteraction);
		}

		public static bool SphereCast(Ray ray, float radius, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			hitInfo = default;
			float remaining = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			List<RaycastHit> hits = new List<RaycastHit>(RaycastAll(new Ray(ray.origin - direction * radius, direction), remaining, layerMask, queryTriggerInteraction));
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			if (hits.Count > 0)
			{
				hitInfo = hits[0];
				hitInfo.distance = Mathf.Max(0f, hitInfo.distance - radius);
				hitInfo.point = ray.origin + direction * hitInfo.distance;
				return true;
			}
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			foreach (Collider collider in CollectColliders())
			{
				if (collider == null || (!collideTriggers && collider.isTrigger))
				{
					continue;
				}
				if (collider.gameObject?.godot is Node node && !MatchesLayerMask(node, layerMask))
				{
					continue;
				}
				Vector3 center = collider.transform.position;
				Vector3 relative = center - ray.origin;
				float projected = Vector3.Dot(relative, direction);
				if (projected < 0f || projected > remaining)
				{
					continue;
				}
				float combined = radius + EstimateColliderRadius(collider);
				Vector3 closest = ray.origin + direction * projected;
				if ((center - closest).sqrMagnitude > combined * combined)
				{
					continue;
				}
				hitInfo = new RaycastHit
				{
					collider = collider,
					point = closest,
					normal = (closest - center).sqrMagnitude > 0.000001f ? (closest - center).normalized : -direction,
					distance = projected
				};
				return true;
			}
			return false;
		}

		public static bool SphereCast(Ray ray, float radius, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return SphereCast(ray, radius, out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool SphereCast(Vector3 origin, float radius, Vector3 direction, out RaycastHit hitInfo, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return SphereCast(new Ray(origin, direction), radius, out hitInfo, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static bool SphereCast(Vector3 origin, float radius, Vector3 direction, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return SphereCast(new Ray(origin, direction), radius, out _, maxDistance, layerMask, queryTriggerInteraction);
		}

		public static int SphereCastNonAlloc(Ray ray, float radius, RaycastHit[] results, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			if (results == null)
			{
				return 0;
			}
			List<RaycastHit> hits = new List<RaycastHit>();
			Vector3 direction = ray.direction.sqrMagnitude > 0.000001f ? ray.direction.normalized : Vector3.forward;
			float remaining = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			bool collideTriggers = ShouldCollideTriggers(queryTriggerInteraction);
			foreach (Collider collider in CollectColliders())
			{
				if (collider == null || (!collideTriggers && collider.isTrigger))
				{
					continue;
				}
				if (collider.gameObject?.godot is Node node && !MatchesLayerMask(node, layerMask))
				{
					continue;
				}
				Vector3 center = collider.transform.position;
				Vector3 relative = center - ray.origin;
				float projected = Vector3.Dot(relative, direction);
				if (projected < 0f || projected > remaining)
				{
					continue;
				}
				float combined = radius + EstimateColliderRadius(collider);
				Vector3 closest = ray.origin + direction * projected;
				if ((center - closest).sqrMagnitude > combined * combined)
				{
					continue;
				}
				hits.Add(new RaycastHit
				{
					collider = collider,
					point = closest,
					normal = (closest - center).sqrMagnitude > 0.000001f ? (closest - center).normalized : -direction,
					distance = projected
				});
			}
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			int count = Math.Min(hits.Count, results.Length);
			for (int i = 0; i < count; i++)
			{
				results[i] = hits[i];
			}
			return count;
		}

		public static bool ComputePenetration(Collider colliderA, Vector3 positionA, Quaternion rotationA, Collider colliderB, Vector3 positionB, Quaternion rotationB, out Vector3 direction, out float distance)
		{
			direction = Vector3.zero;
			distance = 0f;
			if (colliderA == null || colliderB == null)
			{
				return false;
			}
			Vector3 delta = positionB - positionA;
			float threshold = EstimateColliderRadius(colliderA) + EstimateColliderRadius(colliderB);
			float separation = delta.magnitude;
			if (separation >= threshold || separation <= 0.000001f)
			{
				return false;
			}
			direction = -delta / separation;
			distance = threshold - separation;
			return true;
		}

		public static bool Linecast(Vector3 start, Vector3 end, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			return Linecast(start, end, out _, layerMask, queryTriggerInteraction);
		}

		public static bool Linecast(Vector3 start, Vector3 end, out RaycastHit hitInfo, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			Vector3 delta = end - start;
			float distance = delta.magnitude;
			if (distance <= 0.000001f)
			{
				hitInfo = default;
				return false;
			}
			return Raycast(start, delta / distance, out hitInfo, distance, layerMask, queryTriggerInteraction);
		}

		private static float EstimateColliderRadius(Collider collider)
		{
			switch (collider)
			{
				case SphereCollider sphere:
					return Mathf.Max(0.01f, sphere.radius);
				case CapsuleCollider capsule:
					return Mathf.Max(0.01f, capsule.radius);
				case BoxCollider box:
					Vector3 size = box.size;
					return Mathf.Max(0.01f, Mathf.Max(size.x, Mathf.Max(size.y, size.z)) * 0.5f);
				default:
					return 0.5f;
			}
		}

		private static void CollectCollidersRecursive(Node node, List<Collider> results, HashSet<Collider> seen)
		{
			bool hasShape = false;
			foreach (Node child in node.GetChildren())
			{
				if (child is CollisionShape3D || child is CollisionPolygon3D)
				{
					hasShape = true;
					break;
				}
			}
			if (hasShape || node is CollisionObject3D)
			{
				Collider? collider = GameObject.ForNode(node)?.GetComponent<Collider>();
				if (collider != null && seen.Add(collider))
				{
					results.Add(collider);
				}
			}
			foreach (Node child in node.GetChildren())
			{
				CollectCollidersRecursive(child, results, seen);
			}
		}

		private static List<Collider> CollectColliders()
		{
			List<Collider> results = new List<Collider>();
			SceneTree? tree = Engine.GetMainLoop() as SceneTree;
			Node? root = tree?.Root;
			if (root != null)
			{
				CollectCollidersRecursive(root, results, new HashSet<Collider>());
			}
			return results;
		}

		public static Collider[] OverlapSphere(Vector3 position, float radius, int layerMask = AllLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			List<Collider> hits = new List<Collider>();
			if (radius <= 0f)
			{
				return hits.ToArray();
			}
			foreach (Collider collider in CollectCollidersInternal())
			{
				Vector3 delta = collider.transform.position - position;
				float effectiveRadius = radius + EstimateColliderRadius(collider);
				if (delta.sqrMagnitude <= effectiveRadius * effectiveRadius)
				{
					hits.Add(collider);
				}
			}
			return hits.ToArray();
		}

		private static List<Collider> CollectCollidersInternal() => CollectColliders();

		public static int OverlapSphereNonAlloc(Vector3 position, float radius, Collider[] results, int layerMask = AllLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			if (results == null)
			{
				return 0;
			}
			Collider[] hits = OverlapSphere(position, radius, layerMask, queryTriggerInteraction);
			int count = Math.Min(hits.Length, results.Length);
			for (int i = 0; i < count; i++)
			{
				results[i] = hits[i];
			}
			return count;
		}

		public static int SphereCastNonAlloc(Vector3 origin, float radius, Vector3 direction, RaycastHit[] results, float maxDistance = float.PositiveInfinity, int layerMask = DefaultRaycastLayers, QueryTriggerInteraction queryTriggerInteraction = QueryTriggerInteraction.UseGlobal)
		{
			if (results == null || direction.sqrMagnitude <= 0.000001f)
			{
				return 0;
			}
			Vector3 dir = direction.normalized;
			float maxDist = float.IsInfinity(maxDistance) || maxDistance <= 0f ? 10000f : maxDistance;
			List<RaycastHit> hits = new List<RaycastHit>();
			foreach (Collider collider in CollectColliders())
			{
				Vector3 center = collider.transform.position;
				Vector3 relative = center - origin;
				float projected = Vector3.Dot(relative, dir);
				if (projected < 0f || projected > maxDist)
				{
					continue;
				}
				float combined = radius + EstimateColliderRadius(collider);
				Vector3 closest = origin + dir * projected;
				if ((center - closest).sqrMagnitude > combined * combined)
				{
					continue;
				}
				hits.Add(new RaycastHit
				{
					collider = collider,
					point = closest,
					normal = (origin - closest).sqrMagnitude > 0.000001f ? (closest - origin).normalized : -dir,
					distance = projected
				});
			}
			hits.Sort((a, b) => a.distance.CompareTo(b.distance));
			int count = Math.Min(hits.Count, results.Length);
			for (int i = 0; i < count; i++)
			{
				results[i] = hits[i];
			}
			return count;
		}

		public static int OverlapSphereNonAlloc(Vector3 position, float radius, Collider[] results, int layerMask, QueryTriggerInteraction queryTriggerInteraction, bool unused)
		{
			return OverlapSphereNonAlloc(position, radius, results, layerMask, queryTriggerInteraction);
		}
	}
}
