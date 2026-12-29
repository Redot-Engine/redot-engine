using System;
using Godot;

namespace UnityEngine
{
	public static class Debug
	{
		const string nullString = "Null";

		public static bool isDebugBuild { get { return OS.IsDebugBuild(); } }

		// ---- Log ----
		public static void Log(object? obj)
		{
			GD.Print(obj?.ToString() ?? nullString);
		}

		public static void Log(object? obj, object? context)
		{
			GD.Print(obj?.ToString() ?? nullString);
		}

		public static void LogFormat(string format, params object?[] args)
		{
			GD.Print(string.Format(format, args));
		}

		public static void LogFormat(object? context, string format, params object?[] args)
		{
			GD.Print(string.Format(format, args));
		}

		// ---- Warning ----
		public static void LogWarning(object? obj)
		{
			GD.Print("WARNING: " + (obj?.ToString() ?? nullString));
		}

		public static void LogWarning(object? obj, object? context)
		{
			GD.Print("WARNING: " + (obj?.ToString() ?? nullString));
		}

		public static void LogWarningFormat(string format, params object?[] args)
		{
			GD.Print("WARNING: " + string.Format(format, args));
		}

		public static void LogWarningFormat(object? context, string format, params object?[] args)
		{
			GD.Print("WARNING: " + string.Format(format, args));
		}

		// ---- Error ----
		public static void LogError(object? obj)
		{
			GD.PrintErr(obj?.ToString() ?? nullString);
		}

		public static void LogError(object? obj, object? context)
		{
			GD.PrintErr(obj?.ToString() ?? nullString);
		}

		public static void LogErrorFormat(string format, params object?[] args)
		{
			GD.PrintErr(string.Format(format, args));
		}

		public static void LogErrorFormat(object? context, string format, params object?[] args)
		{
			GD.PrintErr(string.Format(format, args));
		}

		// ---- Exception ----
		public static void LogException(Exception exception)
		{
			GD.PrintErr($"Exception: {exception.Message}\n{exception.StackTrace}");
		}

		public static void LogException(Exception exception, object? context)
		{
			GD.PrintErr($"Exception: {exception.Message}\n{exception.StackTrace}");
		}

		// ---- Drawing ----
		public static void DrawLine(Vector3 start, Vector3 end) { }
		public static void DrawLine(Vector3 start, Vector3 end, Color color) { }
		public static void DrawLine(Vector3 start, Vector3 end, Color color, float duration) { }
		public static void DrawLine(Vector3 start, Vector3 end, Color color, float duration, bool depthTest) { }
		public static void DrawRay(Vector3 start, Vector3 dir) { }
		public static void DrawRay(Vector3 start, Vector3 dir, Color color) { }
		public static void DrawRay(Vector3 start, Vector3 dir, Color color, float duration) { }
		public static void DrawRay(Vector3 start, Vector3 dir, Color color, float duration, bool depthTest) { }

		// ---- Assert ----
		public static void Assert(bool condition)
		{
			if (!condition) GD.PrintErr("Assertion failed!");
		}

		public static void Assert(bool condition, string? message)
		{
			if (!condition) GD.PrintErr("Assertion failed: " + (message ?? ""));
		}

		public static void Assert(bool condition, object? message)
		{
			if (!condition) GD.PrintErr("Assertion failed: " + (message?.ToString() ?? ""));
		}

		public static void AssertFormat(bool condition, string format, params object?[] args)
		{
			if (!condition) GD.PrintErr("Assertion failed: " + string.Format(format, args));
		}
	}
}