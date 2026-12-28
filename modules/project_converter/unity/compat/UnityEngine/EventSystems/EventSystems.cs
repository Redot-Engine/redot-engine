using System;
using System.Collections.Generic;

namespace UnityEngine.EventSystems
{
	public abstract class AbstractEventData
	{
		protected bool m_Used;
		public virtual void Reset() { m_Used = false; }
		public virtual void Use() { m_Used = true; }
		public virtual bool used => m_Used;
	}

	public class BaseEventData : AbstractEventData
	{
		public BaseEventData(EventSystem? eventSystem)
		{
			currentInputModule = null;
			selectedObject = null;
		}

		public BaseInputModule? currentInputModule { get; set; }
		public GameObject? selectedObject { get; set; }
	}

	public class PointerEventData : BaseEventData
	{
		public enum InputButton
		{
			Left = 0,
			Right = 1,
			Middle = 2
		}

		public PointerEventData(EventSystem? eventSystem) : base(eventSystem) { }

		public GameObject? pointerEnter { get; set; }
		public GameObject? lastPress { get; set; }
		public GameObject? pointerDrag { get; set; }
		public GameObject? pointerPress { get; set; }
		public GameObject? pointerClick { get; set; }
		public GameObject? rawPointerPress { get; set; }
		public GameObject? pointerCurrentRaycastObject { get; set; }
		public RaycastResult pointerCurrentRaycast { get; set; }
		public RaycastResult pointerPressRaycast { get; set; }
		public List<GameObject> hovered = new List<GameObject>();
		public int pointerId { get; set; } = -1;
		public Vector2 position { get; set; }
		public Vector2 delta { get; set; }
		public Vector2 pressPosition { get; set; }
		public Vector2 scrollDelta { get; set; }
		public float clickTime { get; set; }
		public int clickCount { get; set; }
		public bool eligibleForClick { get; set; }
		public bool dragging { get; set; }
		public bool useDragThreshold { get; set; } = true;
		public InputButton button { get; set; } = InputButton.Left;
		public Camera? enterEventCamera => null;
		public Camera? pressEventCamera => null;
		public bool IsPointerMoving() => false;
		public bool IsScrolling() => false;
	}

	public class AxisEventData : BaseEventData
	{
		public AxisEventData(EventSystem? eventSystem) : base(eventSystem) { }
		public Vector2 moveVector { get; set; }
		public MoveDirection moveDir { get; set; }
	}

	public enum MoveDirection
	{
		Left = 0,
		Up = 1,
		Right = 2,
		Down = 3,
		None = 4
	}

	public struct RaycastResult
	{
		public GameObject? gameObject;
		public BaseRaycaster? module;
		public float distance;
		public float index;
		public int depth;
		public int sortingLayer;
		public int sortingOrder;
		public Vector3 worldPosition;
		public Vector3 worldNormal;
		public Vector2 screenPosition;
		public bool isValid => gameObject != null;
		public void Clear() { gameObject = null; }
	}

	public abstract partial class UIBehaviour : MonoBehaviour
	{
		protected virtual void Awake() { }
		protected virtual void OnEnable() { }
		protected virtual void Start() { }
		protected virtual void OnDisable() { }
		protected virtual void OnDestroy() { }
		public virtual bool IsActive() => true;
		protected virtual void OnRectTransformDimensionsChange() { }
		protected virtual void OnBeforeTransformParentChanged() { }
		protected virtual void OnTransformParentChanged() { }
		protected virtual void OnDidApplyAnimationProperties() { }
		protected virtual void OnCanvasGroupChanged() { }
		protected virtual void OnCanvasHierarchyChanged() { }
		public bool IsDestroyed() => false;
	}

	public abstract partial class BaseRaycaster : UIBehaviour
	{
		public abstract Camera? eventCamera { get; }
		public virtual int sortOrderPriority => 0;
		public virtual int renderOrderPriority => 0;
		public abstract void Raycast(PointerEventData eventData, List<RaycastResult> resultAppendList);
	}

	public abstract partial class BaseInputModule : UIBehaviour
	{
		public EventSystem? eventSystem { get; set; }
		public abstract void Process();
		public virtual bool IsPointerOverGameObject(int pointerId) => false;
		public virtual bool ShouldActivateModule() => true;
		public virtual void ActivateModule() { }
		public virtual void DeactivateModule() { }
		public virtual void UpdateModule() { }
		public virtual bool IsModuleSupported() => true;
	}

	public partial class EventSystem : UIBehaviour
	{
		private GameObject? _currentSelected;

		public static EventSystem? current { get; set; }
		public bool sendNavigationEvents { get; set; } = true;
		public int pixelDragThreshold { get; set; } = 10;
		public BaseInputModule? currentInputModule { get; set; }
		public GameObject? firstSelectedGameObject { get; set; }
		public GameObject? currentSelectedGameObject => _currentSelected;
		public bool alreadySelecting => false;

		public void SetSelectedGameObject(GameObject? selected)
		{
			SetSelectedGameObject(selected, null);
		}

		public void SetSelectedGameObject(GameObject? selected, BaseEventData? pointer)
		{
			_currentSelected = selected;
		}

		public bool IsPointerOverGameObject() => false;
		public bool IsPointerOverGameObject(int pointerId) => false;

		public void RaycastAll(PointerEventData eventData, List<RaycastResult> raycastResults)
		{
			raycastResults.Clear();
		}

		public void UpdateModules() { }
	}

	public static class ExecuteEvents
	{
		public delegate void EventFunction<T1>(T1 handler, BaseEventData eventData);

		public static T? ValidateEventData<T>(BaseEventData data) where T : class
		{
			return data as T;
		}

		public static bool Execute<T>(GameObject target, BaseEventData eventData, EventFunction<T> functor) where T : class
		{
			return false;
		}

		public static GameObject? ExecuteHierarchy<T>(GameObject root, BaseEventData eventData, EventFunction<T> callbackFunction) where T : class
		{
			return null;
		}

		public static GameObject? GetEventHandler<T>(GameObject root)
		{
			return root;
		}

		public static bool CanHandleEvent<T>(GameObject go) => false;

		public static EventFunction<IPointerClickHandler> pointerClickHandler = (handler, data) => handler.OnPointerClick((PointerEventData)data);
		public static EventFunction<IPointerDownHandler> pointerDownHandler = (handler, data) => handler.OnPointerDown((PointerEventData)data);
		public static EventFunction<IPointerUpHandler> pointerUpHandler = (handler, data) => handler.OnPointerUp((PointerEventData)data);
		public static EventFunction<IPointerEnterHandler> pointerEnterHandler = (handler, data) => handler.OnPointerEnter((PointerEventData)data);
		public static EventFunction<IPointerExitHandler> pointerExitHandler = (handler, data) => handler.OnPointerExit((PointerEventData)data);
		public static EventFunction<IBeginDragHandler> beginDragHandler = (handler, data) => handler.OnBeginDrag((PointerEventData)data);
		public static EventFunction<IDragHandler> dragHandler = (handler, data) => handler.OnDrag((PointerEventData)data);
		public static EventFunction<IEndDragHandler> endDragHandler = (handler, data) => handler.OnEndDrag((PointerEventData)data);
		public static EventFunction<IDropHandler> dropHandler = (handler, data) => handler.OnDrop((PointerEventData)data);
		public static EventFunction<IScrollHandler> scrollHandler = (handler, data) => handler.OnScroll((PointerEventData)data);
		public static EventFunction<ISelectHandler> selectHandler = (handler, data) => handler.OnSelect((BaseEventData)data);
		public static EventFunction<IDeselectHandler> deselectHandler = (handler, data) => handler.OnDeselect((BaseEventData)data);
		public static EventFunction<ISubmitHandler> submitHandler = (handler, data) => handler.OnSubmit((BaseEventData)data);
		public static EventFunction<ICancelHandler> cancelHandler = (handler, data) => handler.OnCancel((BaseEventData)data);
		public static EventFunction<IUpdateSelectedHandler> updateSelectedHandler = (handler, data) => handler.OnUpdateSelected((BaseEventData)data);
		public static EventFunction<IInitializePotentialDragHandler> initializePotentialDrag = (handler, data) => handler.OnInitializePotentialDrag((PointerEventData)data);
		public static EventFunction<IMoveHandler> moveHandler = (handler, data) => handler.OnMove((AxisEventData)data);
	}

	public interface IEventSystemHandler { }
	public interface IPointerEnterHandler : IEventSystemHandler { void OnPointerEnter(PointerEventData eventData); }
	public interface IPointerExitHandler : IEventSystemHandler { void OnPointerExit(PointerEventData eventData); }
	public interface IPointerDownHandler : IEventSystemHandler { void OnPointerDown(PointerEventData eventData); }
	public interface IPointerUpHandler : IEventSystemHandler { void OnPointerUp(PointerEventData eventData); }
	public interface IPointerClickHandler : IEventSystemHandler { void OnPointerClick(PointerEventData eventData); }
	public interface IBeginDragHandler : IEventSystemHandler { void OnBeginDrag(PointerEventData eventData); }
	public interface IInitializePotentialDragHandler : IEventSystemHandler { void OnInitializePotentialDrag(PointerEventData eventData); }
	public interface IDragHandler : IEventSystemHandler { void OnDrag(PointerEventData eventData); }
	public interface IEndDragHandler : IEventSystemHandler { void OnEndDrag(PointerEventData eventData); }
	public interface IDropHandler : IEventSystemHandler { void OnDrop(PointerEventData eventData); }
	public interface IScrollHandler : IEventSystemHandler { void OnScroll(PointerEventData eventData); }
	public interface IUpdateSelectedHandler : IEventSystemHandler { void OnUpdateSelected(BaseEventData eventData); }
	public interface ISelectHandler : IEventSystemHandler { void OnSelect(BaseEventData eventData); }
	public interface IDeselectHandler : IEventSystemHandler { void OnDeselect(BaseEventData eventData); }
	public interface IMoveHandler : IEventSystemHandler { void OnMove(AxisEventData eventData); }
	public interface ISubmitHandler : IEventSystemHandler { void OnSubmit(BaseEventData eventData); }
	public interface ICancelHandler : IEventSystemHandler { void OnCancel(BaseEventData eventData); }

	public partial class EventTrigger : MonoBehaviour
	{
		[Serializable]
		public class TriggerEvent : UnityEngine.Events.UnityEvent<BaseEventData> { }

		[Serializable]
		public class Entry
		{
			public EventTriggerType eventID = EventTriggerType.PointerClick;
			public TriggerEvent callback = new TriggerEvent();
		}

		public List<Entry> triggers = new List<Entry>();

		public void OnPointerEnter(PointerEventData eventData) { }
		public void OnPointerExit(PointerEventData eventData) { }
		public void OnPointerDown(PointerEventData eventData) { }
		public void OnPointerUp(PointerEventData eventData) { }
		public void OnPointerClick(PointerEventData eventData) { }
		public void OnDrag(PointerEventData eventData) { }
		public void OnDrop(PointerEventData eventData) { }
		public void OnScroll(PointerEventData eventData) { }
		public void OnSelect(BaseEventData eventData) { }
		public void OnDeselect(BaseEventData eventData) { }
		public void OnSubmit(BaseEventData eventData) { }
	}

	public enum EventTriggerType
	{
		PointerEnter = 0,
		PointerExit = 1,
		PointerDown = 2,
		PointerUp = 3,
		PointerClick = 4,
		Drag = 5,
		Drop = 6,
		Scroll = 7,
		UpdateSelected = 8,
		Select = 9,
		Deselect = 10,
		InitializePotentialDrag = 11,
		BeginDrag = 12,
		EndDrag = 13,
		Submit = 14,
		Cancel = 15
	}
}
