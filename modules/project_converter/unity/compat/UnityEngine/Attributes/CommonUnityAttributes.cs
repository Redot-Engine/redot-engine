using System;

namespace UnityEngine
{
	/// <summary>Makes a script execute in edit mode as well as play mode.</summary>
	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class ExecuteAlways : Attribute { }

	/// <summary>Makes a script execute in edit mode as well as play mode.</summary>
	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class ExecuteInEditMode : Attribute { }

	/// <summary>Sets the script execution order for a MonoBehaviour.</summary>
	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class DefaultExecutionOrder : Attribute
	{
		public int order { get; }

		public DefaultExecutionOrder(int order)
		{
			this.order = order;
		}
	}

	[AttributeUsage(AttributeTargets.Class)]
	public sealed class HelpURLAttribute : Attribute
	{
		public string URL { get; }

		public HelpURLAttribute(string url)
		{
			URL = url;
		}
	}

	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class SelectionBaseAttribute : Attribute { }

	[AttributeUsage(AttributeTargets.Class, Inherited = false)]
	public sealed class PreferBinarySerialization : Attribute { }

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class ImageEffectAllowedInSceneView : Attribute { }

	public enum RuntimeInitializeLoadType
	{
		AfterSceneLoad = 0,
		BeforeSceneLoad = 1,
		AfterAssembliesLoaded = 2,
		BeforeSplashScreen = 3,
		SubsystemRegistration = 4
	}

	[AttributeUsage(AttributeTargets.Method)]
	public sealed class RuntimeInitializeOnLoadMethodAttribute : Attribute
	{
		public RuntimeInitializeLoadType loadType { get; }

		public RuntimeInitializeOnLoadMethodAttribute() : this(RuntimeInitializeLoadType.AfterSceneLoad) { }

		public RuntimeInitializeOnLoadMethodAttribute(RuntimeInitializeLoadType loadType)
		{
			this.loadType = loadType;
		}
	}
}
