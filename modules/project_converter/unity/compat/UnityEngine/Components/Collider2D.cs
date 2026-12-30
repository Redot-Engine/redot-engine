using System;
using System.Collections.Generic;

namespace UnityEngine
{
	/// <summary>
	/// Base wrapper for 2D physics colliders. The importer approximates Unity
	/// colliders with Godot collision shapes; scripts can inspect and tweak the
	/// common Unity fields through this component.
	/// </summary>
	public class Collider2D : ComponentBase
	{
		public bool isTrigger { get; set; } = false;
		public bool usedByEffector { get; set; } = false;
		public bool usedByComposite { get; set; } = false;
		public Vector2 offset { get; set; } = Vector2.zero;
		public PhysicsMaterial2D? sharedMaterial { get; set; }
		public float density { get; set; } = 1f;
		public Rigidbody2D? attachedRigidbody => gameObject?.GetComponent<Rigidbody2D>();
		public Rigidbody2D? attachedRigidBody => attachedRigidbody;

		public Bounds bounds
		{
			get
			{
				Vector3 pos = transform.position;
				return new Bounds(pos, Vector3.one);
			}
		}

		public Vector2 ClosestPoint(Vector2 position) => new Vector2(transform.position.x, transform.position.y);
		public bool IsTouching(Collider2D collider) => false;
		public bool IsTouchingLayers(int layerMask = -1) => false;
		public bool OverlapPoint(Vector2 point) => false;
		public bool Cast(Vector2 direction, RaycastHit2D[] results, float distance = Mathf.Infinity, bool ignoreSiblingColliders = true) => false;
	}

	public class BoxCollider2D : Collider2D
	{
		public Vector2 size { get; set; } = Vector2.one;
		public float edgeRadius { get; set; } = 0f;
		public bool autoTiling { get; set; } = false;
	}

	public class CircleCollider2D : Collider2D
	{
		public float radius { get; set; } = 0.5f;
	}

	public class CapsuleCollider2D : Collider2D
	{
		public Vector2 size { get; set; } = new Vector2(0.5f, 1f);
		public CapsuleDirection2D direction { get; set; } = CapsuleDirection2D.Vertical;
	}

	public class PolygonCollider2D : Collider2D
	{
		public int pathCount { get; set; } = 1;
		public Vector2[] points { get; set; } = new Vector2[0];
		private readonly List<Vector2[]> _paths = new List<Vector2[]>();

		public Vector2[] GetPath(int index)
		{
			return index >= 0 && index < _paths.Count ? _paths[index] : points;
		}

		public void SetPath(int index, Vector2[] path)
		{
			if (index < 0)
			{
				return;
			}
			while (_paths.Count <= index)
			{
				_paths.Add(new Vector2[0]);
			}
			_paths[index] = path ?? new Vector2[0];
			pathCount = _paths.Count;
		}
	}

	public class EdgeCollider2D : Collider2D
	{
		public Vector2[] points { get; set; } = new Vector2[0];
		public int edgeCount => points != null ? points.Length : 0;
		public float edgeRadius { get; set; } = 0f;

		public void SetPoints(Vector2[] points)
		{
			this.points = points ?? new Vector2[0];
		}
	}

	public class CompositeCollider2D : Collider2D
	{
		public CompositeCollider2D.GeometryType geometryType { get; set; } = CompositeCollider2D.GeometryType.Outlines;
		public CompositeCollider2D.GenerationType generationType { get; set; } = CompositeCollider2D.GenerationType.Synchronous;
		private readonly List<Vector2[]> _paths = new List<Vector2[]>();

		public int pathCount => _paths.Count;

		public int pointCount
		{
			get
			{
				int total = 0;
				foreach (Vector2[] path in _paths)
				{
					total += path?.Length ?? 0;
				}
				return total;
			}
		}

		public int GetPath(int index, Vector2[] points)
		{
			if (index < 0 || index >= _paths.Count || points == null)
			{
				return 0;
			}
			Vector2[] path = _paths[index];
			int count = Math.Min(points.Length, path.Length);
			Array.Copy(path, points, count);
			return path.Length;
		}

		public Vector2[] GetPath(int index)
		{
			return index >= 0 && index < _paths.Count ? _paths[index] : new Vector2[0];
		}

		public void SetPath(int index, Vector2[] points)
		{
			if (index < 0)
			{
				return;
			}
			while (_paths.Count <= index)
			{
				_paths.Add(new Vector2[0]);
			}
			_paths[index] = points ?? new Vector2[0];
		}

		public enum GeometryType
		{
			Outlines = 0,
			Polygons = 1
		}

		public enum GenerationType
		{
			Synchronous = 0,
			Manual = 1
		}

		public void GenerateGeometry() { }
	}
}
