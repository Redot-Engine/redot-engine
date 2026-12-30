using System;
using System.Collections.Generic;
using UnityEngine;
using UnityEngine.Playables;

namespace UnityEngine.Timeline
{
	public class TimelineClip
	{
		public object? asset { get; set; }
		public string displayName { get; set; } = "";
		public double start { get; set; }
		public double duration { get; set; }
		public double end => start + duration;
		public double clipIn { get; set; }
		public double timeScale { get; set; } = 1.0;
		public AnimationCurve? curves { get; set; }
		public TimelineAsset? parentTrack { get; set; }
		public int displayIndex { get; set; }
	}

	public partial class TimelineAsset : ScriptableObject
	{
		public enum MediaType
		{
			Animation = 0,
			Audio = 1,
			Texture = 2,
			Script = 3,
			Hybrid = 4,
			Group = 5,
			Activation = 6,
			Control = 7
		}

		public double duration => 0.0;
		public double fixedDuration => 0.0;
		public double editorSettings => 0.0;

		public IEnumerable<TrackAsset> GetOutputTracks() => Array.Empty<TrackAsset>();
		public IEnumerable<TrackAsset> GetRootTracks() => Array.Empty<TrackAsset>();
		public void CreateTrack(Type type, TrackAsset? parent = null) { }
		public void DeleteClip(TimelineClip clip) { }
		public TrackAsset? CreateTrack<T>(TrackAsset? parent = null) where T : TrackAsset => null;
	}

	public abstract partial class TrackAsset : PlayableAsset
	{
		public string name { get; set; } = "";
		public bool locked { get; set; }
		public bool muted { get; set; }
		public TimelineAsset? parent { get; set; }

		public virtual Playable CreateTrackMixer(PlayableGraph graph, GameObject go, int inputCount) => default;
		public virtual Playable CreateMixer(PlayableGraph graph, GameObject go, int inputCount) => CreateTrackMixer(graph, go, inputCount);
		public IEnumerable<TimelineClip> GetClips() => Array.Empty<TimelineClip>();
		public TimelineClip CreateClip<T>() where T : PlayableAsset, new() => new TimelineClip { asset = new T() };
		public TimelineClip CreateDefaultClip() => new TimelineClip();
		public IEnumerable<TrackAsset> GetChildTracks() => Array.Empty<TrackAsset>();
		public void AddClip(TimelineClip clip, double start, double duration) { }
	}

	public interface IPropertyPreview
	{
		void GatherProperties(PlayableDirector director, IPropertyCollector driver);
	}

	public interface ITimeControl
	{
		void SetTime(double time);
		void OnControlTimeStart();
		void OnControlTimeStop();
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class TrackClipTypeAttribute : Attribute
	{
		public readonly Type inspectedType;
		public readonly bool allowAutoCreate;

		public TrackClipTypeAttribute(Type clipClass, bool allowAutoCreate = false)
		{
			inspectedType = clipClass;
			this.allowAutoCreate = allowAutoCreate;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = false)]
	public sealed class TrackMediaTypeAttribute : Attribute
	{
		public readonly TimelineAsset.MediaType mediaType;

		public TrackMediaTypeAttribute(TimelineAsset.MediaType mode)
		{
			mediaType = mode;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = true)]
	public sealed class TrackBindingTypeAttribute : Attribute
	{
		public readonly Type type;
		public readonly bool allowMultiple;

		public TrackBindingTypeAttribute(Type type, bool allowMultiple = false)
		{
			this.type = type;
			this.allowMultiple = allowMultiple;
		}
	}

	[AttributeUsage(AttributeTargets.Class, AllowMultiple = false)]
	public sealed class TrackColorAttribute : Attribute
	{
		public readonly Color color;

		public TrackColorAttribute(float r, float g, float b)
		{
			color = new Color(r, g, b, 1f);
		}
	}
}
