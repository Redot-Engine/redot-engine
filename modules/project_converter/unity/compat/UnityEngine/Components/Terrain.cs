using System;
using System.Collections.Generic;

namespace UnityEngine
{
	public class TerrainLayer : Object
	{
		public Texture2D? diffuseTexture { get; set; }
		public Texture2D? normalMapTexture { get; set; }
		public Texture2D? maskMap { get; set; }
		public Vector2 tileSize { get; set; } = new Vector2(10f, 10f);
		public Vector2 tileOffset { get; set; }
		public Color diffuseRemapMin { get; set; } = Color.white;
		public Color diffuseRemapMax { get; set; } = Color.white;
		public Color specularRemapMin { get; set; } = Color.white;
		public Color specularRemapMax { get; set; } = Color.white;
		public float smoothness { get; set; } = 0.5f;
		public float metallic { get; set; }
		public float normalScale { get; set; } = 1f;
	}

	public struct TreePrototype
	{
		public GameObject? prefab { get; set; }
		public float bendFactor { get; set; }
		public float navMeshLod { get; set; }
		public int prototypeIndex { get; set; }
	}

	public struct TreeInstance
	{
		public Vector3 position { get; set; }
		public float widthScale { get; set; }
		public float heightScale { get; set; }
		public Color color { get; set; }
		public Color lightmapColor { get; set; }
		public float rotation { get; set; }
		public int prototypeIndex { get; set; }
	}

	public class DetailPrototype
	{
		public GameObject? prototype { get; set; }
		public Texture2D? prototypeTexture { get; set; }
		public float minWidth { get; set; } = 1f;
		public float maxWidth { get; set; } = 2f;
		public float minHeight { get; set; } = 1f;
		public float maxHeight { get; set; } = 2f;
		public float noiseSpread { get; set; } = 0.1f;
		public Color healthyColor { get; set; } = Color.white;
		public Color dryColor { get; set; } = Color.white;
		public int renderMode { get; set; }
		public bool usePrototypeMesh { get; set; }
	}

	public class TerrainData : Object
	{
		private Vector3 _size = new Vector3(1000f, 600f, 1000f);
		private int _heightmapResolution = 513;
		private int _alphamapResolution = 512;
		private float[,]? _heights;
		private float[,,]? _alphamaps;
		private TerrainLayer[] _terrainLayers = Array.Empty<TerrainLayer>();
		private TreePrototype[] _treePrototypes = Array.Empty<TreePrototype>();
		private TreeInstance[] _treeInstances = Array.Empty<TreeInstance>();
		private DetailPrototype[] _detailPrototypes = Array.Empty<DetailPrototype>();

		public Vector3 size
		{
			get => _size;
			set => _size = value;
		}

		public int heightmapResolution
		{
			get => _heightmapResolution;
			set
			{
				_heightmapResolution = Mathf.Max(2, value);
				_heights = null;
			}
		}

		public int heightmapWidth => _heightmapResolution;
		public int heightmapHeight => _heightmapResolution;

		public int alphamapWidth => _alphamapResolution;
		public int alphamapHeight => _alphamapResolution;
		public int alphamapLayers => Mathf.Max(1, _terrainLayers.Length);

		public TerrainLayer[] terrainLayers
		{
			get => _terrainLayers;
			set => _terrainLayers = value ?? Array.Empty<TerrainLayer>();
		}

		public TreePrototype[] treePrototypes
		{
			get => _treePrototypes;
			set => _treePrototypes = value ?? Array.Empty<TreePrototype>();
		}

		public TreeInstance[] treeInstances
		{
			get => _treeInstances;
			set => _treeInstances = value ?? Array.Empty<TreeInstance>();
		}

		public DetailPrototype[] detailPrototypes
		{
			get => _detailPrototypes;
			set => _detailPrototypes = value ?? Array.Empty<DetailPrototype>();
		}

		public int treeInstanceCount => _treeInstances.Length;
		public int detailWidth => _alphamapResolution;
		public int detailHeight => _alphamapResolution;

		private float[,] EnsureHeights()
		{
			if (_heights == null || _heights.GetLength(0) != _heightmapResolution || _heights.GetLength(1) != _heightmapResolution)
			{
				_heights = new float[_heightmapResolution, _heightmapResolution];
			}
			return _heights;
		}

		private float[,,] EnsureAlphamaps()
		{
			int layers = Mathf.Max(1, _terrainLayers.Length);
			if (_alphamaps == null || _alphamaps.GetLength(0) != _alphamapResolution || _alphamaps.GetLength(1) != _alphamapResolution || _alphamaps.GetLength(2) != layers)
			{
				_alphamaps = new float[_alphamapResolution, _alphamapResolution, layers];
				for (int y = 0; y < _alphamapResolution; y++)
				{
					for (int x = 0; x < _alphamapResolution; x++)
					{
						_alphamaps[y, x, 0] = 1f;
					}
				}
			}
			return _alphamaps;
		}

		public float GetHeight(int x, int y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp(x, 0, _heightmapResolution - 1);
			y = Mathf.Clamp(y, 0, _heightmapResolution - 1);
			return heights[y, x] * _size.y;
		}

		public float GetInterpolatedHeight(float x, float y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp01(x) * (_heightmapResolution - 1);
			y = Mathf.Clamp01(y) * (_heightmapResolution - 1);
			int x0 = Mathf.FloorToInt(x);
			int y0 = Mathf.FloorToInt(y);
			int x1 = Mathf.Min(x0 + 1, _heightmapResolution - 1);
			int y1 = Mathf.Min(y0 + 1, _heightmapResolution - 1);
			float tx = x - x0;
			float ty = y - y0;
			float h00 = heights[y0, x0];
			float h10 = heights[y0, x1];
			float h01 = heights[y1, x0];
			float h11 = heights[y1, x1];
			float h0 = h00 + (h10 - h00) * tx;
			float h1 = h01 + (h11 - h01) * tx;
			return (h0 + (h1 - h0) * ty) * _size.y;
		}

		public Vector3 GetInterpolatedNormal(float x, float y)
		{
			float[,] heights = EnsureHeights();
			x = Mathf.Clamp01(x);
			y = Mathf.Clamp01(y);
			int ix = Mathf.Clamp(Mathf.RoundToInt(x * (_heightmapResolution - 1)), 1, _heightmapResolution - 2);
			int iy = Mathf.Clamp(Mathf.RoundToInt(y * (_heightmapResolution - 1)), 1, _heightmapResolution - 2);
			float stepX = _size.x / Mathf.Max(1, _heightmapResolution - 1);
			float stepZ = _size.z / Mathf.Max(1, _heightmapResolution - 1);
			float dx = (heights[iy, ix + 1] - heights[iy, ix - 1]) * _size.y / (2f * stepX);
			float dz = (heights[iy + 1, ix] - heights[iy - 1, ix]) * _size.y / (2f * stepZ);
			return new Vector3(-dx, 1f, -dz).normalized;
		}

		public float[,] GetHeights(int xBase, int yBase, int width, int height)
		{
			float[,] source = EnsureHeights();
			float[,] result = new float[height, width];
			for (int y = 0; y < height; y++)
			{
				for (int x = 0; x < width; x++)
				{
					int sx = Mathf.Clamp(xBase + x, 0, _heightmapResolution - 1);
					int sy = Mathf.Clamp(yBase + y, 0, _heightmapResolution - 1);
					result[y, x] = source[sy, sx];
				}
			}
			return result;
		}

		public void SetHeights(int xBase, int yBase, float[,] heights)
		{
			if (heights == null)
			{
				return;
			}
			float[,] destination = EnsureHeights();
			int height = heights.GetLength(0);
			int width = heights.GetLength(1);
			for (int y = 0; y < height; y++)
			{
				for (int x = 0; x < width; x++)
				{
					int dx = xBase + x;
					int dy = yBase + y;
					if (dx >= 0 && dx < _heightmapResolution && dy >= 0 && dy < _heightmapResolution)
					{
						destination[dy, dx] = Mathf.Clamp01(heights[y, x]);
					}
				}
			}
		}

		public float[,,] GetAlphamaps(int x, int y, int width, int height)
		{
			float[,,] source = EnsureAlphamaps();
			int layers = source.GetLength(2);
			float[,,] result = new float[height, width, layers];
			for (int ly = 0; ly < height; ly++)
			{
				for (int lx = 0; lx < width; lx++)
				{
					for (int l = 0; l < layers; l++)
					{
						int sx = Mathf.Clamp(x + lx, 0, _alphamapResolution - 1);
						int sy = Mathf.Clamp(y + ly, 0, _alphamapResolution - 1);
						result[ly, lx, l] = source[sy, sx, l];
					}
				}
			}
			return result;
		}

		public void SetAlphamaps(int x, int y, float[,,] maps)
		{
			if (maps == null)
			{
				return;
			}
			float[,,] destination = EnsureAlphamaps();
			int height = maps.GetLength(0);
			int width = maps.GetLength(1);
			int layers = Mathf.Min(maps.GetLength(2), destination.GetLength(2));
			for (int ly = 0; ly < height; ly++)
			{
				for (int lx = 0; lx < width; lx++)
				{
					for (int l = 0; l < layers; l++)
					{
						int dx = x + lx;
						int dy = y + ly;
						if (dx >= 0 && dx < _alphamapResolution && dy >= 0 && dy < _alphamapResolution)
						{
							destination[dy, dx, l] = maps[ly, lx, l];
						}
					}
				}
			}
		}

		public int[,] GetDetailLayer(int xBase, int yBase, int width, int height, int layer)
		{
			return new int[height, width];
		}

		public void SetDetailLayer(int xBase, int yBase, int layer, int[,] details) { }
		public float GetSteepness(float x, float y) => 0f;
		public Vector3 GetInterpolatedNormal(float x, float y, bool unused) => GetInterpolatedNormal(x, y);
	}

	public class TerrainCollider : Collider
	{
		public TerrainData? terrainData { get; set; }
	}

	public class Terrain : ComponentBase
	{
		private static readonly List<Terrain> _allTerrains = new List<Terrain>();

		private TerrainData _terrainData = new TerrainData();

		public TerrainData terrainData
		{
			get => _terrainData;
			set => _terrainData = value ?? new TerrainData();
		}

		public static Terrain? activeTerrain => _allTerrains.Count > 0 ? _allTerrains[0] : null;
		public static Terrain[] activeTerrains => _allTerrains.ToArray();

		public float basemapDistance { get; set; } = 1000f;
		public float heightmapPixelError { get; set; } = 5f;
		public int heightmapMaximumLOD { get; set; }
		public bool drawInstanced { get; set; }
		public bool drawHeightmap { get; set; } = true;
		public bool allowAutoConnect { get; set; } = true;
		public float treeDistance { get; set; } = 5000f;
		public float treeBillboardDistance { get; set; } = 250f;
		public float treeCrossFadeLength { get; set; } = 50f;
		public int treeMaximumFullLODCount { get; set; } = 50;
		public float detailObjectDistance { get; set; } = 80f;
		public float detailObjectDensity { get; set; } = 1f;
		public float collectDetailPatches { get; set; }
		public int preserveTreePrototypeLayers { get; set; }
		public Terrain? leftNeighbor { get; set; }
		public Terrain? rightNeighbor { get; set; }
		public Terrain? topNeighbor { get; set; }
		public Terrain? bottomNeighbor { get; set; }

		public override void Init()
		{
			if (!_allTerrains.Contains(this))
			{
				_allTerrains.Add(this);
			}
		}

		public void OnDestroy()
		{
			_allTerrains.Remove(this);
		}

		public float SampleHeight(Vector3 worldPosition)
		{
			Vector3 position = transform.position;
			Vector3 size = terrainData.size;
			float u = size.x > 0f ? (worldPosition.x - position.x) / size.x : 0f;
			float v = size.z > 0f ? (worldPosition.z - position.z) / size.z : 0f;
			return terrainData.GetInterpolatedHeight(u, v) + position.y;
		}

		public void SampleHeight(Vector3 worldPosition, out float height, out Vector3 normal)
		{
			height = SampleHeight(worldPosition);
			Vector3 position = transform.position;
			Vector3 size = terrainData.size;
			float u = size.x > 0f ? (worldPosition.x - position.x) / size.x : 0f;
			float v = size.z > 0f ? (worldPosition.z - position.z) / size.z : 0f;
			normal = terrainData.GetInterpolatedNormal(u, v);
		}

		public Vector3 GetPosition()
		{
			return transform.position;
		}

		public static GameObject CreateTerrainGameObject(TerrainData assignTerrain)
		{
			GameObject gameObject = new GameObject("Terrain");
			Terrain terrain = gameObject.AddComponent<Terrain>();
			terrain.terrainData = assignTerrain ?? new TerrainData();
			TerrainCollider collider = gameObject.AddComponent<TerrainCollider>();
			collider.terrainData = terrain.terrainData;
			return gameObject;
		}

		public void Flush() { }
	}
}
