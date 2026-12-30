using Godot;
using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Graphic : ComponentBase
	{
		private Color _color = Color.white;
		private bool _raycastTarget = true;
		private Material? _material;

		public virtual Color color
		{
			get => _color;
			set => _color = value;
		}

		public bool raycastTarget
		{
			get => _raycastTarget;
			set => _raycastTarget = value;
		}

		public Material? material
		{
			get => _material;
			set => _material = value;
		}

		public Material? defaultMaterial { get; set; }
		public Material materialForRendering => material ?? (defaultMaterial ??= new Material());

		public virtual Texture? mainTexture => null;
		public int depth => 0;
		public RectTransform? rectTransform => gameObject?.GetComponent<RectTransform>();
		public Canvas? canvas => GetComponentInParent<Canvas>();
		private CanvasRenderer? _canvasRenderer;
		public CanvasRenderer canvasRenderer
		{
			get
			{
				if (_canvasRenderer == null)
				{
					_canvasRenderer = gameObject?.GetComponent<CanvasRenderer>() ?? new CanvasRenderer();
				}
				return _canvasRenderer;
			}
		}

		public virtual void SetAllDirty() { }
		public virtual void SetLayoutDirty() { }
		public virtual void SetVerticesDirty() { }
		public virtual void SetMaterialDirty() { }
		public virtual void SetNativeSize() { }
		public virtual bool Raycast(Vector2 sp, Camera? eventCamera) => false;
		public Vector2 GetPixelAdjustedRect() => new Vector2(100f, 100f);
		public void CrossFadeColor(Color targetColor, float duration, bool ignoreTimeScale, bool useAlpha) { }
		public void CrossFadeAlpha(float alpha, float duration, bool ignoreTimeScale) { }
	}

	public partial class MaskableGraphic : Graphic
	{
		private bool _maskable = true;
		public bool maskable
		{
			get => _maskable;
			set => _maskable = value;
		}
	}

	public partial class Image : MaskableGraphic
	{
		private Sprite? _sprite;
		private Sprite? _overrideSprite;
		private Image.Type _type = Image.Type.Simple;
		private bool _preserveAspect = false;
		private float _fillAmount = 1f;
		private bool _fillCenter = true;
		private Image.FillMethod _fillMethod = Image.FillMethod.Radial360;
		private int _fillOrigin = 0;
		private bool _fillClockwise = true;
		private float _pixelsPerUnitMultiplier = 1f;

		public Sprite? sprite
		{
			get => _sprite;
			set => _sprite = value;
		}

		public Sprite? overrideSprite
		{
			get => _overrideSprite ?? _sprite;
			set => _overrideSprite = value;
		}

		public Image.Type type
		{
			get => _type;
			set => _type = value;
		}

		public bool preserveAspect
		{
			get => _preserveAspect;
			set => _preserveAspect = value;
		}

		public float fillAmount
		{
			get => _fillAmount;
			set => _fillAmount = value;
		}

		public bool fillCenter
		{
			get => _fillCenter;
			set => _fillCenter = value;
		}

		public Image.FillMethod fillMethod
		{
			get => _fillMethod;
			set => _fillMethod = value;
		}

		public int fillOrigin
		{
			get => _fillOrigin;
			set => _fillOrigin = value;
		}

		public bool fillClockwise
		{
			get => _fillClockwise;
			set => _fillClockwise = value;
		}

		public float pixelsPerUnitMultiplier
		{
			get => _pixelsPerUnitMultiplier;
			set => _pixelsPerUnitMultiplier = value;
		}

		public float pixelsPerUnit => 100f;
		public float alphaHitTestMinimumThreshold { get; set; } = 0f;
		public bool useSpriteMesh { get; set; } = false;

		public override Texture? mainTexture => sprite?.texture;

		public enum Type
		{
			Simple = 0,
			Sliced = 1,
			Tiled = 2,
			Filled = 3
		}

		public enum FillMethod
		{
			Horizontal = 0,
			Vertical = 1,
			Radial90 = 2,
			Radial180 = 3,
			Radial360 = 4
		}
	}

	public partial class RawImage : MaskableGraphic
	{
		private Texture? _texture;
		private Rect _uvRect = new Rect(0f, 0f, 1f, 1f);

		public Texture? texture
		{
			get => _texture;
			set => _texture = value;
		}

		public Rect uvRect
		{
			get => _uvRect;
			set => _uvRect = value;
		}

		public override Texture? mainTexture => texture;
	}

	public partial class Text : MaskableGraphic
	{
		private string _text = "";
		private Font? _font;
		private int _fontSize = 14;
		private FontStyle _fontStyle = FontStyle.Normal;
		private TextAnchor _alignment = TextAnchor.UpperLeft;
		private bool _supportRichText = true;
		private bool _resizeTextForBestFit = false;
		private bool _alignByGeometry = false;
		private float _lineSpacing = 1f;
		private HorizontalWrapMode _horizontalOverflow = HorizontalWrapMode.Wrap;
		private VerticalWrapMode _verticalOverflow = VerticalWrapMode.Truncate;

		public virtual string text
		{
			get => _text;
			set => _text = value ?? "";
		}

		public Font? font
		{
			get => _font;
			set => _font = value;
		}

		public int fontSize
		{
			get => _fontSize;
			set => _fontSize = value;
		}

		public FontStyle fontStyle
		{
			get => _fontStyle;
			set => _fontStyle = value;
		}

		public TextAnchor alignment
		{
			get => _alignment;
			set => _alignment = value;
		}

		public bool supportRichText
		{
			get => _supportRichText;
			set => _supportRichText = value;
		}

		public bool resizeTextForBestFit
		{
			get => _resizeTextForBestFit;
			set => _resizeTextForBestFit = value;
		}

		public int resizeTextMinSize { get; set; } = 1;
		public int resizeTextMaxSize { get; set; } = 40;
		public bool alignByGeometry
		{
			get => _alignByGeometry;
			set => _alignByGeometry = value;
		}

		public float lineSpacing
		{
			get => _lineSpacing;
			set => _lineSpacing = value;
		}

		public HorizontalWrapMode horizontalOverflow
		{
			get => _horizontalOverflow;
			set => _horizontalOverflow = value;
		}

		public VerticalWrapMode verticalOverflow
		{
			get => _verticalOverflow;
			set => _verticalOverflow = value;
		}

		public float preferredWidth => _text != null ? _text.Length * _fontSize * 0.5f : 0f;
		public float preferredHeight => _fontSize;
		public float flexibleWidth => 0f;
		public float minWidth => 0f;
		public float minHeight => 0f;
		public float flexibleHeight => 0f;
		public int layoutPriority => 0;
	}

	public partial class Selectable : ComponentBase
	{
		private bool _interactable = true;

		public bool interactable
		{
			get => _interactable;
			set => _interactable = value;
		}

		public Transition transition { get; set; } = Transition.ColorTint;
		public Graphic? targetGraphic { get; set; }
		public ColorBlock colors { get; set; } = ColorBlock.defaultColorBlock;
		public SpriteState spriteState { get; set; } = new SpriteState();
		public AnimationTriggers animationTriggers { get; set; } = new AnimationTriggers();
		public Navigation navigation { get; set; } = new Navigation();

		public bool IsInteractable() => _interactable && enabledInHierarchy;
		public virtual void Select() { }
		public virtual void OnPointerEnter() { }
		public virtual void OnPointerExit() { }
		public virtual void OnPointerDown() { }
		public virtual void OnPointerUp() { }
		public virtual void OnSelect() { }
		public virtual void OnDeselect() { }

		public enum Transition
		{
			None = 0,
			ColorTint = 1,
			SpriteSwap = 2,
			Animation = 3
		}

		public enum SelectionState
		{
			Normal = 0,
			Highlighted = 1,
			Pressed = 2,
			Selected = 3,
			Disabled = 4
		}
	}

	[System.Serializable]
	public struct ColorBlock
	{
		public Color normalColor;
		public Color highlightedColor;
		public Color pressedColor;
		public Color selectedColor;
		public Color disabledColor;
		public float colorMultiplier;
		public float fadeDuration;

		public static ColorBlock defaultColorBlock => new ColorBlock
		{
			normalColor = new Color(1f, 1f, 1f, 1f),
			highlightedColor = new Color(0.9608f, 0.9608f, 0.9608f, 1f),
			pressedColor = new Color(0.7843f, 0.7843f, 0.7843f, 1f),
			selectedColor = new Color(0.9608f, 0.9608f, 0.9608f, 1f),
			disabledColor = new Color(0.7843f, 0.7843f, 0.7843f, 0.50196f),
			colorMultiplier = 1f,
			fadeDuration = 0.1f
		};
	}

	[System.Serializable]
	public struct SpriteState
	{
		public Sprite? highlightedSprite;
		public Sprite? pressedSprite;
		public Sprite? selectedSprite;
		public Sprite? disabledSprite;
	}

	[System.Serializable]
	public class AnimationTriggers
	{
		public string normalTrigger = "Normal";
		public string highlightedTrigger = "Highlighted";
		public string pressedTrigger = "Pressed";
		public string selectedTrigger = "Selected";
		public string disabledTrigger = "Disabled";
	}

	[System.Serializable]
	public struct Navigation
	{
		public Mode mode;
		public bool wrapAround;
		public Selectable? selectOnUp;
		public Selectable? selectOnDown;
		public Selectable? selectOnLeft;
		public Selectable? selectOnRight;

		public enum Mode
		{
			None = 0,
			Horizontal = 1,
			Vertical = 2,
			Automatic = 3,
			Explicit = 4
		}
	}
}
