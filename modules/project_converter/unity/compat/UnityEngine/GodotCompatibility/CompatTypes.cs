using System;

namespace UnityEngine
{
	/// <summary>
	/// Identifies compatibility-layer wrapper components and decides whether a
	/// given Godot scene node can logically host them. Converted Unity scripts
	/// can then call GetComponent/FindObjectsOfType on the same node structures
	/// the importer produces.
	/// </summary>
	internal static class CompatTypes
	{
		public static bool IsCompatWrapper(Type type)
		{
			string? ns = type.Namespace;
			if (ns == null)
			{
				return false;
			}
			return ns == "UnityEngine" || ns.StartsWith("UnityEngine.", StringComparison.Ordinal)
				|| ns == "TMPro" || ns.StartsWith("TMPro.", StringComparison.Ordinal);
		}

		public static bool NodeSupportsWrapper(Type type, Godot.Node? node)
		{
			if (node == null)
			{
				return false;
			}
			if (type == typeof(AudioSource))
			{
				return HasSelfOrChild<Godot.AudioStreamPlayer>(node) || HasSelfOrChild<Godot.AudioStreamPlayer3D>(node);
			}
			if (type == typeof(Animator))
			{
				return HasSelfOrChild<Godot.AnimationPlayer>(node);
			}
			if (type == typeof(SpriteRenderer))
			{
				return node is Godot.Sprite3D || HasChild<Godot.Sprite3D>(node);
			}
			if (type == typeof(UnityEngine.Canvas) || type == typeof(UnityEngine.UI.CanvasScaler)
				|| type == typeof(UnityEngine.UI.GraphicRaycaster) || type == typeof(UnityEngine.CanvasGroup))
			{
				return node is Godot.CanvasLayer || node is Godot.Control;
			}
			if (type == typeof(UnityEngine.UI.Button) || type == typeof(UnityEngine.UI.Toggle)
				|| type == typeof(TMPro.TMP_Dropdown) || type == typeof(TMPro.TMP_InputField))
			{
				return node is Godot.BaseButton || node is Godot.OptionButton || node is Godot.LineEdit;
			}
			if (type == typeof(UnityEngine.UI.Slider) || type == typeof(UnityEngine.UI.Scrollbar))
			{
				return node is Godot.Range;
			}
			if (type == typeof(UnityEngine.UI.Dropdown))
			{
				return node is Godot.OptionButton;
			}
			if (type == typeof(UnityEngine.UI.InputField))
			{
				return node is Godot.LineEdit;
			}
			if (type == typeof(UnityEngine.UI.ScrollRect))
			{
				return node is Godot.ScrollContainer || node is Godot.Control;
			}
			if (type == typeof(TMPro.TextMeshProUGUI) || type == typeof(TMPro.TextMeshPro))
			{
				return node is Godot.Label || node is Godot.Control;
			}
			if (typeof(UnityEngine.UI.Graphic).IsAssignableFrom(type)
				|| typeof(UnityEngine.UI.Selectable).IsAssignableFrom(type)
				|| type == typeof(UnityEngine.UI.ToggleGroup)
				|| type == typeof(TMPro.TMP_Text))
			{
				return node is Godot.Control;
			}
			// Unknown wrapper type: allow on any Node so user scripts can use
			// components that are not tied to a specific Godot node type.
			return node is Godot.Node;
		}

		private static bool HasSelfOrChild<T>(Godot.Node node) where T : Godot.Node
		{
			return node is T || HasChild<T>(node);
		}

		private static bool HasChild<T>(Godot.Node node) where T : Godot.Node
		{
			foreach (Godot.Node child in node.GetChildren())
			{
				if (child is T)
				{
					return true;
				}
				if (HasChild<T>(child))
				{
					return true;
				}
			}
			return false;
		}
	}
}
