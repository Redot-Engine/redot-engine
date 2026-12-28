using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class InputField : Selectable
	{
		private string _text = "";
		private bool _isFocused = false;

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
				}
			}
		}

		public OnChangeEvent onValueChanged = new OnChangeEvent();
		public SubmitEvent onEndEdit = new SubmitEvent();
		public SubmitEvent onSubmit = new SubmitEvent();
		public OnValidateInput? onValidateInput;
		public Text? textComponent { get; set; }
		public Graphic? placeholder { get; set; }
		public ContentType contentType { get; set; } = ContentType.Standard;
		public InputType inputType { get; set; } = InputType.Standard;
		public LineType lineType { get; set; } = LineType.SingleLine;
		public CharacterValidation characterValidation { get; set; } = CharacterValidation.None;
		public int characterLimit { get; set; } = 0;
		public int characterValidation2 { get; set; } = 0;
		public bool readOnly { get; set; } = false;
		public bool isFocused => _isFocused;
		public int caretPosition { get; set; } = 0;
		public int caretWidth { get; set; } = 1;
		public Color selectionColor { get; set; } = new Color(0.658f, 0.807f, 1f, 0.5f);
		public Color caretColor { get; set; } = Color.black;
		public bool customCaretColor { get; set; } = false;
		public bool shouldHideMobileInput { get; set; } = true;
		public bool shouldHideSoftKeyboard { get; set; } = false;
		public int caretBlinkRate { get; set; } = 0;
		public float caretBlinkRate2 { get; set; } = 0f;
		public bool multiLine => lineType == LineType.MultiLineNewline || lineType == LineType.MultiLineSubmit;
		public int selectionAnchorPosition { get; set; } = 0;
		public int selectionFocusPosition { get; set; } = 0;
		public bool isReadOnly => readOnly;

		public delegate char OnValidateInput(string text, int charIndex, char addedChar);

		public void ActivateInputField()
		{
			_isFocused = true;
		}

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
			if (textComponent != null)
			{
				textComponent.text = _text;
			}
		}

		public void MoveTextEnd(bool shift) { }
		public void MoveTextStart(bool shift) { }
		public void ForceLabelUpdate() { }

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
			EmailAddress = 6
		}

		[System.Serializable]
		public class OnChangeEvent : UnityEvent<string>
		{
		}

		[System.Serializable]
		public class SubmitEvent : UnityEvent<string>
		{
		}
	}
}
