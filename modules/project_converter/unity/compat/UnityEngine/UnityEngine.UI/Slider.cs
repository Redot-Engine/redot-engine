using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Slider : Selectable
	{
		private float _value = 0f;

		public float minValue { get; set; } = 0f;
		public float maxValue { get; set; } = 1f;
		public bool wholeNumbers { get; set; } = true;
		public Direction direction { get; set; } = Direction.LeftToRight;
		public SliderEvent onValueChanged = new SliderEvent();
		public RectTransform? fillRect { get; set; }
		public RectTransform? handleRect { get; set; }
		public Graphic? fillContainer { get; set; }
		public float normalizedValue
		{
			get => maxValue > minValue ? (_value - minValue) / (maxValue - minValue) : 0f;
			set => this.value = minValue + (maxValue - minValue) * Mathf.Clamp01(value);
		}

		public float value
		{
			get => _value;
			set
			{
				float clamped = Mathf.Clamp(value, minValue, maxValue);
				if (wholeNumbers)
				{
					clamped = Mathf.Round(clamped);
				}
				if (!Mathf.Approximately(_value, clamped))
				{
					_value = clamped;
					onValueChanged.Invoke(_value);
				}
			}
		}

		protected virtual void Set(float input, bool sendCallback = true)
		{
			float clamped = Mathf.Clamp(input, minValue, maxValue);
			if (wholeNumbers)
			{
				clamped = Mathf.Round(clamped);
			}
			if (_value != clamped)
			{
				_value = clamped;
				if (sendCallback)
				{
					onValueChanged.Invoke(_value);
				}
			}
		}

		public void SetValueWithoutNotify(float input)
		{
			Set(input, false);
		}

		public void SetDirection(Direction direction, bool includeRectLayouts)
		{
			this.direction = direction;
		}

		public enum Direction
		{
			LeftToRight = 0,
			RightToLeft = 1,
			BottomToTop = 2,
			TopToBottom = 3
		}

		[System.Serializable]
		public class SliderEvent : UnityEvent<float>
		{
		}
	}
}
