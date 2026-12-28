using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Button : Selectable
	{
		public ButtonClickedEvent onClick = new ButtonClickedEvent();
		public bool OnSubmit() => false;

		[System.Serializable]
		public class ButtonClickedEvent : UnityEvent
		{
		}
	}
}
