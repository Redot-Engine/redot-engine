using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Events;
using UnityEngine.UI;

namespace TMPro
{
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
		public string name { get; set; } = "";
		public bool isMultiAtlasTexturesEnabled { get; set; } = true;

		public TMP_FontAsset() { }
		public TMP_FontAsset(string name)
		{
			this.name = name;
		}

		public static TMP_FontAsset? CreateFontAsset(Font font) => new TMP_FontAsset(font?.name ?? "");
		public static TMP_FontAsset? CreateFontAsset(string fontPath) => new TMP_FontAsset();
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

		public void SetText(string text)
		{
			this.text = text;
		}

		public void SetText(string text, bool syncTextInputBox)
		{
			this.text = text;
		}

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
		public void SetAllDirty()
		{
			base.SetAllDirty();
			SyncGodotText();
		}

		public void SetVerticesDirty()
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
		public bool autoSizeTextContainer { get; set; } = false;
		public Vector2 GetPreferredValues()
		{
			return new Vector2(preferredWidth, preferredHeight);
		}
		public Vector2 GetPreferredValues(float width, float height)
		{
			return new Vector2(preferredWidth, preferredHeight);
		}
		public Vector2 GetPreferredValues(string text)
		{
			return new Vector2(preferredWidth, preferredHeight);
		}
	}

	public partial class TextMeshPro : TMP_Text
	{
		public bool isOverlayEnabled { get; set; } = false;
		public bool autoSizeTextContainer { get; set; } = false;
		public TextContainer? textContainer { get; set; }
		public Vector2 GetPreferredValues() => new Vector2(preferredWidth, preferredHeight);
	}

	public class TextContainer : Component
	{
		public Vector2 margin { get; set; } = Vector2.zero;
		public bool enableAutoSizing { get; set; } = false;
		public float width { get; set; } = 0f;
		public float height { get; set; } = 0f;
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

	public partial class TMP_SpriteAnimator : MonoBehaviour
	{
		public void StopAllAnimations() { }
	}

	public class TMP_TextInfo
	{
		public int characterCount;
		public int lineCount;
		public int wordCount;
	}

	public static class TMP_TextUtilities
	{
		public static bool IsIntersectingRectTransform(RectTransform rectTransform, Vector3 position, Camera? camera) => false;
		public static int FindIntersectingCharacter(TMP_Text text, Vector3 position, Camera? camera, bool visibleOnly) => -1;
		public static int FindIntersectingLink(TMP_Text text, Vector3 position, Camera? camera) => -1;
		public static bool IsPointInsideRectangle(Rect rect, Vector2 point) => false;
	}
}
