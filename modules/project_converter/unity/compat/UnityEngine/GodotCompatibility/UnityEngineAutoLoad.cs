using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Autoload that drives global Unity timing (Time.time / Time.deltaTime)
	/// for converted projects. Register it as "UnityEngineAutoLoad" in
	/// project.godot, or rely on the static Instance accessor which creates the
	/// node lazily.
	/// </summary>
	public partial class UnityEngineAutoLoad : Node
	{
		private static UnityEngineAutoLoad? _instance;

		public static UnityEngineAutoLoad? Instance
		{
			get
			{
				if (_instance == null || !GodotObject.IsInstanceValid(_instance))
				{
					_instance = new UnityEngineAutoLoad();
					Engine.GetMainLoop()?.CallDeferred(Node.MethodName.AddChild, _instance);
				}
				return _instance;
			}
		}

		public UnityEngineAutoLoad()
		{
			_instance = this;
		}

		public override void _Ready()
		{
			// Keep this node alive across scene changes like Unity's DontDestroyOnLoad.
			// (No-op when loaded through autoload; kept simple for standalone use.)
		}

		public override void _Process(double delta)
		{
			Time.time += (float)delta;
			Time.deltaTime = (float)delta;
			Time.unscaledTime += (float)delta;
			Time.unscaledDeltaTime = (float)delta;
		}

		public override void _PhysicsProcess(double delta)
		{
			Time.fixedDeltaTime = (float)delta;
		}

		public void Quit()
		{
			GetTree()?.Quit();
		}
	}
}
