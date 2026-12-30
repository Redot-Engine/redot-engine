using System;

namespace UnityEngine
{
	public enum ScaleMode
	{
		StretchToFill = 0,
		ScaleAndCrop = 1,
		ScaleToFit = 2
	}

	public static class GUI
	{
		public static GUISkin skin = new GUISkin();
		public static int depth;
		public static Color color = Color.white;
		public static Color backgroundColor = Color.white;
		public static Color contentColor = Color.white;
		public static Matrix4x4 matrix = Matrix4x4.identity;
		public static bool enabled = true;

		public static void BeginGroup(Rect rect) { }
		public static void BeginGroup(Rect rect, GUIStyle? style) { }
		public static void BeginGroup(Rect rect, string? text) { }
		public static void BeginGroup(Rect rect, Texture? image) { }
		public static void BeginGroup(Rect rect, GUIContent? content, GUIStyle? style) { }
		public static void EndGroup() { }

		public static bool Button(Rect rect, string content) => false;
		public static bool Button(Rect rect, string content, GUIStyle style) => false;
		public static bool Button(Rect rect, Texture image) => false;
		public static bool Button(Rect rect, Texture image, GUIStyle style) => false;
		public static bool Button(Rect rect, GUIContent content) => false;
		public static bool Button(Rect rect, GUIContent content, GUIStyle style) => false;
		public static bool Button(Rect rect, GUIContent content, GUIStyle style, bool dummy) => false;

		public static bool Toggle(Rect rect, bool value, string content) => false;
		public static bool Toggle(Rect rect, bool value, string content, GUIStyle style) => false;
		public static bool Toggle(Rect rect, bool value, GUIContent content, GUIStyle style) => false;
		public static bool Toggle(Rect rect, bool value, Texture image, GUIStyle style) => false;

		public static void Label(Rect rect, string text) { }
		public static void Label(Rect rect, string text, GUIStyle style) { }
		public static void Label(Rect rect, Texture image) { }
		public static void Label(Rect rect, Texture image, GUIStyle style) { }
		public static void Label(Rect rect, GUIContent content) { }
		public static void Label(Rect rect, GUIContent content, GUIStyle style) { }

		public static void Box(Rect rect, string text) { }
		public static void Box(Rect rect, string text, GUIStyle style) { }
		public static void Box(Rect rect, Texture image) { }
		public static void Box(Rect rect, Texture image, GUIStyle style) { }
		public static void Box(Rect rect, GUIContent content) { }
		public static void Box(Rect rect, GUIContent content, GUIStyle style) { }

		public static void DrawTexture(Rect position, Texture image) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect, Color color, float borderWidth, float borderRadius) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect, Color color, Vector4 borderWidths, Vector4 borderRadiuses) { }
		public static void DrawTexture(Rect position, Texture image, ScaleMode scaleMode, bool alphaBlend, float imageAspect, Color color, Vector4 borderWidths, Vector4 borderRadiuses, bool drawSmoothCorners) { }
		public static void DrawTextureWithTexCoords(Rect position, Texture image, Rect texCoords) { }
		public static void DrawTextureWithTexCoords(Rect position, Texture image, Rect texCoords, bool alphaBlend) { }

		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect) => scrollPosition;
		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect, bool alwaysShowHorizontal, bool alwaysShowVertical) => scrollPosition;
		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect, GUIStyle? horizontalScrollbar, GUIStyle? verticalScrollbar) => scrollPosition;
		public static Vector2 BeginScrollView(Rect position, Vector2 scrollPosition, Rect viewRect, bool alwaysShowHorizontal, bool alwaysShowVertical, GUIStyle? horizontalScrollbar, GUIStyle? verticalScrollbar) => scrollPosition;
		public static void EndScrollView() { }
		public static void EndScrollView(bool handleScrollWheel) { }

		public static string TextField(Rect rect, string text) => text;
		public static string TextField(Rect rect, string text, GUIStyle style) => text;
		public static string TextField(Rect rect, string text, int maxLength) => text;
		public static string TextField(Rect rect, string text, int maxLength, GUIStyle style) => text;

		public static string TextArea(Rect rect, string text) => text;
		public static string TextArea(Rect rect, string text, GUIStyle style) => text;

		public static string PasswordField(Rect rect, string password) => password;
		public static string PasswordField(Rect rect, string password, GUIStyle style) => password;

		public static float HorizontalSlider(Rect rect, float value, float leftValue, float rightValue) => value;
		public static float HorizontalSlider(Rect rect, float value, float leftValue, float rightValue, GUIStyle style) => value;
		public static float VerticalSlider(Rect rect, float value, float topValue, float bottomValue, GUIStyle style) => value;
		public static float VerticalScrollbar(Rect rect, float value, float size, float topValue, float bottomValue) => value;
		public static float VerticalScrollbar(Rect rect, float value, float size, float topValue, float bottomValue, GUIStyle style) => value;
		public static float HorizontalScrollbar(Rect rect, float value, float size, float leftValue, float rightValue) => value;
		public static float HorizontalScrollbar(Rect rect, float value, float size, float leftValue, float rightValue, GUIStyle style) => value;

		public static void FocusControl(string name) { }
		public static void SetNextControlName(string name) { }
		public static string GetNameOfFocusedControl() => "";
		public static void Unfocus() { }
	}
}
