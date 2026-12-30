using System;
using System.Collections.Generic;
using System.Threading.Tasks;
using UnityEngine;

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
