using System;
using System.Collections.Generic;

namespace UnityEngine.UI
{
	public interface ILayoutElement
	{
		float minWidth { get; }
		float preferredWidth { get; }
		float flexibleWidth { get; }
		float minHeight { get; }
		float preferredHeight { get; }
		float flexibleHeight { get; }
		int layoutPriority { get; }
		void CalculateLayoutInputHorizontal();
		void CalculateLayoutInputVertical();
	}

	public interface ILayoutController
	{
		void SetLayoutHorizontal();
		void SetLayoutVertical();
	}

	public interface ILayoutGroup : ILayoutController { }
	public interface ILayoutSelfController : ILayoutController { }
	public interface ILayoutIgnorer
	{
		bool ignoreLayout { get; }
	}

	public interface IMeshModifier
	{
		void ModifyMesh(VertexHelper verts);
	}

	[Serializable]
	public struct Vertex
	{
		public Vector3 position;
		public Color color;
		public Vector2 uv0;
		public Vector2 uv1;
		public Vector2 uv2;
		public Vector2 uv3;
		public Vector3 normal;
		public Vector3 tangent;
		public int x;
		public int y;
		public int z;
	}

	public partial class VertexHelper : IDisposable
	{
		private readonly List<Vector3> _positions = new List<Vector3>();
		private readonly List<Color32> _colors = new List<Color32>();
		private readonly List<Vector2> _uvs = new List<Vector2>();
		private readonly List<int> _indices = new List<int>();

		public int currentVertCount => _positions.Count;
		public int currentIndexCount => _indices.Count;

		public void Clear()
		{
			_positions.Clear();
			_colors.Clear();
			_uvs.Clear();
			_indices.Clear();
		}

		public void AddVert(Vector3 position, Color32 color, Vector2 uv0) { _positions.Add(position); _colors.Add(color); _uvs.Add(uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1) { AddVert(position, color, uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1, Vector2 uv2, Vector2 uv3) { AddVert(position, color, uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1, Vector3 normal, Vector3 tangent) { AddVert(position, color, uv0); }
		public void AddVert(Vector3 position, Color32 color, Vector2 uv0, Vector2 uv1, Vector3 normal, Vector4 tangent) { AddVert(position, color, uv0); }
		public void AddVert(Vertex v) { _positions.Add(v.position); _colors.Add(v.color); _uvs.Add(v.uv0); }
		public void AddTriangle(int idx0, int idx1, int idx2) { _indices.Add(idx0); _indices.Add(idx1); _indices.Add(idx2); }
		public void AddUIVertexQuad(Vertex[] verts) { }
		public void AddUIVertexStream(List<Vertex> verts, List<int> indices) { }
		public void AddUIVertexTriangleStream(List<Vertex> verts) { }
		public void FillMesh(Godot.Mesh mesh) { }
		public void GetUIVertexStream(List<Vertex> stream) { }
		public void PopulateUIVertex(ref Vertex vertex, int i) { }
		public void SetUIVertex(Vertex vertex, int i) { }
		public void Dispose() { }
	}

	[Serializable]
	public struct Vector3Round
	{
		public float value;
	}

	public partial class LayoutElement : ComponentBase, ILayoutElement, ILayoutIgnorer
	{
		public bool ignoreLayout { get; set; }
		public float minWidth { get; set; } = -1f;
		public float minHeight { get; set; } = -1f;
		public float preferredWidth { get; set; } = -1f;
		public float preferredHeight { get; set; } = -1f;
		public float flexibleWidth { get; set; } = -1f;
		public float flexibleHeight { get; set; } = -1f;
		public int layoutPriority { get; set; } = 1;

		public void CalculateLayoutInputHorizontal() { }
		public void CalculateLayoutInputVertical() { }
	}

	public abstract partial class LayoutGroup : ComponentBase, ILayoutElement, ILayoutGroup
	{
		public RectOffset padding { get; set; } = new RectOffset();
		public TextAnchor childAlignment { get; set; } = TextAnchor.UpperLeft;
		public float minWidth { get; set; }
		public float preferredWidth { get; set; }
		public float flexibleWidth { get; set; }
		public float minHeight { get; set; }
		public float preferredHeight { get; set; }
		public float flexibleHeight { get; set; }
		public int layoutPriority => 0;

		public virtual void CalculateLayoutInputHorizontal() { }
		public virtual void CalculateLayoutInputVertical() { }
		public virtual void SetLayoutHorizontal() { }
		public virtual void SetLayoutVertical() { }
	}

	public abstract partial class HorizontalOrVerticalLayoutGroup : LayoutGroup
	{
		public float spacing { get; set; }
		public bool childForceExpandWidth { get; set; } = true;
		public bool childForceExpandHeight { get; set; } = true;
		public bool childControlWidth { get; set; } = true;
		public bool childControlHeight { get; set; } = true;
		public bool childScaleWidth { get; set; }
		public bool childScaleHeight { get; set; }
		public bool reverseArrangement { get; set; }
	}

	public partial class HorizontalLayoutGroup : HorizontalOrVerticalLayoutGroup { }
	public partial class VerticalLayoutGroup : HorizontalOrVerticalLayoutGroup { }

	public partial class GridLayoutGroup : LayoutGroup
	{
		public Corner startCorner { get; set; } = Corner.UpperLeft;
		public Axis startAxis { get; set; } = Axis.Horizontal;
		public Vector2 cellSize { get; set; } = new Vector2(100f, 100f);
		public Vector2 spacing { get; set; } = Vector2.zero;
		public Constraint constraint { get; set; } = Constraint.Flexible;
		public int constraintCount { get; set; } = 2;

		public enum Corner { UpperLeft = 0, UpperRight = 1, LowerLeft = 2, LowerRight = 3 }
		public enum Axis { Horizontal = 0, Vertical = 1 }
		public enum Constraint { Flexible = 0, FixedColumnCount = 1, FixedRowCount = 2 }
	}

	public partial class ContentSizeFitter : ComponentBase, ILayoutSelfController
	{
		public FitMode horizontalFit { get; set; } = FitMode.Unconstrained;
		public FitMode verticalFit { get; set; } = FitMode.Unconstrained;

		public enum FitMode
		{
			Unconstrained = 0,
			MinSize = 1,
			PreferredSize = 2
		}

		public void SetLayoutHorizontal() { }
		public void SetLayoutVertical() { }
	}

	public partial class AspectRatioFitter : ComponentBase, ILayoutSelfController
	{
		public AspectMode aspectMode { get; set; } = AspectMode.None;
		public float aspectRatio { get; set; } = 1f;

		public enum AspectMode
		{
			None = 0,
			WidthControlsHeight = 1,
			HeightControlsWidth = 2,
			FitInParent = 3,
			EnvelopeParent = 4
		}

		public void SetLayoutHorizontal() { }
		public void SetLayoutVertical() { }
	}

	public partial class Mask : ComponentBase
	{
		public bool showMaskGraphic { get; set; } = true;
		public Graphic? graphic { get; set; }
	}

	public partial class RectMask2D : ComponentBase
	{
		public Vector4 padding { get; set; } = Vector4.zero;
		public Vector2Int softness { get; set; } = Vector2Int.zero;
	}

	public abstract partial class BaseMeshEffect : ComponentBase
	{
		public virtual void ModifyMesh(VertexHelper vh) { }
	}

	public partial class Shadow : BaseMeshEffect
	{
		public Color effectColor { get; set; } = new Color(0f, 0f, 0f, 0.5f);
		public Vector2 effectDistance { get; set; } = new Vector2(1f, -1f);
		public bool useGraphicAlpha { get; set; } = true;
	}

	public partial class Outline : Shadow { }

	public partial class PositionAsUV1 : BaseMeshEffect { }

	public static class LayoutRebuilder
	{
		public static void ForceRebuildLayoutImmediate(RectTransform layoutRoot) { }
		public static void MarkLayoutForRebuild(RectTransform rect) { }
	}

	public static class LayoutUtility
	{
		public static float GetMinWidth(RectTransform rect) => 0f;
		public static float GetPreferredWidth(RectTransform rect) => 100f;
		public static float GetFlexibleWidth(RectTransform rect) => 0f;
		public static float GetMinHeight(RectTransform rect) => 0f;
		public static float GetPreferredHeight(RectTransform rect) => 100f;
		public static float GetFlexibleHeight(RectTransform rect) => 0f;
		public static float GetLayoutProperty(RectTransform rect, Func<ILayoutElement, float> property, float defaultValue) => defaultValue;
	}

	public static class CanvasUpdateRegistry
	{
		public static void RegisterCanvasElementForLayoutRebuild(ICanvasElement element) { }
		public static void RegisterCanvasElementForGraphicRebuild(ICanvasElement element) { }
		public static void UnRegisterCanvasElementForRebuild(ICanvasElement element) { }
		public static bool IsRebuildingLayout() => false;
		public static bool IsRebuildingGraphics() => false;
		public static void PerformUpdate() { }
	}

	public interface ICanvasElement
	{
		void Rebuild(CanvasUpdate executing);
		RectTransform transform { get; }
		void LayoutComplete();
		void GraphicUpdateComplete();
		bool IsDestroyed();
	}

}
