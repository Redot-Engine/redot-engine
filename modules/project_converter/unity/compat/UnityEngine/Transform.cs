using System;
using System.Collections;
using System.Collections.Generic;
using Godot;

namespace UnityEngine
{
	public class Transform : ComponentBase, IEnumerable<Transform>
	{
		private Transform? _parent;

		// ---- Coordinate conversion ----
		// The importer mirrors positions and rotations across the YZ plane
		// (Unity is left handed, Godot is right handed): position (x, y, z)
		// becomes (-x, y, z) and a rotation quaternion (x, y, z, w) becomes
		// (x, -y, -z, w). Both mappings are their own inverse.
		public static Godot.Vector3 ToGodotPosition(Vector3 p) => new Godot.Vector3(-p.x, p.y, p.z);
		public static Vector3 FromGodotPosition(Godot.Vector3 p) => new Vector3(-p.X, p.Y, p.Z);
		public static Godot.Vector3 ToGodotDirection(Vector3 p) => new Godot.Vector3(-p.x, p.y, p.z);
		public static Vector3 FromGodotDirection(Godot.Vector3 p) => new Vector3(-p.X, p.Y, p.Z);
		public static Godot.Quaternion ToGodotRotation(Quaternion q) => new Godot.Quaternion(q.x, -q.y, -q.z, q.w);
		public static Quaternion FromGodotRotation(Godot.Quaternion q) => new Quaternion(q.X, -q.Y, -q.Z, q.W);

		private Node Node => gameObject.godot;

		// ---- Position / Rotation / Scale ----
		public Vector3 localPosition
		{
			get
			{
				switch (Node)
				{
					case Node3D n3d:
						return FromGodotPosition(n3d.Position);
					case Node2D n2d:
						return new Vector3(n2d.Position.X, n2d.Position.Y, 0);
					case Control control:
						return new Vector3(control.Position.X, -control.Position.Y, 0);
					default:
						return Vector3.zero;
				}
			}
			set
			{
				switch (Node)
				{
					case Node3D n3d:
						n3d.Position = ToGodotPosition(value);
						break;
					case Node2D n2d:
						n2d.Position = new Godot.Vector2(value.x, value.y);
						break;
					case Control control:
						control.Position = new Godot.Vector2(value.x, -value.y);
						break;
				}
			}
		}

		public Quaternion localRotation
		{
			get
			{
				switch (Node)
				{
					case Node3D n3d:
						return FromGodotRotation(n3d.Quaternion);
					case Node2D n2d:
						return Quaternion.Euler(0, 0, -Mathf.Rad2Deg * n2d.Rotation);
					case Control control:
						return Quaternion.Euler(0, 0, -Mathf.Rad2Deg * control.Rotation);
					default:
						return Quaternion.identity;
				}
			}
			set
			{
				switch (Node)
				{
					case Node3D n3d:
						n3d.Quaternion = ToGodotRotation(value);
						break;
					case Node2D n2d:
						n2d.Rotation = -value.eulerAngles.z * Mathf.Deg2Rad;
						break;
					case Control control:
						control.Rotation = -value.eulerAngles.z * Mathf.Deg2Rad;
						break;
				}
			}
		}

		public Vector3 localEulerAngles
		{
			get => localRotation.eulerAngles;
			set => localRotation = Quaternion.Euler(value);
		}

		public Vector3 localScale
		{
			get
			{
				switch (Node)
				{
					case Node3D n3d:
						return (Vector3)n3d.Scale;
					case Node2D n2d:
						return new Vector3(n2d.Scale.X, n2d.Scale.Y, 1);
					case Control control:
						return new Vector3(control.Scale.X, control.Scale.Y, 1);
					default:
						return Vector3.one;
				}
			}
			set
			{
				switch (Node)
				{
					case Node3D n3d:
						n3d.Scale = value;
						break;
					case Node2D n2d:
						n2d.Scale = new Godot.Vector2(value.x, value.y);
						break;
					case Control control:
						control.Scale = new Godot.Vector2(value.x, value.y);
						break;
				}
			}
		}

		public Vector3 position
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotPosition(n3d.GlobalPosition);
				}
				return localPosition;
			}
			set
			{
				if (Node is Node3D n3d)
				{
					n3d.GlobalPosition = ToGodotPosition(value);
				}
				else
				{
					localPosition = value;
				}
			}
		}

		public Quaternion rotation
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotRotation(n3d.GlobalTransform.Basis.GetRotationQuaternion());
				}
				return localRotation;
			}
			set
			{
				if (Node is Node3D n3d)
				{
					var gt = n3d.GlobalTransform;
					Godot.Vector3 scale = gt.Basis.Scale;
					gt.Basis = new Basis(ToGodotRotation(value)) * Basis.FromScale(scale);
					n3d.GlobalTransform = gt;
				}
				else
				{
					localRotation = value;
				}
			}
		}

		public Vector3 eulerAngles
		{
			get => rotation.eulerAngles;
			set => rotation = Quaternion.Euler(value);
		}

		public void SetPositionAndRotation(Vector3 position, Quaternion rotation)
		{
			this.position = position;
			this.rotation = rotation;
		}

		public void SetLocalPositionAndRotation(Vector3 localPosition, Quaternion localRotation)
		{
			this.localPosition = localPosition;
			this.localRotation = localRotation;
		}

		public Vector3 lossyScale => Node is Node3D n3d ? (Vector3)n3d.GlobalTransform.Basis.Scale : localScale;

		public Matrix4x4 localToWorldMatrix => Matrix4x4.TRS(position, rotation, lossyScale);
		public Matrix4x4 worldToLocalMatrix => localToWorldMatrix.inverse;

		public int GetSiblingIndex() => Node.GetIndex();
		public void SetSiblingIndex(int index)
		{
			Node? parent = Node.GetParent();
			if (parent != null)
			{
				int clamped = Math.Clamp(index, 0, Math.Max(0, parent.GetChildCount() - 1));
				parent.MoveChild(Node, clamped);
			}
		}
		public void SetAsFirstSibling()
		{
			Node.GetParent()?.MoveChild(Node, 0);
		}
		public void SetAsLastSibling()
		{
			Node? parent = Node.GetParent();
			if (parent != null)
			{
				parent.MoveChild(Node, Math.Max(0, parent.GetChildCount() - 1));
			}
		}

		// ---- Direction Vectors ----
		public Vector3 forward
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotDirection(n3d.GlobalTransform.Basis.Z);
				}
				return rotation * Vector3.forward;
			}
			set => LookAt(position + value, Vector3.up);
		}

		public Vector3 right
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotDirection(n3d.GlobalTransform.Basis.X);
				}
				return rotation * Vector3.right;
			}
		}

		public Vector3 up
		{
			get
			{
				if (Node is Node3D n3d)
				{
					return FromGodotDirection(n3d.GlobalTransform.Basis.Y);
				}
				return rotation * Vector3.up;
			}
		}

		// ---- Hierarchy ----
		public Transform? parent
		{
			get
			{
				if (_parent != null)
				{
					return _parent;
				}
				Node? parentNode = Node.GetParent();
				if (parentNode is Node3D || parentNode is Node2D || parentNode is Control)
				{
					return GameObject.ForNode(parentNode)?.transform;
				}
				return null;
			}
			set => SetParent(value);
		}

		public Transform root
		{
			get
			{
				Transform current = this;
				while (current.parent != null)
				{
					current = current.parent;
				}
				return current;
			}
		}

		public int childCount => Node.GetChildCount();

		public void SetParent(Transform? newParent, bool worldPositionStays = true)
		{
			Godot.Vector3 globalPos = Node is Node3D self3d ? self3d.GlobalPosition : Godot.Vector3.Zero;
			Godot.Quaternion globalRot = Node is Node3D selfRot ? selfRot.GlobalTransform.Basis.GetRotationQuaternion() : Godot.Quaternion.Identity;

			Node? currentParent = Node.GetParent();
			if (currentParent != null)
			{
				currentParent.RemoveChild(Node);
			}

			if (newParent != null)
			{
				newParent.Node.AddChild(Node);
				if (worldPositionStays && Node is Node3D n3d)
				{
					n3d.GlobalPosition = globalPos;
					var gt = n3d.GlobalTransform;
					gt.Basis = new Basis(globalRot) * Basis.FromScale(gt.Basis.Scale);
					n3d.GlobalTransform = gt;
				}
			}

			_parent = newParent;
		}

		public Transform? GetChild(int index)
		{
			if (index < 0 || index >= Node.GetChildCount())
			{
				return null;
			}
			var child = Node.GetChild(index);
			return GameObject.ForNode(child)?.transform;
		}

		public bool IsChildOf(Transform parent) => parent.Node.IsAncestorOf(Node);

		public Transform? Find(string name)
		{
			var node = Node.FindChild(name, true, false);
			return node != null ? GameObject.ForNode(node)?.transform : null;
		}

		// ---- Rotation helpers ----
		public void Rotate(Vector3 eulerDegrees, Space relativeTo = Space.Self)
		{
			if (relativeTo == Space.Self)
			{
				localRotation = localRotation * Quaternion.Euler(eulerDegrees);
			}
			else
			{
				rotation = Quaternion.Euler(eulerDegrees) * rotation;
			}
		}

		public void Rotate(float xAngle, float yAngle, float zAngle, Space relativeTo = Space.Self)
			=> Rotate(new Vector3(xAngle, yAngle, zAngle), relativeTo);

		public void Rotate(Vector3 axis, float angle, Space relativeTo = Space.Self)
		{
			var q = Quaternion.AngleAxis(angle, axis);
			if (relativeTo == Space.Self)
			{
				localRotation = localRotation * q;
			}
			else
			{
				rotation = q * rotation;
			}
		}

		public void RotateAround(Vector3 point, Vector3 axis, float angle)
		{
			var q = Quaternion.AngleAxis(angle, axis);
			var diff = position - point;
			diff = q * diff;
			position = point + diff;
			Rotate(axis, angle, Space.World);
		}

		public void LookAt(Vector3 worldPosition, Vector3 worldUp = default)
		{
			if (worldUp == default)
			{
				worldUp = Vector3.up;
			}
			if (Node is Node3D n3d)
			{
				n3d.LookAt(ToGodotPosition(worldPosition), ToGodotDirection(worldUp), true);
			}
			else
			{
				rotation = Quaternion.LookRotation((worldPosition - position).normalized, worldUp);
			}
		}

		public void LookAt(Transform target, Vector3 worldUp = default)
			=> LookAt(target.position, worldUp);

		// ---- Translate ----
		public void Translate(Vector3 translation, Space relativeTo = Space.Self)
		{
			if (relativeTo == Space.Self)
			{
				position += rotation * translation;
			}
			else
			{
				position += translation;
			}
		}

		public void Translate(float x, float y, float z, Space relativeTo = Space.Self)
			=> Translate(new Vector3(x, y, z), relativeTo);

		// ---- Coordinate transforms ----
		public Vector3 TransformPoint(Vector3 point)
		{
			if (Node is Node3D n3d)
			{
				return FromGodotPosition(n3d.ToGlobal(ToGodotPosition(point)));
			}
			return position + rotation * Vector3.Scale(point, lossyScale);
		}

		public Vector3 InverseTransformPoint(Vector3 point)
		{
			if (Node is Node3D n3d)
			{
				return FromGodotPosition(n3d.ToLocal(ToGodotPosition(point)));
			}
			return Quaternion.Inverse(rotation) * (point - position);
		}

		public Vector3 TransformDirection(Vector3 direction) => rotation * direction;
		public Vector3 TransformDirection(float x, float y, float z) => TransformDirection(new Vector3(x, y, z));

		public Vector3 InverseTransformDirection(Vector3 direction) => Quaternion.Inverse(rotation) * direction;
		public Vector3 InverseTransformDirection(float x, float y, float z) => InverseTransformDirection(new Vector3(x, y, z));

		public Vector3 InverseTransformVector(Vector3 vector) => Quaternion.Inverse(rotation) * vector;
		public Vector3 InverseTransformVector(float x, float y, float z) => InverseTransformVector(new Vector3(x, y, z));
		public Vector3 TransformVector(Vector3 vector) => rotation * vector;

		// ---- IEnumerable ----
		public IEnumerator<Transform> GetEnumerator()
		{
			for (int i = 0; i < childCount; i++)
			{
				var c = GetChild(i);
				if (c != null)
				{
					yield return c;
				}
			}
		}

		IEnumerator IEnumerable.GetEnumerator() => GetEnumerator();
	}

	public enum Space { World, Self }
}
