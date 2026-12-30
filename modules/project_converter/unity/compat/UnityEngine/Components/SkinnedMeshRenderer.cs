using System;
using System.Collections.Generic;

namespace UnityEngine
{
	/// <summary>
	/// Renders a skinned mesh. The compatibility layer stores the Unity skinning
	/// state and mirrors the shared mesh/material onto the wrapped node's
	/// MeshInstance3D when one exists.
	/// </summary>
	public class SkinnedMeshRenderer : Renderer
	{
		private Transform[] _bones = Array.Empty<Transform>();
		private Transform? _rootBone;
		private Mesh? _sharedMesh;
		private readonly Dictionary<int, float> _blendShapeWeights = new Dictionary<int, float>();

		public Transform[] bones
		{
			get => _bones;
			set => _bones = value ?? Array.Empty<Transform>();
		}

		public Transform? rootBone
		{
			get => _rootBone;
			set => _rootBone = value;
		}

		public Mesh? sharedMesh
		{
			get => _sharedMesh;
			set => _sharedMesh = value;
		}

		public Mesh? mesh
		{
			get => _sharedMesh;
			set => _sharedMesh = value;
		}

		public bool updateWhenOffscreen { get; set; }
		public bool forceMatrixRecalculationPerRender { get; set; }
		public bool skinnedMotionVectors { get; set; } = true;
		public float quality { get; set; } = 1f;
		public Bounds localBounds { get; set; } = new Bounds(Vector3.zero, Vector3.one);

		public float GetBlendShapeWeight(int index)
		{
			return _blendShapeWeights.TryGetValue(index, out float weight) ? weight : 0f;
		}

		public void SetBlendShapeWeight(int index, float value)
		{
			_blendShapeWeights[index] = value;
			if (gameObject?.godot is Godot.MeshInstance3D meshInstance && _sharedMesh != null)
			{
				Godot.Mesh godotMesh = _sharedMesh.GetGodotMesh();
				if (godotMesh is Godot.ArrayMesh arrayMesh)
				{
					int blendShapeCount = arrayMesh.GetBlendShapeCount();
					if (index >= 0 && index < blendShapeCount)
					{
						meshInstance.SetBlendShapeValue(index, value / 100f);
					}
				}
			}
		}

		public void BakeMesh(Mesh mesh, bool useScale = false)
		{
			if (mesh != null && _sharedMesh != null)
			{
				mesh.CopyFrom(_sharedMesh);
			}
		}

		public void BakeMesh(Mesh mesh, bool useScale, bool bakeAnimations)
		{
			BakeMesh(mesh, useScale);
		}
	}
}
