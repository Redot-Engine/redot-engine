using Godot;


namespace UnityEngine
{
	public static class Time
	{
		public static float time { get; internal set; }
		public static double timeAsDouble => time;
		public static float unscaledTime { get; internal set; }
		public static double unscaledTimeAsDouble => unscaledTime;
		public static float unscaledDeltaTime = 0.0f;
		public static float realtimeSinceStartup { get { return Godot.Time.GetTicksMsec() / 1000.0f; } }
		public static double realtimeSinceStartupAsDouble => Godot.Time.GetTicksMsec() / 1000.0;
		public static int captureFramerate { get; set; } = 0;
		public static float smoothDeltaTime => deltaTime;
		public static float maximumDeltaTime { get; set; } = 0.3333333f;
		public static float captureDeltaTime { get; set; } = 1f;
		public static float timeSinceLevelLoad => time;
		public static float fixedTime => time;
		public static int sleepTimeout { get; set; } = -1;
		public static int targetFrameRate { get; set; } = -1;
		public static int renderedFrameCount => frameCount;
		public static float fixedUnscaledDeltaTime => fixedDeltaTime;
		public static float fixedUnscaledTime => time;
		public static double fixedTimeAsDouble => fixedDeltaTime;
		public static float timeScale { get { return (float)Engine.TimeScale; } set { Engine.TimeScale = value; } }
		public static int frameCount { get { return Engine.GetFramesDrawn(); } }
		public static float deltaTime = 0.0f;
		public static float fixedDeltaTime = 0.0f;
	}
}