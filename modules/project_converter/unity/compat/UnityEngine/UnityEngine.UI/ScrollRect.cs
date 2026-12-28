using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class ScrollRect : MonoBehaviour
	{
		public RectTransform? content { get; set; }
		public RectTransform? viewport { get; set; }
		public bool horizontal { get; set; } = true;
		public bool vertical { get; set; } = true;
		public MovementType movementType { get; set; } = MovementType.Elastic;
		public float elasticity { get; set; } = 0.1f;
		public bool inertia { get; set; } = true;
		public float decelerationRate { get; set; } = 0.135f;
		public float scrollSensitivity { get; set; } = 1f;
		public Scrollbar? horizontalScrollbar { get; set; }
		public Scrollbar? verticalScrollbar { get; set; }
		public float horizontalScrollbarSpacing { get; set; } = 0f;
		public float verticalScrollbarSpacing { get; set; } = 0f;
		public ScrollbarVisibility horizontalScrollbarVisibility { get; set; } = ScrollbarVisibility.AutoHide;
		public ScrollbarVisibility verticalScrollbarVisibility { get; set; } = ScrollbarVisibility.AutoHide;
		public RectTransform? viewRect => viewport;
		public Vector2 velocity { get; set; } = Vector2.zero;
		public Vector2 normalizedPosition { get; set; } = new Vector2(0f, 1f);

		public float horizontalNormalizedPosition
		{
			get => normalizedPosition.x;
			set => normalizedPosition = new Vector2(Mathf.Clamp01(value), normalizedPosition.y);
		}

		public float verticalNormalizedPosition
		{
			get => normalizedPosition.y;
			set => normalizedPosition = new Vector2(normalizedPosition.x, Mathf.Clamp01(value));
		}

		public ScrollRectEvent onValueChanged = new ScrollRectEvent();

		public void StopMovement() { }
		public void SetNormalizedPosition(float value, int axis)
		{
			if (axis == 0)
			{
				horizontalNormalizedPosition = value;
			}
			else
			{
				verticalNormalizedPosition = value;
			}
			onValueChanged.Invoke(normalizedPosition);
		}
		public void Rebuild(CanvasUpdate executing) { }
		public void LayoutComplete() { }
		public void GraphicUpdateComplete() { }

		public enum MovementType
		{
			Unrestricted = 0,
			Elastic = 1,
			Clamped = 2
		}

		public enum ScrollbarVisibility
		{
			Permanent = 0,
			AutoHide = 1,
			AutoHideAndExpandViewport = 2
		}

		[System.Serializable]
		public class ScrollRectEvent : UnityEvent<Vector2>
		{
		}
	}

	public enum CanvasUpdate
	{
		Prelayout = 0,
		Layout = 1,
		PostLayout = 2,
		PreRender = 3,
		LatePreRender = 4,
		MaxUpdateValue = 5
	}
}
