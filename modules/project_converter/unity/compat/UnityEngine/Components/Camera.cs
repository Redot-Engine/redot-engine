using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Camera component wrapper. The Unity importer adds a Godot Camera3D child
	/// to the GameObject node, so the wrapper forwards to that camera.
	/// </summary>
	public class Camera : ComponentBase
	{
		private Camera3D? _camera;

		private Camera3D? ResolveCamera()
		{
			if (_camera != null)
			{
				return _camera;
			}
			Node? node = gameObject?.godot;
			if (node is Camera3D self)
			{
				_camera = self;
				return _camera;
			}
			if (node != null)
			{
				foreach (Node child in node.GetChildren())
				{
					if (child is Camera3D camera)
					{
						_camera = camera;
						return _camera;
					}
				}
			}
			return null;
		}

		public static Camera? main
		{
			get
			{
				Node? root = UnityEngineAutoLoad.Instance?.GetTree()?.Root;
				if (root == null)
				{
					return null;
				}
				Camera3D? camera = FindCamera(root);
				if (camera == null)
				{
					return null;
				}
				Node parent = camera.GetParent() ?? camera;
				return GameObject.ForNode(parent)?.GetComponent<Camera>();
			}
		}

		public static Camera? current
		{
			get => main;
			set
			{
				if (value?.ResolveCamera() != null)
				{
					value.ResolveCamera()!.Current = true;
				}
			}
		}

		private static Camera3D? FindCamera(Node node)
		{
			if (node is Camera3D camera)
			{
				if (camera.Current)
				{
					return camera;
				}
			}
			foreach (Node child in node.GetChildren())
			{
				Camera3D? found = FindCamera(child);
				if (found != null)
				{
					return found;
				}
			}
			return null;
		}

		public delegate void CameraCallback(Camera cam);
		public static event CameraCallback? onPreRender;
		public static event CameraCallback? onPostRender;

		internal static void NotifyPreRender(Camera camera) => onPreRender?.Invoke(camera);
		internal static void NotifyPostRender(Camera camera) => onPostRender?.Invoke(camera);

		public static int allCamerasCount => 0;
		public static Camera[] allCameras => System.Array.Empty<Camera>();

		public float fieldOfView
		{
			get => ResolveCamera()?.Fov ?? 60f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Fov = value; }
		}

		public float nearClipPlane
		{
			get => ResolveCamera()?.Near ?? 0.3f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Near = value; }
		}

		public float farClipPlane
		{
			get => ResolveCamera()?.Far ?? 1000f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Far = value; }
		}

		public bool orthographic
		{
			get => ResolveCamera()?.Projection == Camera3D.ProjectionType.Orthogonal;
			set
			{
				if (ResolveCamera() != null)
				{
					ResolveCamera()!.Projection = value ? Camera3D.ProjectionType.Orthogonal : Camera3D.ProjectionType.Perspective;
				}
			}
		}

		public float orthographicSize
		{
			get => (ResolveCamera()?.Size ?? 10f) * 0.5f;
			set { if (ResolveCamera() != null) ResolveCamera()!.Size = value * 2f; }
		}

		private float _depth = 0f;

		public float depth
		{
			get => _depth;
			set => _depth = value;
		}

		public new bool enabled
		{
			get => ResolveCamera()?.Current ?? false;
			set { if (ResolveCamera() != null) ResolveCamera()!.Current = value; }
		}

		public Color backgroundColor
		{
			get => Color.black;
			set { }
		}

		public CameraClearFlags clearFlags { get; set; } = CameraClearFlags.Skybox;
		public int cullingMask { get; set; } = -1;
		public float aspect { get; set; } = 1f;
		public Rect rect { get; set; } = new Rect(0, 0, 1, 1);
		public float[] layerCullDistances { get; set; } = new float[32];

		public int pixelWidth => (int)(GetViewport()?.GetVisibleRect().Size.X ?? 0);
		public int pixelHeight => (int)(GetViewport()?.GetVisibleRect().Size.Y ?? 0);
		public float aspectRatio => pixelHeight > 0 ? (float)pixelWidth / pixelHeight : 1f;
		public int targetDisplay { get; set; } = 0;
		public RenderTexture? targetTexture { get; set; }

		private Viewport? GetViewport()
		{
			return ResolveCamera()?.GetViewport() ?? UnityEngineAutoLoad.Instance?.GetViewport();
		}

		public Vector3 ViewportToWorldPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return position;
			}
			Godot.Vector3 godot = Transform.ToGodotPosition(position);
			return Transform.FromGodotPosition(camera.ProjectPosition(new Godot.Vector2(godot.X, godot.Y), godot.Z));
		}

		public Vector3 WorldToViewportPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return position;
			}
			Godot.Vector3 godot = Transform.ToGodotPosition(position);
			Godot.Vector2 screen = camera.UnprojectPosition(godot);
			return new Vector3(screen.X / Mathf.Max(pixelWidth, 1), screen.Y / Mathf.Max(pixelHeight, 1), camera.IsPositionBehind(godot) ? -1f : 1f);
		}

		public Vector3 ViewportToScreenPoint(Vector3 position)
		{
			return new Vector3(position.x * pixelWidth, position.y * pixelHeight, position.z);
		}

		public Vector3 ScreenToViewportPoint(Vector3 position)
		{
			return new Vector3(position.x / Mathf.Max(pixelWidth, 1), position.y / Mathf.Max(pixelHeight, 1), position.z);
		}

		public Vector3 ScreenToWorldPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return position;
			}
			Godot.Vector3 nearPoint = camera.ProjectPosition(new Godot.Vector2(position.x, position.y), camera.Near);
			Godot.Vector3 farPoint = camera.ProjectPosition(new Godot.Vector2(position.x, position.y), camera.Far);
			Godot.Vector3 point = nearPoint.MoveToward(farPoint, position.z);
			return Transform.FromGodotPosition(point);
		}

		public Vector4 WorldToScreenPoint(Vector3 position)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return new Vector4(position.x, position.y, position.z, 0);
			}
			Godot.Vector3 godot = Transform.ToGodotPosition(position);
			Godot.Vector2 screen = camera.UnprojectPosition(godot);
			return new Vector4(screen.X, screen.Y, 0f, camera.IsPositionBehind(godot) ? 1 : 0);
		}

		public Ray ScreenPointToRay(Vector3 pos)
		{
			Camera3D? camera = ResolveCamera();
			if (camera == null)
			{
				return new Ray(transform.position, transform.forward);
			}
			Godot.Vector3 origin = camera.ProjectRayOrigin(new Godot.Vector2(pos.x, pos.y));
			Godot.Vector3 direction = camera.ProjectRayNormal(new Godot.Vector2(pos.x, pos.y));
			return new Ray(Transform.FromGodotPosition(origin), Transform.FromGodotDirection(direction));
		}

		public Ray ViewportPointToRay(Vector3 pos)
		{
			return ScreenPointToRay(new Vector3(pos.x * pixelWidth, pos.y * pixelHeight, pos.z));
		}

		public void Render()
		{
			try
			{
				RenderingServer.ForceDraw();
			}
			catch
			{
				// Headless or no active renderer.
			}
		}

		public void RenderWithShader(Shader? shader, string replacementTag) => Render();
		public void ResetAspect() { }
		public void ResetProjectionMatrix() { }
		public void ResetWorldToCameraMatrix() { }
	}
}
