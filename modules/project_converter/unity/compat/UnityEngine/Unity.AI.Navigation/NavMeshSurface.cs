using UnityEngine;
using UnityEngine.AI;

namespace Unity.AI.Navigation
{
	public enum CollectObjects
	{
		All = 0,
		Volume = 1,
		Children = 2,
		MarkedWithModifier = 3
	}

	public enum NavMeshCollectGeometry
	{
		RenderMeshes = 0,
		PhysicsColliders = 1
	}

	/// <summary>
	/// Compatibility surface for Unity's AI Navigation package. Redot projects
	/// use Godot navigation; this wrapper lets scripts request rebuilds without
	/// requiring the Unity navigation bake pipeline.
	/// </summary>
	public partial class NavMeshSurface : MonoBehaviour
	{
		public CollectObjects collectObjects { get; set; } = CollectObjects.All;
		public NavMeshCollectGeometry useGeometry { get; set; } = NavMeshCollectGeometry.RenderMeshes;
		public LayerMask layerMask { get; set; } = ~0;
		public int defaultArea { get; set; }
		public int agentTypeID { get; set; }
		public NavMeshData? navMeshData { get; set; }
		public bool overrideTileSize { get; set; }
		public int tileSize { get; set; } = 256;
		public bool overrideVoxelSize { get; set; }
		public float voxelSize { get; set; } = 0.16666667f;
		public bool buildHeightMesh { get; set; }
		public float minRegionArea { get; set; }
		public bool overrideVoxelSizeValue => overrideVoxelSize;

		public void BuildNavMesh()
		{
			navMeshData ??= new NavMeshData();
		}

		public AsyncOperation BuildNavMeshAsync()
		{
			BuildNavMesh();
			return new AsyncOperation { isDone = true, progress = 1f };
		}

		public AsyncOperation UpdateNavMesh(NavMeshData data)
		{
			navMeshData = data;
			return new AsyncOperation { isDone = true, progress = 1f };
		}

		public void AddData()
		{
			navMeshData ??= new NavMeshData();
		}

		public void RemoveData()
		{
			navMeshData = null;
		}

		public void RemoveAllNavMeshData()
		{
			navMeshData = null;
		}
	}
}
