using UnityEngine.Events;

namespace UnityEngine.UI
{
	public partial class Toggle : Selectable
	{
		private bool _isOn = false;

		public ToggleEvent onValueChanged = new ToggleEvent();
		public Graphic? graphic { get; set; }
		public ToggleGroup? group { get; set; }
		public ToggleTransition toggleTransition { get; set; } = ToggleTransition.Fade;

		public bool isOn
		{
			get => _isOn;
			set
			{
				if (_isOn != value)
				{
					_isOn = value;
					onValueChanged.Invoke(value);
				}
			}
		}

		public void SetIsOnWithoutNotify(bool value)
		{
			_isOn = value;
		}

		public void SetIsOnWithoutNotify(bool value, bool dummy)
		{
			_isOn = value;
		}

		public enum ToggleTransition
		{
			None = 0,
			Fade = 1
		}

		[System.Serializable]
		public class ToggleEvent : UnityEvent<bool>
		{
		}
	}

	public partial class ToggleGroup : ComponentBase
	{
		public bool allowSwitchOff { get; set; } = false;
		public void RegisterToggle(Toggle toggle) { }
		public void UnregisterToggle(Toggle toggle) { }
		public void NotifyToggleOn(Toggle toggle, bool sendCallback = true) { }
		public bool AnyTogglesOn() => false;
		public Toggle[] ActiveToggles() => new Toggle[0];
		public Toggle[] GetToggles() => new Toggle[0];
		public void SetAllTogglesOff(bool sendCallback = true) { }
	}
}
