using Godot;

namespace UnityEngine
{
	/// <summary>
	/// Renders a 2D sprite. The importer represents Unity sprites as a child
	/// Sprite3D; this wrapper mirrors flip/color changes onto that node when
	/// present and otherwise stores the state on the component.
	/// </summary>
	public class SpriteRenderer : Renderer
	{
		private Sprite? _sprite;
		private Color _color = Color.white;
		private bool _flipX = false;
		private bool _flipY = false;
		private int _sortingOrder = 0;
		private string _sortingLayerName = "Default";
		private int _sortingLayerID = 0;
		private SpriteDrawMode _drawMode = SpriteDrawMode.Simple;
		private Vector2 _size = Vector2.one;
		private SpriteTileMode _tileMode = SpriteTileMode.Continuous;
		private SpriteMaskInteraction _maskInteraction = SpriteMaskInteraction.None;
		private bool _visible = true;

		private Godot.Sprite3D? GodotSprite
		{
			get
			{
				Node? node = gameObject?.godot;
				if (node == null)
				{
					return null;
				}
				if (node.GetChildCount() > 0)
				{
					foreach (Node child in node.GetChildren())
					{
						if (child is Godot.Sprite3D sprite)
						{
							return sprite;
						}
					}
				}
				return null;
			}
		}

		public Sprite? sprite
		{
			get => _sprite;
			set
			{
				_sprite = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					Godot.Texture2D? texture = value?.texture?.godot;
					if (texture != null)
					{
						spriteNode.Texture = texture;
					}
				}
			}
		}

		public Color color
		{
			get => _color;
			set
			{
				_color = value;
				GodotSprite?.SetModulate(new Godot.Color(value.r, value.g, value.b, value.a));
			}
		}

		public bool flipX
		{
			get => _flipX;
			set
			{
				_flipX = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.FlipH = value;
				}
			}
		}

		public bool flipY
		{
			get => _flipY;
			set
			{
				_flipY = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.FlipV = value;
				}
			}
		}

		public bool enabled
		{
			get => _visible;
			set
			{
				_visible = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.Visible = value;
				}
			}
		}

		public int sortingOrder
		{
			get => _sortingOrder;
			set
			{
				_sortingOrder = value;
				Godot.Sprite3D? spriteNode = GodotSprite;
				if (spriteNode != null)
				{
					spriteNode.RenderPriority = value;
				}
			}
		}

		public string sortingLayerName
		{
			get => _sortingLayerName;
			set => _sortingLayerName = value ?? "";
		}

		public int sortingLayerID
		{
			get => _sortingLayerID;
			set => _sortingLayerID = value;
		}

		public SpriteDrawMode drawMode
		{
			get => _drawMode;
			set => _drawMode = value;
		}

		public Vector2 size
		{
			get => _size;
			set => _size = value;
		}

		public SpriteTileMode tileMode
		{
			get => _tileMode;
			set => _tileMode = value;
		}

		public SpriteMaskInteraction maskInteraction
		{
			get => _maskInteraction;
			set => _maskInteraction = value;
		}

		public bool isVisible => _visible && gameObject != null;
	}
}
