namespace UnityEngine
{
	/// <summary>
	/// Graphics compatibility API. Godot does not run Unity's OnRenderImage
	/// callback pipeline, so these entry points validate and record render
	/// target copies instead of issuing immediate-mode draw calls.
	/// </summary>
	public static class Graphics
	{
		public static void Blit(Texture source, RenderTexture dest)
		{
			Blit(source, dest, null, -1);
		}

		public static void Blit(Texture source, RenderTexture dest, Vector2 scale, Vector2 offset)
		{
			Blit(source, dest, null, -1);
		}

		public static void Blit(Texture source, RenderTexture dest, Material? mat, int pass = -1)
		{
			if (dest != null && source != null)
			{
				dest.Create();
				Godot.Texture2D? sourceTex = source.godotTex;
				if (sourceTex != null && dest.godotTex is Godot.ImageTexture imageTexture)
				{
					imageTexture.Update(sourceTex.GetImage());
				}
			}
		}

		public static void Blit(Texture source, Material mat, int pass = -1) { }
		public static void Blit(Texture source, RenderTexture dest, int sourceDepthSlice, int destDepthSlice) { Blit(source, dest); }
		public static void Blit(Texture source, RenderTexture dest, Material mat, int sourceDepthSlice, int destDepthSlice) { Blit(source, dest, mat); }
		public static void Blit(Texture source, RenderTexture dest, Vector2 scale, Vector2 offset, Material mat, int pass = -1) { Blit(source, dest, mat, pass); }

		public static void CopyTexture(Texture src, Texture dst) { }
		public static void CopyTexture(Texture src, int srcElement, Texture dst, int dstElement) { }
		public static void CopyTexture(Texture src, int srcElement, int srcMip, Texture dst, int dstElement, int dstMip) { }
		public static void CopyTexture(Texture src, int srcElement, int srcMip, int srcX, int srcY, int srcWidth, int srcHeight, Texture dst, int dstElement, int dstMip, int dstX, int dstY) { }

		public static void ClearRandomWriteTargets() { }
		public static void SetRenderTarget(RenderTexture? rt) { RenderTexture.active = rt; }
		public static void SetRenderTarget(RenderTexture? rt, int mipLevel) { RenderTexture.active = rt; }
		public static void SetRenderTarget(RenderTexture? rt, int mipLevel, CubemapFace face) { RenderTexture.active = rt; }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation, Material material, int layer) { }
		public static void DrawMesh(Mesh mesh, Vector3 position, Quaternion rotation, Material material, int layer, Camera? camera, int submeshIndex = 0, MaterialPropertyBlock? properties = null, bool castShadows = true, bool receiveShadows = true, bool useLightProbes = true) { }
		public static void DrawMeshNow(Mesh mesh, Vector3 position, Quaternion rotation) { }
		public static void DrawMeshNow(Mesh mesh, Matrix4x4 matrix, int materialIndex) { }
	}
}
