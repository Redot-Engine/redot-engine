using System;

namespace UnityEngine
{
	/// <summary>Layout option passed to GUILayout controls (stub).</summary>
	public class GUILayoutOption
	{
		internal GUILayoutOption() { }
	}

	public static class GUILayout
	{
		public static GUILayoutOption Width(float width) => new GUILayoutOption();
		public static GUILayoutOption Height(float height) => new GUILayoutOption();
		public static GUILayoutOption MinWidth(float minWidth) => new GUILayoutOption();
		public static GUILayoutOption MaxWidth(float maxWidth) => new GUILayoutOption();
		public static GUILayoutOption MinHeight(float minHeight) => new GUILayoutOption();
		public static GUILayoutOption MaxHeight(float maxHeight) => new GUILayoutOption();
		public static GUILayoutOption ExpandWidth(bool expand) => new GUILayoutOption();
		public static GUILayoutOption ExpandHeight(bool expand) => new GUILayoutOption();

		public static void BeginArea(Rect screenRect) { }
		public static void BeginArea(Rect screenRect, string? text) { }
		public static void BeginArea(Rect screenRect, Texture? image) { }
		public static void BeginArea(Rect screenRect, GUIStyle? style) { }
		public static void BeginArea(Rect screenRect, GUIContent? content, GUIStyle? style) { }
		public static void EndArea() { }

		public static void BeginHorizontal(params GUILayoutOption[] options) { }
		public static void BeginHorizontal(GUIStyle? style, params GUILayoutOption[] options) { }
		public static void BeginHorizontal(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) { }
		public static void EndHorizontal() { }

		public static void BeginVertical(params GUILayoutOption[] options) { }
		public static void BeginVertical(GUIStyle? style, params GUILayoutOption[] options) { }
		public static void EndVertical() { }

		public static void BeginScrollView(Vector2 scrollPosition, params GUILayoutOption[] options) { }
		public static Vector2 BeginScrollView(Vector2 scrollPosition, bool alwaysShowHorizontal, bool alwaysShowVertical, params GUILayoutOption[] options) => scrollPosition;
		public static void EndScrollView() { }

		public static void Label(string text, params GUILayoutOption[] options) { }
		public static void Label(string text, GUIStyle? style, params GUILayoutOption[] options) { }
		public static void Label(Texture? image, params GUILayoutOption[] options) { }
		public static void Label(GUIContent? content, params GUILayoutOption[] options) { }
		public static void Label(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) { }

		public static void Box(string text, params GUILayoutOption[] options) { }
		public static void Box(string text, GUIStyle? style, params GUILayoutOption[] options) { }
		public static void Box(Texture? image, params GUILayoutOption[] options) { }
		public static void Box(GUIContent? content, params GUILayoutOption[] options) { }
		public static void Box(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) { }

		public static bool Button(string text, params GUILayoutOption[] options) => false;
		public static bool Button(string text, GUIStyle? style, params GUILayoutOption[] options) => false;
		public static bool Button(Texture? image, params GUILayoutOption[] options) => false;
		public static bool Button(GUIContent? content, params GUILayoutOption[] options) => false;
		public static bool Button(GUIContent? content, GUIStyle? style, params GUILayoutOption[] options) => false;

		public static bool Toggle(bool value, string text, params GUILayoutOption[] options) => value;
		public static bool Toggle(bool value, string text, GUIStyle? style, params GUILayoutOption[] options) => value;
		public static bool Toggle(bool value, GUIContent? content, params GUILayoutOption[] options) => value;

		public static void Space(float pixels) { }
		public static void FlexibleSpace() { }

		public static float HorizontalSlider(float value, float leftValue, float rightValue, params GUILayoutOption[] options) => value;
		public static float HorizontalSlider(float value, float leftValue, float rightValue, GUIStyle? style, params GUILayoutOption[] options) => value;
		public static float VerticalSlider(float value, float topValue, float bottomValue, params GUILayoutOption[] options) => value;
		public static float VerticalSlider(float value, float topValue, float bottomValue, GUIStyle? style, params GUILayoutOption[] options) => value;

		public static float HorizontalScrollbar(float value, float size, float leftValue, float rightValue, params GUILayoutOption[] options) => value;
		public static float VerticalScrollbar(float value, float size, float topValue, float bottomValue, params GUILayoutOption[] options) => value;

		public static string TextField(string text, params GUILayoutOption[] options) => text;
		public static string TextField(string text, GUIStyle? style, params GUILayoutOption[] options) => text;
		public static string TextArea(string text, params GUILayoutOption[] options) => text;
		public static string TextArea(string text, GUIStyle? style, params GUILayoutOption[] options) => text;
		public static string PasswordField(string password, params GUILayoutOption[] options) => password;

		public static void BeginToolbar(params GUILayoutOption[] options) { }
		public static void EndToolbar() { }
		public static bool Toolbar(int selected, string[] texts, params GUILayoutOption[] options) => selected != 0;
		public static int Toolbar(int selected, GUIContent[] contents, params GUILayoutOption[] options) => selected;

		public static void BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect) { }
	}
}
