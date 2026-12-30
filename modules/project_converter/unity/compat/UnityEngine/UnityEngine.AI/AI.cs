using System;
using Godot;

namespace UnityEngine.AI
{
	public enum ObstacleAvoidanceType
	{
		NoObstacleAvoidance = 0,
		LowQualityObstacleAvoidance = 1,
		MedQualityObstacleAvoidance = 2,
		GoodQualityObstacleAvoidance = 3,
		HighQualityObstacleAvoidance = 4
	}

	public enum NavMeshPathStatus
	{
		PathComplete = 0,
		PathPartial = 1,
		PathInvalid = 2
	}

	public enum NavMeshBuildSettings
	{
		None = 0
	}

	public struct NavMeshHit
	{
		public Vector3 position;
		public Vector3 normal;
		public float distance;
		public int mask;
		public bool hit;
	}

	public class NavMeshPath
	{
		public Vector3[] corners = Array.Empty<Vector3>();
		public NavMeshPathStatus status = NavMeshPathStatus.PathInvalid;

		public void ClearCorners()
		{
			corners = Array.Empty<Vector3>();
			status = NavMeshPathStatus.PathInvalid;
		}
	}

	public class NavMeshData : Object
	{
		public Bounds sourceBounds { get; set; }
		public Vector3 position { get; set; }
		public Quaternion rotation { get; set; } = Quaternion.identity;
	}

	public static class NavMesh
	{
		public const int AllAreas = -1;
		public const int WalkableAreaModifier = 0;

		public static bool SamplePosition(Vector3 sourcePosition, out NavMeshHit hit, float maxDistance, int areaMask)
		{
			hit = new NavMeshHit
			{
				position = sourcePosition,
				normal = Vector3.up,
				distance = 0f,
				mask = areaMask,
				hit = true
			};
			return true;
		}

		public static bool CalculatePath(Vector3 sourcePosition, Vector3 targetPosition, int areaMask, NavMeshPath path)
		{
			if (path == null)
			{
				return false;
			}
			path.corners = new[] { sourcePosition, targetPosition };
			path.status = NavMeshPathStatus.PathComplete;
			return true;
		}

		public static bool Raycast(Vector3 sourcePosition, Vector3 targetPosition, out NavMeshHit hit, int areaMask)
		{
			hit = new NavMeshHit
			{
				position = targetPosition,
				normal = Vector3.up,
				distance = Vector3.Distance(sourcePosition, targetPosition),
				mask = areaMask,
				hit = true
			};
			return true;
		}

		public static bool FindClosestEdge(Vector3 sourcePosition, out NavMeshHit hit, int areaMask)
		{
			hit = new NavMeshHit
			{
				position = sourcePosition,
				normal = Vector3.up,
				distance = float.MaxValue,
				mask = areaMask,
				hit = false
			};
			return false;
		}

		public static void AddNavMeshData(NavMeshData data) { }
		public static void AddNavMeshData(NavMeshData data, Vector3 position, Quaternion rotation) { }
		public static void RemoveNavMeshData(NavMeshData data) { }
		public static void RemoveAllNavMeshData() { }
		public static int GetAreaFromName(string areaName) => 0;
		public static float GetAreaCost(int areaIndex) => 1f;
		public static void SetAreaCost(int areaIndex, float cost) { }
	}

	public class NavMeshAgent : ComponentBase
	{
		private bool _onNavMesh = true;
		private Vector3 _destination;
		private bool _hasPath;

		public float speed { get; set; } = 3.5f;
		public float angularSpeed { get; set; } = 120f;
		public float acceleration { get; set; } = 8f;
		public float stoppingDistance { get; set; } = 0f;
		public bool updatePosition { get; set; } = true;
		public bool updateRotation { get; set; } = true;
		public bool updateUpAxis { get; set; } = true;
		public float radius { get; set; } = 0.5f;
		public float height { get; set; } = 2f;
		public float baseOffset { get; set; } = 0f;
		public bool autoTraverseOffMeshLink { get; set; } = true;
		public bool autoBraking { get; set; } = true;
		public bool autoRepath { get; set; } = true;
		public ObstacleAvoidanceType obstacleAvoidanceType { get; set; } = ObstacleAvoidanceType.HighQualityObstacleAvoidance;
		public int avoidancePriority { get; set; } = 50;
		public bool isStopped { get; set; }
		public bool pathPending { get; set; }
		public bool hasPath { get => _hasPath; set => _hasPath = value; }
		public bool isOnNavMesh => enabled && _onNavMesh;
		public Vector3 velocity { get; set; }
		public Vector3 desiredVelocity { get; set; }
		public Vector3 steeringTarget { get; set; }
		public Vector3 destination { get => _destination; set => _destination = value; }
		public Vector3 nextPosition
		{
			get => transform.position;
			set => transform.position = value;
		}
		public Vector3 nextPositionRaw => transform.position;
		public NavMeshPath path { get; } = new NavMeshPath();
		public int areaMask { get; set; } = NavMesh.AllAreas;
		public int agentTypeID { get; set; }
		public float remainingDistance
		{
			get
			{
				if (!_hasPath)
				{
					return 0f;
				}
				return Vector3.Distance(transform.position, _destination);
			}
		}
		public float baseOffsetValue => baseOffset;
		public bool isPathStale => false;

		public void SetDestination(Vector3 target)
		{
			_destination = target;
			_hasPath = true;
			pathPending = false;
			path.corners = new[] { transform.position, target };
			path.status = NavMeshPathStatus.PathComplete;
			steeringTarget = target;
		}

		public bool CalculatePath(Vector3 targetPosition, NavMeshPath path)
		{
			if (path == null)
			{
				return false;
			}
			path.corners = new[] { transform.position, targetPosition };
			path.status = NavMeshPathStatus.PathComplete;
			return true;
		}

		public void ResetPath()
		{
			_hasPath = false;
			pathPending = false;
			velocity = Vector3.zero;
			desiredVelocity = Vector3.zero;
		}

		public void Stop()
		{
			isStopped = true;
			velocity = Vector3.zero;
			desiredVelocity = Vector3.zero;
		}

		public void Resume()
		{
			isStopped = false;
		}

		public bool Warp(Vector3 newPosition)
		{
			transform.position = newPosition;
			_onNavMesh = true;
			return true;
		}

		public void Move(Vector3 offset)
		{
			transform.position += offset;
		}

		public void SetAreaCost(int areaIndex, float areaCost) { }
		public float GetAreaCost(int areaIndex) => 1f;
		public void SetPath(NavMeshPath path) { }
	}
}
