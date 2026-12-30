namespace UnityEngine
{
	public partial class Canvas : ComponentBase
	{
		public RenderMode renderMode { get; set; } = RenderMode.ScreenSpaceOverlay;
		public Camera? worldCamera { get; set; }
		public float planeDistance { get; set; } = 100f;
		public string sortingLayerName { get; set; } = "Default";
		public int sortingLayerID { get; set; } = 0;
		public int sortingOrder { get; set; } = 0;
		public bool overrideSorting { get; set; } = false;
		public bool pixelPerfect { get; set; } = false;
		public float scaleFactor { get; set; } = 1f;
		public float referencePixelsPerUnit { get; set; } = 100f;
		public int targetDisplay { get; set; } = 0;
		public Canvas? rootCanvas => this;
		public bool isRootCanvas => true;
		public Rect pixelRect => new Rect(0f, 0f, 1920f, 1080f);
		public Vector2 renderingDisplaySize => new Vector2(1920f, 1080f);
		public bool overridePixelPerfect { get; set; } = false;
		public float normalizedSortingGridSize { get; set; } = 1f;
		public AdditionalCanvasShaderChannels additionalShaderChannels { get; set; } = AdditionalCanvasShaderChannels.None;

		public static event System.Action? willRenderCanvases;
		public static void ForceUpdateCanvases() { }
		public static void ForceUpdateCanvases(bool dummy) { }
	}

	[System.Flags]
	public enum AdditionalCanvasShaderChannels
	{
		None = 0,
		TexCoord1 = 1,
		TexCoord2 = 2,
		TexCoord3 = 4,
		Normal = 8,
		Tangent = 16
	}

	public partial class CanvasGroup : ComponentBase
	{
		public float alpha { get; set; } = 1f;
		public bool interactable { get; set; } = true;
		public bool blocksRaycasts { get; set; } = true;
		public bool ignoreParentGroups { get; set; } = false;
	}

	public partial class CanvasRenderer : ComponentBase
	{
		public Color color { get; set; } = Color.white;
		public int absoluteDepth { get; set; } = 0;
		public bool cull { get; set; } = false;
		public bool hasMoved => false;
		public int materialCount { get; set; } = 0;
		public void SetAlpha(float alpha) { }
		public float GetAlpha() => 1f;
		public void SetColor(Color color) { }
		public void SetMaterial(Material material, int index) { }
		public void Clear() { }
		public void SetTexture(Texture texture) { }
		public void SetMesh(Mesh mesh) { }
		public void SetVertices(UIVertex[] vertices, int size) { }
		public void SetVertices(UIVertex[] vertices, int start, int size) { }
		public void SetVertices(System.Collections.Generic.List<UIVertex> vertices) { }
		public void SetVertices(System.Collections.Generic.List<UIVertex> vertices, int start, int size) { }
		public void GetVertices(System.Collections.Generic.List<UIVertex> vertices) { }
		public void EnableRectClipping(Rect rect) { }
		public void DisableRectClipping() { }
	}
}
