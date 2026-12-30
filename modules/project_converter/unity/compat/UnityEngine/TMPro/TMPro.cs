using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.TextCore;
using UnityEngine.TextCore.LowLevel;
using UnityEngine.UI;

namespace TMPro
{
	public enum AtlasPopulationMode
	{
		Static = 0,
		Dynamic = 1,
		DynamicOS = 2
	}

	public enum OTL_FeatureTag
	{
		kern = 0,
		liga = 1,
		clig = 2,
		calt = 3,
		frac = 4,
		numr = 5,
		dnom = 6,
		sups = 7,
		subs = 8,
		smcp = 9,
		c2sc = 10,
		onum = 11,
		lnum = 12,
		pnum = 13,
		tnum = 14
	}

	public enum TextAlignmentOptions
	{
		TopLeft = 257,
		Top = 258,
		TopRight = 260,
		TopJustified = 264,
		TopFlush = 272,
		TopGeoAligned = 288,
		Left = 513,
		Center = 514,
		Right = 516,
		Justified = 520,
		Flush = 528,
		CenterGeoAligned = 544,
		BottomLeft = 1025,
		Bottom = 1026,
		BottomRight = 1028,
		BottomJustified = 1032,
		BottomFlush = 1040,
		BottomGeoAligned = 1056,
		BaselineLeft = 2049,
		Baseline = 2050,
		BaselineRight = 2052,
		BaselineJustified = 2056,
		BaselineFlush = 2064,
		BaselineGeoAligned = 2080,
		MidlineLeft = 4097,
		Midline = 4098,
		MidlineRight = 4100,
		MidlineJustified = 4104,
		MidlineFlush = 4112,
		MidlineGeoAligned = 4128,
		CaplineLeft = 8193,
		Capline = 8194,
		CaplineRight = 8196,
		CaplineJustified = 8200,
		CaplineFlush = 8208,
		CaplineGeoAligned = 8224
	}

	[Flags]
	public enum FontStyles
	{
		Normal = 0,
		Bold = 1,
		Italic = 2,
		Underline = 4,
		LowerCase = 8,
		UpperCase = 16,
		SmallCaps = 32,
		Strikethrough = 64,
		Superscript = 128,
		Subscript = 256,
		Highlight = 512,
		SuperscriptAndSubscript = 384
	}

	public enum TextOverflowModes
	{
		Overflow = 0,
		Ellipsis = 1,
		Masking = 2,
		Truncate = 3,
		ScrollRect = 4,
		Page = 5,
		Linked = 6
	}

	public enum TextWrappingModes
	{
		NoWrap = 0,
		Normal = 1,
		PreserveWhitespace = 2,
		PreserveWhitespaceNoWrap = 3
	}

	public enum TextureMappingOptions
	{
		Character = 0,
		Line = 1,
		Paragraph = 2,
		MatchAspect = 3
	}

	public enum HorizontalAlignmentOptions
	{
		Left = 0,
		Center = 1,
		Right = 2,
		Justified = 3,
		Flush = 4,
		Geometry = 5
	}

	public enum VerticalAlignmentOptions
	{
		Top = 0,
		Middle = 1,
		Bottom = 2,
		Baseline = 3,
		Geometry = 4,
		Capline = 5
	}

	public enum VertexSortingOrder
	{
		Normal = 0,
		Reverse = 1
	}

	public enum TextRenderFlags
	{
		DontRender = 0,
		Render = 1
	}

	public class TMP_FontAsset : UnityEngine.Object
	{
		public Font? sourceFontFile { get; set; }
		public int atlasWidth { get; set; } = 1024;
		public int atlasHeight { get; set; } = 1024;
		public int atlasPadding { get; set; } = 9;
		public bool isMultiAtlasTexturesEnabled { get; set; } = true;
		public FaceInfo faceInfo { get; set; } = new FaceInfo();
		public Material? material { get; set; } = new Material();
		public AtlasPopulationMode atlasPopulationMode { get; set; } = AtlasPopulationMode.Dynamic;
		public Texture2D? atlasTexture { get; set; }

		public TMP_FontAsset() { }
		public TMP_FontAsset(string name)
		{
			this.name = name;
		}

		public static TMP_FontAsset? CreateFontAsset(Font font) => new TMP_FontAsset(font?.name ?? "");
		public static TMP_FontAsset? CreateFontAsset(string fontPath) => new TMP_FontAsset();
		public static TMP_FontAsset? CreateFontAsset(Font font, int samplingPointSize, int atlasPadding, GlyphRenderMode renderMode, int atlasWidth, int atlasHeight, AtlasPopulationMode atlasPopulationMode, bool enableMultiAtlasSupport = true)
		{
			return new TMP_FontAsset(font?.name ?? "")
			{
				sourceFontFile = font,
				atlasWidth = atlasWidth,
				atlasHeight = atlasHeight,
				atlasPadding = atlasPadding,
				atlasPopulationMode = atlasPopulationMode,
				isMultiAtlasTexturesEnabled = enableMultiAtlasSupport
			};
		}
		public bool TryAddCharacters(string characters, out string missingCharacters)
		{
			missingCharacters = "";
			return true;
		}
		public bool TryAddCharacters(uint[] unicodes, out uint[] missingUnicodes)
		{
			missingUnicodes = Array.Empty<uint>();
			return true;
		}
		public bool HasCharacter(int character) => true;
		public bool HasCharacter(char character) => true;
	}

	public class TMP_SpriteAsset : UnityEngine.Object
	{
		public Texture2D? spriteSheet { get; set; }
	}

	public class TMP_StyleSheet : UnityEngine.Object { }

	public class TMP_ColorGradient : UnityEngine.Object
	{
		public Color topLeft { get; set; } = Color.white;
		public Color topRight { get; set; } = Color.white;
		public Color bottomLeft { get; set; } = Color.white;
		public Color bottomRight { get; set; } = Color.white;
	}

	public abstract partial class TMP_InputValidator : ScriptableObject
	{
		public abstract char Validate(ref string text, ref int pos, char ch);
	}

	public class TMP_TextInfoDebug { }

	public class TMP_Settings : UnityEngine.Object
	{
		public static TMP_FontAsset? defaultFontAsset { get; set; }
		public static TMP_SpriteAsset? defaultSpriteAsset { get; set; }
		public static TMP_StyleSheet? defaultStyleSheet { get; set; }
		public static bool enableWordWrapping { get; set; } = true;
		public static bool enableExtraPadding { get; set; } = false;
		public static bool enableRichText { get; set; } = true;
	}

	public partial class TMP_Text : MaskableGraphic
	{
		private string _text = "";
		private TMP_FontAsset? _font;
		private float _fontSize = 36f;
		private bool _enableAutoSizing = false;
		private float _fontSizeMin = 10f;
		private float _fontSizeMax = 72f;
		private FontStyles _fontStyle = FontStyles.Normal;
		private TextAlignmentOptions _alignment = TextAlignmentOptions.TopLeft;
		private bool _richText = true;
		private float _characterSpacing = 0f;
		private float _wordSpacing = 0f;
		private float _lineSpacing = 0f;
		private float _paragraphSpacing = 0f;
		private Color _faceColor = Color.white;
		private Color _outlineColor = Color.black;
		private float _outlineWidth = 0f;
		private bool _enableWordWrapping = true;
		private TextOverflowModes _overflowMode = TextOverflowModes.Overflow;
		private TextWrappingModes _textWrappingMode = TextWrappingModes.Normal;
		private bool _raycastTarget = true;
		private bool _isRightToLeftText = false;
		private bool _enableCulling = false;
		private bool _ignoreVisibility = false;

		public virtual string text
		{
			get => _text;
			set
			{
				_text = value ?? "";
				SyncGodotText();
			}
		}

		public virtual TMP_FontAsset? font
		{
			get => _font;
			set => _font = value;
		}

		public virtual float fontSize
		{
			get => _fontSize;
			set => _fontSize = value;
		}

		public virtual bool enableAutoSizing
		{
			get => _enableAutoSizing;
			set => _enableAutoSizing = value;
		}

		public virtual float fontSizeMin
		{
			get => _fontSizeMin;
			set => _fontSizeMin = value;
		}

		public virtual float fontSizeMax
		{
			get => _fontSizeMax;
			set => _fontSizeMax = value;
		}

		public virtual FontStyles fontStyle
		{
			get => _fontStyle;
			set => _fontStyle = value;
		}

		public virtual TextAlignmentOptions alignment
		{
			get => _alignment;
			set => _alignment = value;
		}

		public virtual bool richText
		{
			get => _richText;
			set => _richText = value;
		}

		public virtual float characterSpacing
		{
			get => _characterSpacing;
			set => _characterSpacing = value;
		}

		public virtual float wordSpacing
		{
			get => _wordSpacing;
			set => _wordSpacing = value;
		}

		public virtual float lineSpacing
		{
			get => _lineSpacing;
			set => _lineSpacing = value;
		}

		public virtual float paragraphSpacing
		{
			get => _paragraphSpacing;
			set => _paragraphSpacing = value;
		}

		public virtual Color faceColor
		{
			get => _faceColor;
			set => _faceColor = value;
		}

		public virtual Color outlineColor
		{
			get => _outlineColor;
			set => _outlineColor = value;
		}

		public virtual float outlineWidth
		{
			get => _outlineWidth;
			set => _outlineWidth = value;
		}

		public virtual bool enableWordWrapping
		{
			get => _enableWordWrapping;
			set
			{
				_enableWordWrapping = value;
				_textWrappingMode = value ? TextWrappingModes.Normal : TextWrappingModes.NoWrap;
			}
		}

		public virtual TextWrappingModes textWrappingMode
		{
			get => _textWrappingMode;
			set
			{
				_textWrappingMode = value;
				_enableWordWrapping = value == TextWrappingModes.Normal || value == TextWrappingModes.PreserveWhitespace;
			}
		}

		public virtual TextOverflowModes overflowMode
		{
			get => _overflowMode;
			set => _overflowMode = value;
		}

		public virtual bool isRightToLeftText
		{
			get => _isRightToLeftText;
			set => _isRightToLeftText = value;
		}

		public virtual bool enableCulling
		{
			get => _enableCulling;
			set => _enableCulling = value;
		}

		public virtual bool ignoreVisibility
		{
			get => _ignoreVisibility;
			set => _ignoreVisibility = value;
		}

		public override Color color
		{
			get => base.color;
			set => base.color = value;
		}

		public bool isTextOverflowing => false;
		public bool isTextTruncated => false;
		public float preferredWidth => _text != null ? _text.Length * _fontSize * 0.5f : 0f;
		public float preferredHeight => _fontSize;
		public float renderedWidth => preferredWidth;
		public float renderedHeight => preferredHeight;
		public int maxVisibleCharacters { get; set; } = 99999;
		public int firstVisibleCharacter { get; set; } = 0;
		public int maxVisibleWords { get; set; } = 99999;
		public float maxVisibleLines { get; set; } = 0f;
		public int pageToDisplay { get; set; } = 0;
		public Vector2 margin { get; set; } = Vector2.zero;
		public Vector4 margin2 { get; set; } = Vector4.zero;
		public TextRenderFlags renderMode { get; set; } = TextRenderFlags.Render;
		public VertexSortingOrder geometrySortingOrder { get; set; } = VertexSortingOrder.Normal;
		public TextureMappingOptions horizontalMapping { get; set; } = TextureMappingOptions.Character;
		public TextureMappingOptions verticalMapping { get; set; } = TextureMappingOptions.Character;
		public bool isOrthographic { get; set; } = false;
		public float alpha { get; set; } = 1f;
		private readonly TMP_TextInfo _textInfo = new TMP_TextInfo();
		public TMP_TextInfo textInfo
		{
			get
			{
				_textInfo.characterCount = _text != null ? _text.Length : 0;
				return _textInfo;
			}
		}
		public Bounds bounds => new Bounds(new Vector3(preferredWidth * 0.5f, 0f, 0f), new Vector3(preferredWidth, preferredHeight, 0f));
		public Bounds textBounds => bounds;
		public Mesh mesh => textInfo.meshInfo[0].mesh ?? new Mesh();
		public bool havePropertiesChanged { get; set; } = false;
		public Material? fontSharedMaterial { get; set; }
		public Material? fontMaterial
		{
			get => fontSharedMaterial;
			set => fontSharedMaterial = value;
		}
		public List<OTL_FeatureTag> fontFeatures { get; } = new List<OTL_FeatureTag>();
		public bool extraPadding { get; set; } = false;
		public bool enableExtraPadding { get; set; } = false;
		public bool isTextObjectScaleStatic { get; set; } = false;
		public bool autoSizeTextContainer { get; set; } = false;
		public bool isOverlay { get; set; } = false;
		public bool enableKerning { get; set; } = true;

		public Vector2 GetPreferredValues() => new Vector2(preferredWidth, preferredHeight);
		public Vector2 GetPreferredValues(float width, float height) => new Vector2(preferredWidth, preferredHeight);
		public Vector2 GetPreferredValues(string text) => new Vector2(preferredWidth, preferredHeight);
		public Vector2 GetPreferredValues(string text, float width, float height) => new Vector2(preferredWidth, preferredHeight);

		public void SetText(string text)
		{
			this.text = text;
		}

		public void SetText(string text, bool syncTextInputBox)
		{
			this.text = text;
		}

		public void SetText(string text, params object[] args)
		{
			this.text = args != null && args.Length > 0 ? string.Format(text ?? "", args) : (text ?? "");
		}

		public void UpdateVertexData() { }
		public void UpdateVertexData(TMP_VertexDataUpdateFlags flags) { }
		public void UpdateGeometry(Mesh mesh, int index) { }

		public void SetCharArray(char[] sourceText, int start, int length)
		{
			this.text = sourceText != null && length > 0 && start >= 0 && start + length <= sourceText.Length
				? new string(sourceText, start, length)
				: "";
		}

		public void SetCharArray(char[] sourceText)
		{
			this.text = sourceText != null ? new string(sourceText) : "";
		}

		public void ForceMeshUpdate() { }
		public void ForceMeshUpdate(bool ignoreActiveState, bool forceTextReparsing) { }
		public void UpdateMeshPadding() { }
		public override void SetAllDirty()
		{
			base.SetAllDirty();
			SyncGodotText();
		}

		public override void SetVerticesDirty()
		{
			base.SetVerticesDirty();
			SyncGodotText();
		}

		protected virtual void SyncGodotText()
		{
			if (gameObject?.godot is Godot.Label label)
			{
				label.Text = _text;
			}
		}
	}

	public partial class TextMeshProUGUI : TMP_Text
	{
		private bool _enableAutoSizing2 = false;
		public bool enableAutoSizing2
		{
			get => _enableAutoSizing2;
			set => _enableAutoSizing2 = value;
		}
		public bool isOverlayEnabled { get; set; } = false;
	}

	public partial class TextMeshPro : TMP_Text
	{
		public bool isOverlayEnabled { get; set; } = false;
		public TextContainer? textContainer { get; set; }
	}

	public enum TextContainerAnchors
	{
		TopLeft = 0,
		Top = 1,
		TopRight = 2,
		Left = 3,
		Middle = 4,
		Right = 5,
		BottomLeft = 6,
		Bottom = 7,
		BottomRight = 8
	}

	public class TextContainer : ComponentBase
	{
		public Vector2 margin { get; set; } = Vector2.zero;
		public bool enableAutoSizing { get; set; } = false;
		public float width { get; set; } = 0f;
		public float height { get; set; } = 0f;
		public TextContainerAnchors anchorPosition { get; set; } = TextContainerAnchors.TopLeft;
	}

	public partial class TMP_InputField : Selectable
	{
		private string _text = "";
		private bool _isFocused = false;
		private int _caretPosition = 0;
		private int _selectionAnchorPosition = 0;
		private int _selectionFocusPosition = 0;

		public class OnChangeEvent : UnityEvent<string> { }
		public class SubmitEvent : UnityEvent<string> { }
		public class SelectionEvent : UnityEvent<string> { }
		public class TextSelectionEvent : UnityEvent<string, int, int> { }
		public class TouchScreenKeyboardEvent : UnityEvent<object> { }

		public string text
		{
			get => _text;
			set
			{
				string newValue = value ?? "";
				if (_text != newValue)
				{
					_text = newValue;
					onValueChanged.Invoke(_text);
					SyncGodotText();
				}
			}
		}

		public OnChangeEvent onValueChanged = new OnChangeEvent();
		public SubmitEvent onEndEdit = new SubmitEvent();
		public SubmitEvent onSubmit = new SubmitEvent();
		public SelectionEvent onSelect = new SelectionEvent();
		public SelectionEvent onDeselect = new SelectionEvent();
		public TextSelectionEvent onTextSelection = new TextSelectionEvent();
		public TextSelectionEvent onEndTextSelection = new TextSelectionEvent();
		public TouchScreenKeyboardEvent onTouchScreenKeyboardStatusChanged = new TouchScreenKeyboardEvent();

		public TMP_Text? textComponent { get; set; }
		public Graphic? placeholder { get; set; }
		public ContentType contentType { get; set; } = ContentType.Standard;
		public InputType inputType { get; set; } = InputType.Standard;
		public LineType lineType { get; set; } = LineType.SingleLine;
		public CharacterValidation characterValidation { get; set; } = CharacterValidation.None;
		public int characterLimit { get; set; } = 0;
		public bool readOnly { get; set; } = false;
		public bool isFocused => _isFocused;
		public int caretPosition
		{
			get => _caretPosition;
			set => _caretPosition = value;
		}
		public int caretWidth { get; set; } = 1;
		public Color caretColor { get; set; } = Color.black;
		public bool customCaretColor { get; set; } = false;
		public Color selectionColor { get; set; } = new Color(0.658f, 0.807f, 1f, 0.5f);
		public bool shouldHideMobileInput { get; set; } = true;
		public bool shouldHideSoftKeyboard { get; set; } = false;
		public bool multiLine => lineType == LineType.MultiLineNewline || lineType == LineType.MultiLineSubmit;
		public int selectionAnchorPosition
		{
			get => _selectionAnchorPosition;
			set => _selectionAnchorPosition = value;
		}
		public int selectionFocusPosition
		{
			get => _selectionFocusPosition;
			set => _selectionFocusPosition = value;
		}
		public bool isReadOnly => readOnly;
		public float pointSize { get; set; } = 14f;
		public float fontSize { get; set; } = 14f;
		public bool richText { get; set; } = true;

		public void ActivateInputField() { _isFocused = true; }
		public void DeactivateInputField()
		{
			if (_isFocused)
			{
				_isFocused = false;
				onEndEdit.Invoke(_text);
			}
		}
		public void SetTextWithoutNotify(string input)
		{
			_text = input ?? "";
			SyncGodotText();
		}
		public void MoveTextEnd(bool shift) { }
		public void MoveTextStart(bool shift) { }
		public void ForceLabelUpdate() { }
		public void ReleaseSelection() { }

		private void SyncGodotText()
		{
			if (gameObject?.godot is Godot.LineEdit edit)
			{
				edit.Text = _text;
			}
		}

		public enum ContentType
		{
			Standard = 0,
			Autocorrected = 1,
			IntegerNumber = 2,
			DecimalNumber = 3,
			Alphanumeric = 4,
			Name = 5,
			EmailAddress = 6,
			Password = 7,
			Pin = 8,
			Custom = 9
		}

		public enum InputType
		{
			Standard = 0,
			AutoCorrect = 1,
			Password = 2
		}

		public enum LineType
		{
			SingleLine = 0,
			MultiLineSubmit = 1,
			MultiLineNewline = 2
		}

		public enum CharacterValidation
		{
			None = 0,
			Digit = 1,
			Integer = 2,
			Decimal = 3,
			Alphanumeric = 4,
			Name = 5,
			Regex = 6,
			EmailAddress = 7,
			CustomValidator = 8
		}
	}

	public partial class TMP_Dropdown : Selectable
	{
		private int _value = 0;

		[Serializable]
		public class OptionData
		{
			public string text;
			public Sprite? image;

			public OptionData() { }
			public OptionData(string text) { this.text = text; }
			public OptionData(Sprite image) { this.image = image; }
			public OptionData(string text, Sprite image)
			{
				this.text = text;
				this.image = image;
			}
		}

		public class DropdownEvent : UnityEvent<int> { }
		public class ToggleEvent : UnityEvent<bool> { }

		public List<OptionData> options = new List<OptionData>();
		public DropdownEvent onValueChanged = new DropdownEvent();
		public ToggleEvent onShow = new ToggleEvent();
		public TMP_Text? captionText { get; set; }
		public Image? captionImage { get; set; }
		public TMP_Text? itemText { get; set; }
		public Image? itemImage { get; set; }
		public RectTransform? template { get; set; }
		public float alphaFadeSpeed { get; set; } = 0.15f;
		public bool IsExpanded => false;
		public bool multiSelect { get; set; } = false;

		public int value
		{
			get => _value;
			set
			{
				int clamped = options.Count == 0 ? 0 : Mathf.Clamp(value, 0, options.Count - 1);
				if (_value != clamped)
				{
					_value = clamped;
					RefreshShownValue();
					onValueChanged.Invoke(_value);
				}
			}
		}

		public void AddOptions(List<OptionData> options)
		{
			this.options.AddRange(options);
			RefreshShownValue();
		}
		public void AddOptions(List<string> options)
		{
			foreach (string option in options)
			{
				this.options.Add(new OptionData(option));
			}
			RefreshShownValue();
		}
		public void AddOptions(List<Sprite> options)
		{
			foreach (Sprite option in options)
			{
				this.options.Add(new OptionData(option));
			}
			RefreshShownValue();
		}
		public void ClearOptions()
		{
			options.Clear();
			RefreshShownValue();
		}
		public void RefreshShownValue()
		{
			if (captionText != null)
			{
				captionText.text = options.Count > 0 && _value >= 0 && _value < options.Count ? options[_value].text : "";
			}
		}
		public void SetValueWithoutNotify(int input)
		{
			_value = options.Count == 0 ? 0 : Mathf.Clamp(input, 0, options.Count - 1);
			RefreshShownValue();
		}
		public void Show() { }
		public void Hide() { }
		public void SetValueWithoutNotify(int input, bool dummy) => SetValueWithoutNotify(input);
	}

	public partial class TMP_Scrollbar : Selectable
	{
		public float value { get; set; } = 0f;
		public float size { get; set; } = 0.2f;
	}

	public partial class TMP_SpriteAnimator : ComponentBase
	{
		public void StopAllAnimations() { }
	}

	[Flags]
	public enum TMP_VertexDataUpdateFlags
	{
		None = 0,
		Vertices = 1,
		Uv0 = 2,
		Uv2 = 4,
		Uv4 = 8,
		Colors32 = 16,
		Normals = 32,
		Tangents = 64,
		All = 255
	}

	public enum TMP_TextElementType
	{
		Character = 0,
		Sprite = 1
	}

	public struct TMP_CharacterInfo
	{
		public char character;
		public int index;
		public int vertexIndex;
		public int materialReferenceIndex;
		public int lineNumber;
		public int pageNumber;
		public bool isVisible;
		public Vector3 bottomLeft;
		public Vector3 topLeft;
		public Vector3 topRight;
		public Vector3 bottomRight;
		public float baseLine;
		public float origin;
		public float xAdvance;
		public float ascender;
		public float descender;
		public float scale;
		public TMP_FontAsset? fontAsset;
		public TMP_TextElementType elementType;
	}

	public struct TMP_WordInfo
	{
		public int firstCharacterIndex;
		public int lastCharacterIndex;
		public int characterCount;
		public string GetWord() => characterCount > 0 ? new string(' ', characterCount) : "";
		public string GetWord(TMP_CharacterInfo[] characterInfo)
		{
			if (characterInfo == null || characterCount <= 0)
			{
				return "";
			}
			char[] chars = new char[characterCount];
			for (int i = 0; i < characterCount; i++)
			{
				int index = firstCharacterIndex + i;
				chars[i] = index >= 0 && index < characterInfo.Length ? characterInfo[index].character : ' ';
			}
			return new string(chars);
		}
	}

	public struct TMP_LinkInfo
	{
		public int hashCode;
		public int linkIdFirstCharacterIndex;
		public int linkIdLength;
		public int linkTextfirstCharacterIndex;
		public int linkTextLength;
		public int firstCharacterIndex;
		public int characterCount;
		public string GetLinkID()
		{
			return linkIdLength > 0 ? new string(' ', linkIdLength) : "";
		}
		public string GetLinkText()
		{
			return linkTextLength > 0 ? new string(' ', linkTextLength) : "";
		}
	}

	public struct TMP_LineInfo
	{
		public int characterCount;
		public int visibleCharacterCount;
		public int spaceCount;
		public int wordCount;
		public int firstCharacterIndex;
		public int firstVisibleCharacterIndex;
		public int lastCharacterIndex;
		public int lastVisibleCharacterIndex;
		public float length;
		public float lineHeight;
		public float ascender;
		public float baseline;
		public float descender;
		public float maxAdvance;
		public float width;
		public float marginLeft;
		public float marginRight;
		public HorizontalAlignmentOptions alignment;
		public UnityEngine.Bounds lineExtents;
	}

	public sealed class TMPUV0Array
	{
		private Vector4[] values;

		public TMPUV0Array()
		{
			values = Array.Empty<Vector4>();
		}

		public TMPUV0Array(Vector4[] source)
		{
			values = source ?? Array.Empty<Vector4>();
		}

		public TMPUV0Array(Vector2[] source)
		{
			if (source == null)
			{
				values = Array.Empty<Vector4>();
				return;
			}
			values = new Vector4[source.Length];
			for (int i = 0; i < source.Length; i++)
			{
				values[i] = new Vector4(source[i].x, source[i].y, 0.0f, 0.0f);
			}
		}

		public int Length => values.Length;

		public Vector4 this[int index]
		{
			get => values[index];
			set => values[index] = value;
		}

		public TMPUV0Array CloneArray()
		{
			return new TMPUV0Array((Vector4[])values.Clone());
		}

		public static implicit operator TMPUV0Array(Vector4[] source) => new TMPUV0Array(source);

		public static implicit operator TMPUV0Array(Vector2[] source) => new TMPUV0Array(source);

		public static implicit operator Vector4[](TMPUV0Array source)
		{
			return source != null ? source.values : Array.Empty<Vector4>();
		}

		public static implicit operator Vector2[](TMPUV0Array source)
		{
			if (source == null)
			{
				return Array.Empty<Vector2>();
			}
			Vector2[] result = new Vector2[source.values.Length];
			for (int i = 0; i < source.values.Length; i++)
			{
				result[i] = new Vector2(source.values[i].x, source.values[i].y);
			}
			return result;
		}
	}

	public class TMP_MeshInfo
	{
		public Vector3[] vertices = Array.Empty<Vector3>();
		public Vector3[] normals = Array.Empty<Vector3>();
		public Vector4[] tangents = Array.Empty<Vector4>();
		public TMPUV0Array uvs0 = new TMPUV0Array();
		public Vector2[] uvs2 = Array.Empty<Vector2>();
		public Color32[] colors32 = Array.Empty<Color32>();
		public UIVertex[] uiVertices = Array.Empty<UIVertex>();
		public Mesh? mesh = new Mesh();
		public int vertexCount => vertices.Length;

		public void SortGeometry(VertexSortingOrder order) { }
		public void SortGeometry(int order) { }
		public void SortGeometry(List<int> sortingOrder) { }

		public void SwapVertexData(int src, int dst)
		{
			if (vertices != null && src >= 0 && dst >= 0 && src < vertices.Length && dst < vertices.Length)
			{
				for (int i = 0; i < 4 && src + i < vertices.Length && dst + i < vertices.Length; i++)
				{
					(vertices[src + i], vertices[dst + i]) = (vertices[dst + i], vertices[src + i]);
					if (colors32 != null && src + i < colors32.Length && dst + i < colors32.Length)
					{
						(colors32[src + i], colors32[dst + i]) = (colors32[dst + i], colors32[src + i]);
					}
				}
			}
		}
	}

	public class TMP_TextInfo
	{
		public int characterCount;
		public int lineCount;
		public int wordCount;
		public int spaceCount;
		public int spriteCount;
		public int linkCount;
		public int pageCount = 1;
		public TMP_CharacterInfo[] characterInfo = Array.Empty<TMP_CharacterInfo>();
		public TMP_WordInfo[] wordInfo = Array.Empty<TMP_WordInfo>();
		public TMP_LineInfo[] lineInfo = Array.Empty<TMP_LineInfo>();
		public TMP_LinkInfo[] linkInfo = Array.Empty<TMP_LinkInfo>();
		public TMP_MeshInfo[] meshInfo = new TMP_MeshInfo[] { new TMP_MeshInfo() };

		public TMP_MeshInfo[] CopyMeshInfoVertexData()
		{
			TMP_MeshInfo[] copy = new TMP_MeshInfo[meshInfo.Length];
			for (int i = 0; i < meshInfo.Length; i++)
			{
				copy[i] = new TMP_MeshInfo
				{
					vertices = (Vector3[])meshInfo[i].vertices.Clone(),
					normals = (Vector3[])meshInfo[i].normals.Clone(),
					tangents = (Vector4[])meshInfo[i].tangents.Clone(),
					uvs0 = meshInfo[i].uvs0.CloneArray(),
					uvs2 = (Vector2[])meshInfo[i].uvs2.Clone(),
					colors32 = (Color32[])meshInfo[i].colors32.Clone(),
					uiVertices = (UIVertex[])meshInfo[i].uiVertices.Clone()
				};
			}
			return copy;
		}
	}

	public static class ShaderUtilities
	{
		public static int ID_MainTex => 0;
		public static int ID_FaceTex => 1;
		public static int ID_FaceColor => 2;
		public static int ID_FaceDilate => 3;
		public static int ID_Shininess => 4;
		public static int ID_UnderlayColor => 5;
		public static int ID_UnderlayOffsetX => 6;
		public static int ID_UnderlayOffsetY => 7;
		public static int ID_UnderlayDilate => 8;
		public static int ID_UnderlaySoftness => 9;
		public static int ID_WeightNormal => 10;
		public static int ID_WeightBold => 11;
		public static int ID_OutlineTex => 12;
		public static int ID_OutlineWidth => 13;
		public static int ID_OutlineSoftness => 14;
		public static int ID_OutlineColor => 15;
		public static int ID_Outline2Color => 16;
		public static int ID_Outline2Width => 17;
		public static int ID_Padding => 18;
		public static int ID_GradientScale => 19;
		public static int ID_ScaleX => 20;
		public static int ID_ScaleY => 21;
		public static int ID_PerspectiveFilter => 22;
		public static int ID_Sharpness => 23;
		public static int ID_TextureWidth => 24;
		public static int ID_TextureHeight => 25;
		public static int ID_BevelAmount => 26;
		public static int ID_GlowColor => 27;
		public static int ID_GlowOffset => 28;
		public static int ID_GlowPower => 29;
		public static int ID_GlowOuter => 30;
		public static int ID_GlowInner => 31;
		public static int ID_LightAngle => 32;
		public static int ID_EnvMap => 33;
		public static int ID_EnvMatrix => 34;
		public static int ID_EnvMatrixRotation => 35;
		public static int ID_MaskCoord => 36;
		public static int ID_ClipRect => 37;
		public static int ID_MaskSoftnessX => 38;
		public static int ID_MaskSoftnessY => 39;
		public static int ID_VertexOffsetX => 40;
		public static int ID_VertexOffsetY => 41;
		public static int ID_UseClipRect => 42;
		public static int ID_StencilID => 43;
		public static int ID_StencilOp => 44;
		public static int ID_StencilComp => 45;
		public static int ID_StencilReadMask => 46;
		public static int ID_StencilWriteMask => 47;
		public static int ID_ShaderFlags => 48;
		public static int ID_ScaleRatio_A => 49;
		public static int ID_ScaleRatio_B => 50;
		public static int ID_ScaleRatio_C => 51;
		public static bool IsShaderPropertyId(int id) => id >= 0 && id <= 51;
	}

	public class FastAction
	{
		private readonly List<Action> _callbacks = new List<Action>();
		public void Add(Action rhs)
		{
			if (!_callbacks.Contains(rhs))
			{
				_callbacks.Add(rhs);
			}
		}
		public void Remove(Action rhs) => _callbacks.Remove(rhs);
		public void Call()
		{
			foreach (Action callback in _callbacks.ToArray())
			{
				callback();
			}
		}
	}

	public class FastAction<T>
	{
		private readonly List<Action<T>> _callbacks = new List<Action<T>>();
		public void Add(Action<T> rhs)
		{
			if (!_callbacks.Contains(rhs))
			{
				_callbacks.Add(rhs);
			}
		}
		public void Remove(Action<T> rhs) => _callbacks.Remove(rhs);
		public void Call(T value)
		{
			foreach (Action<T> callback in _callbacks.ToArray())
			{
				callback(value);
			}
		}
	}

	public static class TMPro_EventManager
	{
		public static readonly FastAction<UnityEngine.Object> TEXT_CHANGED_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object, UnityEngine.Object> MATERIAL_PROPERTY_EVENT = new FastAction<UnityEngine.Object, UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> FONT_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> SPRITE_ASSET_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> TEXTMESHPRO_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object, Material> DRAG_AND_DROP_MATERIAL_EVENT = new FastAction<UnityEngine.Object, Material>();
		public static readonly FastAction<UnityEngine.Object> TEXT_STYLE_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> TMP_SETTINGS_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> FONT_ASSET_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<UnityEngine.Object> TEXT_OBJECT_PROPERTY_EVENT = new FastAction<UnityEngine.Object>();
		public static readonly FastAction<float> COMPUTE_DT_EVENT = new FastAction<float>();
		public static void Clear()
		{
			TEXT_CHANGED_EVENT.Call(null!);
		}
	}

	public class FastAction<T1, T2>
	{
		private readonly List<Action<T1, T2>> _callbacks = new List<Action<T1, T2>>();
		public void Add(Action<T1, T2> rhs)
		{
			if (!_callbacks.Contains(rhs))
			{
				_callbacks.Add(rhs);
			}
		}
		public void Remove(Action<T1, T2> rhs) => _callbacks.Remove(rhs);
		public void Call(T1 a, T2 b)
		{
			foreach (Action<T1, T2> callback in _callbacks.ToArray())
			{
				callback(a, b);
			}
		}
	}

	public static class TMP_TextUtilities
	{
		public static bool IsIntersectingRectTransform(RectTransform rectTransform, Vector3 position, Camera? camera) => false;
		public static int FindIntersectingCharacter(TMP_Text text, Vector3 position, Camera? camera, bool visibleOnly) => -1;
		public static int FindNearestCharacterOnLine(TMP_Text text, Vector3 position, int line, Camera? camera, bool visibleOnly) => -1;
		public static int FindIntersectingWord(TMP_Text text, Vector3 position, Camera? camera) => -1;
		public static int FindIntersectingLine(TMP_Text text, Vector3 position, Camera? camera) => -1;
		public static int FindIntersectingLink(TMP_Text text, Vector3 position, Camera? camera) => -1;
		public static bool IsPointInsideRectangle(Rect rect, Vector2 point) => false;
		public static int GetSimpleHashCode(string text) => text != null ? text.GetHashCode() : 0;
		public static uint GetSimpleHashCodeLowercase(string text) => 0;
	}
}
