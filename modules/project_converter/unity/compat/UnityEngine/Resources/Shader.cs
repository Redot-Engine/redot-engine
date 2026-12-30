using System.Collections.Generic;

namespace UnityEngine
{
	/// <summary>
	/// Wraps a Godot shader resource.
	/// </summary>
	public class Shader : Object
	{
		public Godot.Shader? godot;

		private static readonly Dictionary<string, Shader> _builtin = new();
		private static readonly Dictionary<int, string> _propertyNames = new();

		public bool isSupported => true;

		public static void EnableKeyword(string keyword) { }
		public static void DisableKeyword(string keyword) { }
		public static bool IsKeywordEnabled(string keyword) => false;

		public static int PropertyToID(string name)
		{
			if (string.IsNullOrEmpty(name))
			{
				return 0;
			}
			unchecked
			{
				int hash = 23;
				foreach (char c in name)
				{
					hash = hash * 31 + c;
				}
				_propertyNames[hash] = name;
				return hash;
			}
		}

		public static string? NameFromID(int nameID)
		{
			return _propertyNames.TryGetValue(nameID, out string? name) ? name : null;
		}

		public static void SetGlobalFloat(string name, float value) { }
		public static void SetGlobalFloat(int nameID, float value) { }
		public static void SetGlobalInt(string name, int value) { }
		public static void SetGlobalInt(int nameID, int value) { }
		public static void SetGlobalColor(string name, Color value) { }
		public static void SetGlobalColor(int nameID, Color value) { }
		public static void SetGlobalVector(string name, Vector4 value) { }
		public static void SetGlobalVector(int nameID, Vector4 value) { }
		public static void SetGlobalTexture(string name, Texture value) { }
		public static void SetGlobalTexture(int nameID, Texture value) { }

		private const string BuiltinShaderCode = @"
shader_type spatial;
render_mode blend_mix, depth_draw_opaque, cull_back, diffuse_burley, specular_schlick_ggx;
uniform vec4 _Color : source_color = vec4(1.0, 1.0, 1.0, 1.0);
uniform sampler2D _MainTex : source_color, filter_linear_mipmap, repeat_enable, hint_default_white;
uniform vec4 _EmissionColor : source_color = vec4(0.0, 0.0, 0.0, 1.0);
uniform float _EmissionStrength = 0.0;
uniform float _Metallic = 0.0;
uniform float _Glossiness = 0.5;
uniform float _Mode = 0.0;
uniform float _SrcBlend = 1.0;
uniform float _DstBlend = 0.0;
uniform float _ZWrite = 1.0;
uniform float _Cutoff = 0.5;
void fragment() {
	vec4 tex = texture(_MainTex, UV);
	ALBEDO = tex.rgb * _Color.rgb;
	ALPHA = tex.a * _Color.a;
	METALLIC = _Metallic;
	ROUGHNESS = 1.0 - _Glossiness;
	EMISSION = _EmissionColor.rgb * _EmissionStrength;
}
";

		public static Shader Find(string name)
		{
			if (string.IsNullOrEmpty(name))
			{
				return null;
			}
			if (_builtin.TryGetValue(name, out Shader? cached))
			{
				return cached;
			}
			Godot.Shader godotShader = new Godot.Shader { Code = BuiltinShaderCode };
			Shader shader = new Shader { godot = godotShader, name = name };
			_builtin[name] = shader;
			return shader;
		}
	}
}
