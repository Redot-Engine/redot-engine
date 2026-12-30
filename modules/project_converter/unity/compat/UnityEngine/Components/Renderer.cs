namespace UnityEngine
{
	public class Renderer : ComponentBase
	{
		private MaterialPropertyBlock? _propertyBlock;

		public void GetPropertyBlock(MaterialPropertyBlock properties)
		{
			if (properties == null)
			{
				return;
			}
			properties.CopyFrom(_propertyBlock);
		}

		public void SetPropertyBlock(MaterialPropertyBlock properties)
		{
			if (_propertyBlock == null)
			{
				_propertyBlock = new MaterialPropertyBlock();
			}
			_propertyBlock.CopyFrom(properties);
			Material? targetMaterial = material ?? sharedMaterial;
			if (targetMaterial == null || properties == null)
			{
				return;
			}
			foreach (System.Collections.Generic.KeyValuePair<string, object?> pair in properties.Values)
			{
				if (pair.Value is Texture texture)
				{
					targetMaterial.SetTexture(pair.Key, texture);
				}
				else if (pair.Value is Color color)
				{
					targetMaterial.SetColor(pair.Key, color);
				}
				else if (pair.Value is float floatValue)
				{
					targetMaterial.SetFloat(pair.Key, floatValue);
				}
				else if (pair.Value is Vector4 vector)
				{
					targetMaterial.SetVector(pair.Key, vector);
				}
			}
		}

		public Material? material { get; set; }
		public Material? sharedMaterial { get; set; }
		public Material[]? materials { get; set; }
		public Material[]? sharedMaterials { get; set; }
		public bool enabled { get; set; } = true;
		public bool receiveShadows { get; set; } = true;
		public UnityEngine.Rendering.ShadowCastingMode shadowCastingMode { get; set; } = UnityEngine.Rendering.ShadowCastingMode.On;
		public UnityEngine.Rendering.ReflectionProbeUsage reflectionProbeUsage { get; set; } = UnityEngine.Rendering.ReflectionProbeUsage.BlendProbes;
		public UnityEngine.Rendering.LightProbeUsage lightProbeUsage { get; set; } = UnityEngine.Rendering.LightProbeUsage.BlendProbes;
		public bool allowOcclusionWhenDynamic { get; set; } = true;
		public Bounds bounds => new Bounds(gameObject.transform.position, Vector3.one);
		public bool isVisible
		{
			get
			{
				Godot.Node? node = gameObject?.godot;
				if (node == null || !node.IsInsideTree())
				{
					return false;
				}
				if (node is Godot.CanvasItem canvasItem && !canvasItem.IsVisibleInTree())
				{
					return false;
				}
				if (node is Godot.Node3D node3D && !node3D.IsVisibleInTree())
				{
					return false;
				}
				return true;
			}
		}
		public bool isVisibleInHierarchy => isVisible;
	}
}