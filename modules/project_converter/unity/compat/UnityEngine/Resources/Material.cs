using Godot;

namespace UnityEngine
{
	public class Material : Object
	{
		public Godot.ShaderMaterial? godot;
		private Shader? _shader;
		private Color _color = Color.white;
		private Texture2D? _mainTexture;

		// ---- Constructors ----
		public Material()
		{
			godot = new Godot.ShaderMaterial();
		}

		public Material(Shader? shader)
		{
			_shader = shader;
			godot = new Godot.ShaderMaterial();
			if (shader?.godot != null)
				godot.Shader = shader.godot;
		}

		public Material(Material source)
		{
			_shader = source._shader;
			_color = source._color;
			_mainTexture = source._mainTexture;
			godot = (Godot.ShaderMaterial?)source.godot?.Duplicate();
		}

		// ---- Shader ----
		public Shader? shader
		{
			get => _shader;
			set
			{
				_shader = value;
				if (godot != null && value?.godot != null)
					godot.Shader = value.godot;
			}
		}

		// ---- Color ----
		public Color color
		{
			get => _color;
			set
			{
				_color = value;
				godot?.SetShaderParameter("_Color", value.toGodot());
			}
		}

		// ---- Textures ----
		public Texture2D? mainTexture
		{
			get => _mainTexture;
			set
			{
				_mainTexture = value;
				if (value != null)
					godot?.SetShaderParameter("_MainTex", value.godotTex);
			}
		}

		public Vector2 mainTextureOffset { get; set; } = Vector2.zero;
		public Vector2 mainTextureScale  { get; set; } = Vector2.one;

		// ---- Shader parameters ----
		public void SetTexture(string name, Texture? tex)
		{
			if (tex != null)
				godot?.SetShaderParameter(name, tex.godotTex);
		}

		public void SetTextureOffset(string name, Vector2 offset)
		{
			if (name == "_MainTex")
			{
				mainTextureOffset = offset;
			}
			Godot.Vector2 godotOffset = new Godot.Vector2(offset.x, offset.y);
			godot?.SetShaderParameter(name + "_offset", godotOffset);
			godot?.SetShaderParameter("uv1_offset", godotOffset);
		}

		public Vector2 GetTextureOffset(string name)
		{
			if (name == "_MainTex")
			{
				return mainTextureOffset;
			}
			Godot.Variant value = godot?.GetShaderParameter(name + "_offset") ?? default;
			if (value.VariantType == Godot.Variant.Type.Vector2)
			{
				Godot.Vector2 v = value.AsVector2();
				return new Vector2(v.X, v.Y);
			}
			return Vector2.zero;
		}

		public void SetTextureScale(string name, Vector2 scale)
		{
			if (name == "_MainTex")
			{
				mainTextureScale = scale;
			}
			godot?.SetShaderParameter(name + "_scale", new Godot.Vector2(scale.x, scale.y));
		}

		public Vector2 GetTextureScale(string name)
		{
			if (name == "_MainTex")
			{
				return mainTextureScale;
			}
			Godot.Variant value = godot?.GetShaderParameter(name + "_scale") ?? default;
			if (value.VariantType == Godot.Variant.Type.Vector2)
			{
				Godot.Vector2 v = value.AsVector2();
				return new Vector2(v.X, v.Y);
			}
			return Vector2.one;
		}

		public void SetOverrideTag(string tag, string val) { }
		public string GetTag(string tag, bool searchFallbacks = false, string defaultValue = "") => defaultValue;
		public void CopyPropertiesFromMaterial(Material mat)
		{
			if (mat == null)
			{
				return;
			}
			_shader = mat._shader;
			_color = mat._color;
			_mainTexture = mat._mainTexture;
			mainTextureOffset = mat.mainTextureOffset;
			mainTextureScale = mat.mainTextureScale;
			if (mat.godot != null)
			{
				godot = (Godot.ShaderMaterial?)mat.godot.Duplicate();
			}
		}
		public void SetPass(int pass) { }
		public bool SetPass2(int pass) => true;
		public bool HasProperty2(string name) => HasProperty(name);
		public int passCount => 1;
		public string[] shaderKeywords { get; set; } = new string[0];
		public bool doubleSidedGI { get; set; }
		public bool enableInstancing { get; set; }

		public void SetFloat(string name, float value)
			=> godot?.SetShaderParameter(name, value);

		public void SetFloat(int nameID, float value) => SetFloat(nameID.ToString(), value);

		public void SetInt(string name, int value)
			=> godot?.SetShaderParameter(name, value);

		public void SetInt(int nameID, int value) => SetInt(nameID.ToString(), value);

		public void SetColor(string name, Color value)
			=> godot?.SetShaderParameter(name, value.toGodot());

		public void SetColor(int nameID, Color value) => SetColor(nameID.ToString(), value);

		public void SetVector(string name, Vector4 value)
			=> godot?.SetShaderParameter(name, value.toGodot());

		public void SetVector(int nameID, Vector4 value) => SetVector(nameID.ToString(), value);
		public void SetVector(string name, Vector3 value)
			=> godot?.SetShaderParameter(name, (Godot.Vector3)value);
		public void SetVector(int nameID, Vector3 value) => SetVector(nameID.ToString(), value);

		public void SetMatrix(string name, Matrix4x4 value)
		{
			// Not directly supported; log warning
			Debug.LogWarning($"Material.SetMatrix(\"{name}\"): not implemented.");
		}

		public float GetFloat(string name)
		{
			var v = godot?.GetShaderParameter(name);
			return v.HasValue && v.Value.VariantType == Variant.Type.Float ? v.Value.AsSingle() : 0f;
		}

		public Color GetColor(string name)
		{
			var v = godot?.GetShaderParameter(name);
			if (v.HasValue && v.Value.VariantType == Variant.Type.Color)
			{
				var c = v.Value.AsColor();
				return new Color(c.R, c.G, c.B, c.A);
			}
			return Color.black;
		}

		public bool HasProperty(string name) => true; // Can't easily query Godot shader params

		public void EnableKeyword(string keyword) { }
		public void DisableKeyword(string keyword) { }
		public bool IsKeywordEnabled(string keyword) => false;

		public int renderQueue { get; set; } = 2000;
	}
}
