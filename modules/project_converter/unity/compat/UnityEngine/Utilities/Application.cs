using Godot;
using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using UnityEngine;
using System.Globalization;
using System.Reflection;
using System.Text.Json;
using System.Text.Json.Serialization;

namespace UnityEngine
{
	public static class Application
	{
		public static Action<string, string, LogType> logMessageReceived;

		public static int targetFrameRate
		{
			get
			{
				return Engine.MaxFps;
			}

			set
			{
				Engine.MaxFps = value;
			}
		}


		public static string dataPath
		{
			get
			{
				Debug.Log("Application.dataPath not implemented");
				return "";
			}
		}


		public static string persistentDataPath
		{
			get
			{
				string baseFolder = System.Environment.GetFolderPath(System.Environment.SpecialFolder.MyDocuments);

				switch ( OS.GetName() )
				{
					case "X11":
						baseFolder += "/.local/share/";
						break;
					case "OSX":
						baseFolder += "/Library/Application Support/";
						break;
					case "Windows":
						baseFolder += @"\";
						break;
					default:
						Debug.Log("Application.persistentDataPath not implemented for " + OS.GetName());
						return baseFolder;
				}

				return baseFolder + ProjectSettings.GetSetting("application/config/name");
			}
		}


		public static RuntimePlatform platform
		{
			get
			{
				if ( Engine.IsEditorHint() )
				{
					switch ( OS.GetName() )
					{
						case "X11":
							return RuntimePlatform.LinuxEditor;
						case "OSX":
							return RuntimePlatform.OSXEditor;
						case "Windows":
							return RuntimePlatform.WindowsEditor;
					}
				}
				else
				{
					switch ( OS.GetName() )
					{
						case "X11":
							return RuntimePlatform.LinuxPlayer;
						case "OSX":
							return RuntimePlatform.OSXPlayer;
						case "Windows":
							return RuntimePlatform.WindowsPlayer;
						case "ANDROID":
							return RuntimePlatform.Android;
						case "IOS":
							return RuntimePlatform.IPhonePlayer;
					}
				}

				return RuntimePlatform.WindowsPlayer;
			}
		}


		public static bool isEditor { get { return Engine.IsEditorHint(); } }
		public static bool isPlaying { get { return true; } }


		public static void OpenURL(string url)
		{
			OS.ShellOpen(url);
		}


		public static void Quit()
		{
			UnityEngineAutoLoad.Instance.Quit();
		}

		public static string productName
		{
			get => (string)ProjectSettings.GetSetting("application/config/name");
		}

		public static bool runInBackground { get; set; } = true;
		public static bool isBatchMode { get; set; } = false;
		public static bool isFocusedWindow => true;
		public static event Action? quitting;

		internal static void NotifyQuitting()
		{
			quitting?.Invoke();
		}

		public static string companyName { get; set; } = "";
		public static string version { get; set; } = "1.0";
		public static string unityVersion => "2021.3.0f1"; // compat stub
		public static bool isFocused => true;
		public static bool isMobilePlatform => platform == RuntimePlatform.Android || platform == RuntimePlatform.IPhonePlayer;
		public static SystemLanguage systemLanguage => SystemLanguage.English;
		public static string streamingAssetsPath => "res://StreamingAssets";
		public static string temporaryCachePath => OS.GetCacheDir();
	}


	public enum RuntimePlatform
	{
		OSXEditor,
		OSXPlayer,
		WindowsPlayer,
		OSXDashboardPlayer,
		WindowsEditor = 7,
		IPhonePlayer,
		Android = 11,
		LinuxPlayer = 13,
		LinuxEditor = 16,
		WebGLPlayer,
		WSAPlayerX86 = 18,
		WSAPlayerX64 = 19,
		WSAPlayerARM = 20,
		TizenPlayer,
		PSP2,
		PS4,
		PSM,
		XboxOne,
		SamsungTVPlayer,
		WiiU = 30,
		tvOS,
		Switch
	}
}

namespace UnityEngine.UIElements
{
	public class VisualElement
	{
		public string name { get; set; } = "";
		public bool visible { get; set; } = true;
		public bool enabledSelf { get; set; } = true;
		public VisualElement? parent { get; set; }
		public void Add(VisualElement child) { }
		public void Remove(VisualElement child) { }
		public void Clear() { }
		public T? Q<T>() where T : VisualElement => null;
	}

	public partial class PanelSettings : ScriptableObject
	{
		public float scale { get; set; } = 1f;
	}

	public partial class UIDocument : MonoBehaviour
	{
		public VisualElement rootVisualElement { get; set; } = new VisualElement();
		public PanelSettings? panelSettings { get; set; }
	}

	public class UQueryExtensions
	{
	}
}

namespace Unity.VisualScripting
{
	public class FlowGraph { }
	public partial class ScriptGraphAsset : ScriptableObject { }
	public class StateGraph { }
	public class Variables
	{
		public object? this[string name]
		{
			get => null;
			set { }
		}
	}

	public static class VariablesExtensions
	{
	}

	[AttributeUsage(AttributeTargets.All)]
	public sealed class InspectableAttribute : Attribute { }
}

namespace Steamworks
{
	public struct SteamId : IEquatable<SteamId>
	{
		public ulong Value { get; set; }

		public SteamId(ulong value)
		{
			Value = value;
		}

		public bool IsValid => Value != 0;
		public override string ToString() => Value.ToString();
		public bool Equals(SteamId other) => Value == other.Value;
		public override bool Equals(object? obj) => obj is SteamId other && Equals(other);
		public override int GetHashCode() => Value.GetHashCode();
		public static implicit operator ulong(SteamId id) => id.Value;
		public static implicit operator SteamId(ulong id) => new SteamId(id);
		public static bool operator ==(SteamId a, SteamId b) => a.Value == b.Value;
		public static bool operator !=(SteamId a, SteamId b) => a.Value != b.Value;
	}

	public enum P2PSend
	{
		Unreliable = 0,
		UnreliableNoDelay = 1,
		Reliable = 2,
		ReliableWithBuffering = 3
	}

	public struct P2Packet
	{
		public SteamId SteamId { get; set; }
		public byte[] Data { get; set; }
	}

	public struct Friend
	{
		public SteamId Id { get; set; }
		public string Name { get; set; }
		public bool IsOnline { get; set; }
		public bool IsPlayingThisGame { get; set; }

		public Friend(ulong id)
		{
			Id = new SteamId(id);
			Name = "";
			IsOnline = false;
			IsPlayingThisGame = false;
		}

		public bool InviteToGame(string connectString) => false;
	}

	public static class SteamClient
	{
		public static bool IsValid => false;
		public static bool IsLoggedOn => false;
		public static string Name => "Player";
		public static SteamId SteamId => default;
		public static bool Init(uint appid, bool asyncCallbacks = true) => false;
		public static void Shutdown() { }
		public static void RunCallbacks() { }
	}

	public static class SteamFriends
	{
		public delegate void GameRichPresenceJoinRequested(Friend friend, string connect);

		public static event GameRichPresenceJoinRequested? OnGameRichPresenceJoinRequested;

		public static string GetPersonaName() => "";
		public static void SetRichPresence(string key, string value) { }
		public static void ClearRichPresence() { }
		public static IEnumerable<Friend> GetFriends() => Array.Empty<Friend>();
	}

	public static class SteamNetworking
	{
		public static event Action<SteamId>? OnP2PSessionRequest;

		public static bool AcceptP2PSessionWithUser(SteamId user) => false;
		public static bool CloseP2PSessionWithUser(SteamId user) => false;
		public static bool SendP2PPacket(SteamId steamId, byte[] data, int length, int channel, P2PSend sendType) => false;
		public static bool SendP2PPacket(SteamId steamId, byte[] data, int length, P2PSend sendType) => false;
		public static bool IsP2PPacketAvailable(int channel) => false;
		public static P2Packet? ReadP2PPacket(int channel) => null;
		public static bool ReadP2PPacket(byte[] buffer, out int length, out SteamId steamId, int channel)
		{
			length = 0;
			steamId = default;
			return false;
		}
	}

	public static class SteamMatchmaking
	{
		public static Task<Steamworks.Data.Lobby?> CreateLobbyAsync(int maxMembers = 100) => Task.FromResult<Steamworks.Data.Lobby?>(null);
		public static Task<Steamworks.Data.Lobby?> JoinLobbyAsync(SteamId lobbyId) => Task.FromResult<Steamworks.Data.Lobby?>(null);
		public static Task<Steamworks.Data.Lobby?> JoinLobbyAsync(ulong lobbyId) => Task.FromResult<Steamworks.Data.Lobby?>(null);
		public static Task<Steamworks.Data.Lobby[]> GetLobbiesAsync() => Task.FromResult(Array.Empty<Steamworks.Data.Lobby>());
	}
}

namespace Steamworks.Data
{
	public struct Lobby
	{
		public Steamworks.SteamId Id { get; set; }
		public Steamworks.SteamId Owner { get; set; }
		public string Name { get; set; }
		public int MaxMembers { get; set; }
		public int MemberCount { get; set; }

		public Lobby()
		{
			Id = default;
			Owner = default;
			Name = "";
			MaxMembers = 4;
			MemberCount = 0;
		}

		public void Leave() { }
		public void Join() { }
		public void Open() { }
		public void SetFriendsOnly() { }
		public void SetPublic() { }
		public void SetPrivate() { }
		public void SetJoinable(bool joinable) { }
		public void SetData(string key, string value) { }
		public void SetData(string key, string value, int maxBytes) { }
		public string GetData(string key) => "";
		public bool GetData(string key, out string value)
		{
			value = "";
			return false;
		}
		public void Refresh() { }
	}

	public struct SteamIdData
	{
	}
}

namespace NAudio.Wave
{
	public enum PlaybackState
	{
		Stopped = 0,
		Playing = 1,
		Paused = 2
	}

	public interface IWaveProvider
	{
		WaveFormat WaveFormat { get; }
	}

	public interface IWavePlayer : IDisposable
	{
		PlaybackState PlaybackState { get; }
		void Init(IWaveProvider waveProvider);
		void Play();
		void Pause();
		void Stop();
	}

	public class WaveFormat
	{
		public int SampleRate { get; set; } = 44100;
		public int Channels { get; set; } = 2;
		public int BitsPerSample { get; set; } = 32;
		public int AverageBytesPerSecond => SampleRate * Channels * (BitsPerSample / 8);
		public int BlockAlign => Channels * (BitsPerSample / 8);

		public static WaveFormat CreateIeeeFloatWaveFormat(int sampleRate, int channels)
		{
			return new WaveFormat { SampleRate = sampleRate, Channels = channels, BitsPerSample = 32 };
		}
	}

	public class WaveOutEvent : IWavePlayer
	{
		public int DesiredLatency { get; set; } = 100;
		public int NumberOfBuffers { get; set; } = 2;
		public WaveFormat? OutputWaveFormat { get; private set; }
		public PlaybackState PlaybackState { get; private set; } = PlaybackState.Stopped;

		public void Init(IWaveProvider waveProvider)
		{
			OutputWaveFormat = waveProvider?.WaveFormat;
		}

		public void Play()
		{
			PlaybackState = PlaybackState.Playing;
		}

		public void Pause()
		{
			PlaybackState = PlaybackState.Paused;
		}

		public void Stop()
		{
			PlaybackState = PlaybackState.Stopped;
		}

		public void Dispose()
		{
			Stop();
		}
	}

	public class BufferedWaveProvider : IWaveProvider
	{
		private readonly List<byte> _buffer = new List<byte>();

		public WaveFormat WaveFormat { get; }
		public bool DiscardOnBufferOverflow { get; set; }
		public int BufferLength { get; set; } = 65536;
		public int BufferedBytes => _buffer.Count;
		public int BufferDuration => 0;

		public BufferedWaveProvider(WaveFormat waveFormat)
		{
			WaveFormat = waveFormat ?? new WaveFormat();
		}

		public void AddSamples(byte[] buffer, int offset, int count)
		{
			if (buffer == null || count <= 0)
			{
				return;
			}
			int available = Math.Max(0, BufferLength - _buffer.Count);
			int toCopy = Math.Min(available, count);
			for (int i = 0; i < toCopy; i++)
			{
				_buffer.Add(buffer[offset + i]);
			}
		}

		public int Read(byte[] buffer, int offset, int count)
		{
			if (buffer == null || count <= 0 || _buffer.Count == 0)
			{
				return 0;
			}
			int toRead = Math.Min(count, _buffer.Count);
			_buffer.CopyTo(0, buffer, offset, toRead);
			_buffer.RemoveRange(0, toRead);
			return toRead;
		}

		public void ClearBuffer()
		{
			_buffer.Clear();
		}
	}

	public class WaveFileReader : IDisposable
	{
		public WaveFormat WaveFormat { get; } = new WaveFormat();
		public long Length => 0;
		public void Dispose() { }
	}
}

namespace UnityEngine
{
	public enum AudioSpeakerMode
	{
		Raw = 0,
		Mono = 1,
		Stereo = 2,
		Quad = 3,
		Surround = 4,
		Mode5point1 = 5,
		Mode7point1 = 6,
		Prologic = 7
	}

	public struct AudioConfiguration
	{
		public AudioSpeakerMode speakerMode;
		public int dspBufferSize;
		public int sampleRate;
		public int numRealVoices;
		public int numVirtualVoices;
	}

	public static class AudioSettings
	{
		public static int outputSampleRate { get; set; } = 44100;
		public static AudioSpeakerMode speakerMode { get; set; } = AudioSpeakerMode.Stereo;
		public static double dspTime => Time.unscaledTimeAsDouble;

		public static AudioConfiguration GetConfiguration()
		{
			return new AudioConfiguration
			{
				speakerMode = speakerMode,
				dspBufferSize = 1024,
				sampleRate = outputSampleRate,
				numRealVoices = 32,
				numVirtualVoices = 512
			};
		}

		public static bool Reset(AudioConfiguration config)
		{
			if (config.sampleRate > 0)
			{
				outputSampleRate = config.sampleRate;
			}
			speakerMode = config.speakerMode;
			return true;
		}
	}
}

namespace UnityEngine
{
	public static class ColorUtility
	{
		public static bool TryParseHtmlString(string htmlString, out Color color)
		{
			color = Color.white;
			if (string.IsNullOrEmpty(htmlString))
			{
				return false;
			}
			string value = htmlString.Trim();
			if (value.StartsWith("#"))
			{
				value = value.Substring(1);
			}
			if (value.Length == 3)
			{
				value = new string(new[] { value[0], value[0], value[1], value[1], value[2], value[2] });
			}
			else if (value.Length == 4)
			{
				value = new string(new[] { value[0], value[0], value[1], value[1], value[2], value[2], value[3], value[3] });
			}
			if (value.Length != 6 && value.Length != 8)
			{
				return false;
			}
			if (!byte.TryParse(value.Substring(0, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte r)
				|| !byte.TryParse(value.Substring(2, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte g)
				|| !byte.TryParse(value.Substring(4, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out byte b))
			{
				return false;
			}
			byte a = 255;
			if (value.Length == 8
				&& !byte.TryParse(value.Substring(6, 2), NumberStyles.HexNumber, CultureInfo.InvariantCulture, out a))
			{
				return false;
			}
			color = new Color(r / 255f, g / 255f, b / 255f, a / 255f);
			return true;
		}

		public static string ToHtmlStringRGB(Color color)
		{
			return $"{ToByte(color.r):X2}{ToByte(color.g):X2}{ToByte(color.b):X2}";
		}

		public static string ToHtmlStringRGBA(Color color)
		{
			return $"{ToByte(color.r):X2}{ToByte(color.g):X2}{ToByte(color.b):X2}{ToByte(color.a):X2}";
		}

		private static byte ToByte(float value)
		{
			return (byte)Math.Clamp((int)Math.Round(value * 255f), 0, 255);
		}
	}
}

namespace UnityEngine
{
	public class Display
	{
		private static readonly List<Display> _displays = new List<Display>();

		public static Display main
		{
			get
			{
				if (_displays.Count == 0)
				{
					_displays.Add(new Display(0));
				}
				return _displays[0];
			}
		}

		public static Display[] displays => new[] { main };

		public int displayIndex { get; }

		public Display() : this(0) { }

		internal Display(int index)
		{
			displayIndex = index;
		}

		public int systemWidth
		{
			get
			{
				Godot.Vector2I size = DisplayServer.ScreenGetSize(displayIndex);
				return size.X > 0 ? size.X : GetViewportWidth();
			}
		}

		public int systemHeight
		{
			get
			{
				Godot.Vector2I size = DisplayServer.ScreenGetSize(displayIndex);
				return size.Y > 0 ? size.Y : GetViewportHeight();
			}
		}

		public int renderingWidth => GetViewportWidth();
		public int renderingHeight => GetViewportHeight();

		public RectInt systemExtents => new RectInt(0, 0, systemWidth, systemHeight);
		public bool active => displayIndex == 0;

		public void Activate() { }
		public void SetRenderingResolution(int w, int h) { }
		public void SetParams(int width, int height, int x, int y) { }

		private static int GetViewportWidth()
		{
			return UnityEngineAutoLoad.Instance?.GetViewport()?.GetVisibleRect().Size.X is float w && w > 0 ? (int)w : 1280;
		}

		private static int GetViewportHeight()
		{
			return UnityEngineAutoLoad.Instance?.GetViewport()?.GetVisibleRect().Size.Y is float h && h > 0 ? (int)h : 720;
		}
	}
}

namespace UnityEngine
{
	[System.Flags]
	public enum EventModifiers
	{
		None = 0,
		Shift = 1,
		Control = 2,
		Alt = 4,
		Command = 8,
		Numeric = 16,
		CapsLock = 32,
		FunctionKey = 64
	}

	/// <summary>
	/// Lightweight immediate-mode GUI event for IMGUI scripts. Reads the
	/// current Godot input state lazily so patterns such as
	/// GameInput checking Event.current.type/button work at runtime.
	/// </summary>
	public class Event
	{
		private static Event? _current;

		public static Event current => _current ??= new Event();

		public EventType type { get; set; } = EventType.Layout;
		public Vector2 mousePosition { get; set; } = Vector2.zero;
		public Vector2 delta { get; set; } = Vector2.zero;
		public int button { get; set; }
		public int clickCount { get; set; }
		public KeyCode keyCode { get; set; } = KeyCode.None;
		public char character { get; set; }
		public string? commandName { get; set; }
		public EventModifiers modifiers { get; set; }
		public bool shift => (modifiers & EventModifiers.Shift) != 0;
		public bool control => (modifiers & EventModifiers.Control) != 0;
		public bool alt => (modifiers & EventModifiers.Alt) != 0;
		public bool command => (modifiers & EventModifiers.Command) != 0;
		public bool isKey => type == EventType.KeyDown || type == EventType.KeyUp;
		public bool isMouse => type == EventType.MouseDown || type == EventType.MouseUp
			|| type == EventType.MouseMove || type == EventType.MouseDrag;
		public bool isScrollWheel => type == EventType.ScrollWheel;
		public bool used { get; private set; }

		public void Use()
		{
			used = true;
			type = EventType.Used;
		}

		public static Event KeyboardEvent(string key) => new Event { type = EventType.KeyDown };
		public static bool PopEvent(Event outEvent) => false;
		public static bool KeyboardEvent(KeyCode key) => false;

		public static void RefreshInput()
		{
			Event e = current;
			e.used = false;
			Vector2 mouse = (Vector2)(Input.mousePosition);
			e.mousePosition = new Vector2(mouse.x, Screen.height - mouse.y);
			if (Input.GetMouseButtonDown(0))
			{
				e.type = EventType.MouseDown;
				e.button = 0;
			}
			else if (Input.GetMouseButtonUp(0))
			{
				e.type = EventType.MouseUp;
				e.button = 0;
			}
			else if (Input.GetMouseButtonDown(1))
			{
				e.type = EventType.MouseDown;
				e.button = 1;
			}
			else if (Input.GetMouseButtonUp(1))
			{
				e.type = EventType.MouseUp;
				e.button = 1;
			}
			else
			{
				e.type = EventType.Layout;
				e.button = 0;
			}
		}
	}
}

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

namespace UnityEngine
{
	/// <summary>
	/// Managed implementation of Unity's JsonUtility backed by
	/// System.Text.Json. Public fields are included to match Unity's
	/// serialization model.
	/// </summary>
	public static class JsonUtility
	{
		private static readonly JsonSerializerOptions _options = new JsonSerializerOptions
		{
			IncludeFields = true,
			PropertyNameCaseInsensitive = true,
			NumberHandling = JsonNumberHandling.AllowReadingFromString,
			ReadCommentHandling = JsonCommentHandling.Skip,
			AllowTrailingCommas = true
		};

		public static string ToJson(object obj)
		{
			return ToJson(obj, false);
		}

		public static string ToJson(object obj, bool prettyPrint)
		{
			if (obj == null)
			{
				return "{}";
			}
			if (!prettyPrint)
			{
				return JsonSerializer.Serialize(obj, obj.GetType(), _options);
			}
			JsonSerializerOptions prettyOptions = new JsonSerializerOptions(_options)
			{
				WriteIndented = true
			};
			return JsonSerializer.Serialize(obj, obj.GetType(), prettyOptions);
		}

		public static T FromJson<T>(string json)
		{
			if (string.IsNullOrWhiteSpace(json))
			{
				return CreateDefault<T>();
			}
			try
			{
				T? result = JsonSerializer.Deserialize<T>(json, _options);
				return result != null ? result : CreateDefault<T>();
			}
			catch (Exception e)
			{
				Debug.LogError("JsonUtility.FromJson failed: " + e.Message);
				return CreateDefault<T>();
			}
		}

		public static object? FromJson(string json, Type type)
		{
			if (string.IsNullOrWhiteSpace(json) || type == null)
			{
				return null;
			}
			try
			{
				return JsonSerializer.Deserialize(json, type, _options);
			}
			catch (Exception e)
			{
				Debug.LogError("JsonUtility.FromJson failed: " + e.Message);
				return null;
			}
		}

		public static void FromJsonOverwrite(string json, object objectToOverwrite)
		{
			if (objectToOverwrite == null || string.IsNullOrWhiteSpace(json))
			{
				return;
			}
			try
			{
				Type type = objectToOverwrite.GetType();
				object? parsed = JsonSerializer.Deserialize(json, type, _options);
				if (parsed == null)
				{
					return;
				}
				for (Type? current = type; current != null && current != typeof(object); current = current.BaseType)
				{
					FieldInfo[] fields = current.GetFields(BindingFlags.Instance | BindingFlags.Public | BindingFlags.NonPublic | BindingFlags.DeclaredOnly);
					foreach (FieldInfo field in fields)
					{
						if (field.IsInitOnly || field.IsLiteral)
						{
							continue;
						}
						field.SetValue(objectToOverwrite, field.GetValue(parsed));
					}
				}
			}
			catch (Exception e)
			{
				Debug.LogError("JsonUtility.FromJsonOverwrite failed: " + e.Message);
			}
		}

		private static T CreateDefault<T>()
		{
			try
			{
				return Activator.CreateInstance<T>();
			}
			catch (Exception)
			{
				return default!;
			}
		}
	}
}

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
