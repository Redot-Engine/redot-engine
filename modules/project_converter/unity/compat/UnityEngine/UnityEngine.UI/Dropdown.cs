using System;
using System.Collections.Generic;
using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Dropdown : Selectable
	{
		private int _value = 0;

		public List<OptionData> options = new List<OptionData>();
		public DropdownEvent onValueChanged = new DropdownEvent();
		public Text? captionText { get; set; }
		public Image? captionImage { get; set; }
		public Text? itemText { get; set; }
		public Image? itemImage { get; set; }
		public RectTransform? template { get; set; }
		public float alphaFadeSpeed { get; set; } = 0.15f;
		public bool IsExpanded => false;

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

		[Serializable]
		public class DropdownEvent : UnityEvent<int>
		{
		}
	}
}
