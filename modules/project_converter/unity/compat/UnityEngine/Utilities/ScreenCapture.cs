using System;
using Godot;

namespace UnityEngine
{
	public static class ScreenCapture
	{
		public static void CaptureScreenshot(string filename)
		{
			CaptureScreenshot(filename, 1);
		}

		public static void CaptureScreenshot(string filename, int superSize)
		{
			try
			{
				Texture2D? tex = CaptureScreenshotAsTexture(superSize);
				if (tex == null)
				{
					return;
				}
				string path = filename.StartsWith("res://") || filename.StartsWith("user://")
					? ProjectSettings.GlobalizePath(filename)
					: filename;
				string? directory = System.IO.Path.GetDirectoryName(path);
				if (!string.IsNullOrEmpty(directory))
				{
					System.IO.Directory.CreateDirectory(directory);
				}
				Image? image = tex.godotTex?.GetImage();
				if (image != null)
				{
					image.SavePng(path);
				}
			}
			catch (Exception e)
			{
				Debug.LogWarning($"ScreenCapture.CaptureScreenshot failed: {e.Message}");
			}
		}

		public static Texture2D CaptureScreenshotAsTexture()
		{
			return CaptureScreenshotAsTexture(1);
		}

		public static Texture2D CaptureScreenshotAsTexture(int superSize)
		{
			try
			{
				Viewport? viewport = UnityEngineAutoLoad.Instance?.GetViewport();
				Godot.Texture2D? viewportTexture = viewport?.GetTexture();
				if (viewportTexture != null)
				{
					Image? image = viewportTexture.GetImage();
					if (image != null)
					{
						if (superSize > 1)
						{
							image.Resize(image.GetWidth() * superSize, image.GetHeight() * superSize, Image.Interpolation.Bilinear);
						}
						return new Texture2D(ImageTexture.CreateFromImage(image));
					}
				}
			}
			catch (Exception e)
			{
				Debug.LogWarning($"ScreenCapture.CaptureScreenshotAsTexture failed: {e.Message}");
			}
			int size = Math.Max(1, superSize);
			return new Texture2D(size, size);
		}

		public static void CaptureScreenshotIntoRenderTexture(RenderTexture renderTexture)
		{
			CaptureScreenshotIntoRenderTexture(renderTexture, 1);
		}

		public static void CaptureScreenshotIntoRenderTexture(RenderTexture renderTexture, int superSize)
		{
			if (renderTexture == null)
			{
				return;
			}
			try
			{
				Viewport? viewport = UnityEngineAutoLoad.Instance?.GetViewport();
				Godot.Texture2D? viewportTexture = viewport?.GetTexture();
				if (viewportTexture != null)
				{
					renderTexture.SetSourceTexture(viewportTexture);
				}
			}
			catch (Exception e)
			{
				Debug.LogWarning($"ScreenCapture.CaptureScreenshotIntoRenderTexture failed: {e.Message}");
			}
		}
	}
}
