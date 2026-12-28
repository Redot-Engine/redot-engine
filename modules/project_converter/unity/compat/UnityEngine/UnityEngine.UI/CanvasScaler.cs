namespace UnityEngine.UI
{
	public partial class CanvasScaler : MonoBehaviour
	{
		public ScaleMode uiScaleMode { get; set; } = ScaleMode.ConstantPixelSize;
		public float referencePixelsPerUnit { get; set; } = 100f;
		public float scaleFactor { get; set; } = 1f;
		public Vector2 referenceResolution { get; set; } = new Vector2(800f, 600f);
		public ScreenMatchMode screenMatchMode { get; set; } = ScreenMatchMode.MatchWidthOrHeight;
		public float matchWidthOrHeight { get; set; } = 0f;
		public Unit physicalUnit { get; set; } = Unit.Points;
		public float fallbackScreenDPI { get; set; } = 96f;
		public float defaultSpriteDPI { get; set; } = 96f;
		public float dynamicPixelsPerUnit { get; set; } = 1f;

		public enum ScaleMode
		{
			ConstantPixelSize = 0,
			ScaleWithScreenSize = 1,
			ConstantPhysicalSize = 2
		}

		public enum ScreenMatchMode
		{
			MatchWidthOrHeight = 0,
			Expand = 1,
			Shrink = 2
		}

		public enum Unit
		{
			Centimeters = 0,
			Millimeters = 1,
			Inches = 2,
			Points = 3,
			Picas = 4
		}
	}

	public partial class GraphicRaycaster : MonoBehaviour
	{
		public bool ignoreReversedGraphics { get; set; } = true;
		public BlockingObjects blockingObjects { get; set; } = BlockingObjects.None;
		public LayerMask blockingMask { get; set; } = -1;
		public Camera? eventCamera { get; set; }
		public int renderOrderPriority => 0;

		public enum BlockingObjects
		{
			None = 0,
			TwoD = 1,
			ThreeD = 2,
			All = 3
		}
	}
}
