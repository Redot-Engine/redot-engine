using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Scrollbar : Selectable
	{
		private float _value = 0f;

		public float value
		{
			get => _value;
			set
			{
				float clamped = Mathf.Clamp01(value);
				if (!Mathf.Approximately(_value, clamped))
				{
					_value = clamped;
					onValueChanged.Invoke(_value);
				}
			}
		}

		public float size { get; set; } = 0.2f;
		public int numberOfSteps { get; set; } = 0;
		public Direction direction { get; set; } = Direction.LeftToRight;
		public RectTransform? handleRect { get; set; }
		public ScrollEvent onValueChanged = new ScrollEvent();

		public void SetValueWithoutNotify(float input)
		{
			_value = Mathf.Clamp01(input);
		}

		public enum Direction
		{
			LeftToRight = 0,
			RightToLeft = 1,
			BottomToTop = 2,
			TopToBottom = 3
		}

		[System.Serializable]
		public class ScrollEvent : UnityEvent<float>
		{
		}
	}
}
