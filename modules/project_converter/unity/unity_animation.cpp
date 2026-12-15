/**************************************************************************/
/*  unity_animation.cpp                                                   */
/**************************************************************************/
/*                         This file is part of:                          */
/*                             REDOT ENGINE                               */
/*                        https://redotengine.org                         */
/**************************************************************************/
/* Copyright (c) 2024-present Redot Engine contributors                   */
/*                                          (see REDOT_AUTHORS.md)        */
/* Copyright (c) 2014-present Godot Engine contributors (see AUTHORS.md). */
/* Copyright (c) 2007-2014 Juan Linietsky, Ariel Manzur.                  */
/*                                                                        */
/* Permission is hereby granted, free of charge, to any person obtaining  */
/* a copy of this software and associated documentation files (the        */
/* "Software"), to deal in the Software without restriction, including    */
/* without limitation the rights to use, copy, modify, merge, publish,    */
/* distribute, sublicense, and/or sell copies of the Software, and to     */
/* permit persons to whom the Software is furnished to do so, subject to  */
/* the following conditions:                                              */
/*                                                                        */
/* The above copyright notice and this permission notice shall be         */
/* included in all copies or substantial portions of the Software.        */
/*                                                                        */
/* THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND,        */
/* EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF     */
/* MERCHANTABILITY, FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. */
/* IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY   */
/* CLAIM, DAMAGES OR OTHER LIABILITY, WHETHER IN AN ACTION OF CONTRACT,   */
/* TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE      */
/* SOFTWARE OR THE USE OR OTHER DEALINGS IN THE SOFTWARE.                 */
/**************************************************************************/

#include "unity_animation.h"

#include "core/io/file_access.h"
#include "scene/resources/animation.h"
#include "unity_yaml.h"

#include "core/templates/hash_set.h"

namespace {

constexpr int UNITY_CLASS_ANIMATION_CLIP = 74;

Vector3 _to_vector3(const Variant &p_value) {
	if (p_value.get_type() == Variant::VECTOR3) {
		return p_value;
	}
	if (p_value.get_type() == Variant::DICTIONARY) {
		const Dictionary dict = p_value;
		return Vector3(
				UnityYaml::get_number(dict, "x"),
				UnityYaml::get_number(dict, "y"),
				UnityYaml::get_number(dict, "z"));
	}
	return Vector3();
}

Quaternion _to_quaternion(const Variant &p_value) {
	if (p_value.get_type() == Variant::DICTIONARY) {
		const Dictionary dict = p_value;
		return Quaternion(
				UnityYaml::get_number(dict, "x"),
				UnityYaml::get_number(dict, "y"),
				UnityYaml::get_number(dict, "z"),
				UnityYaml::get_number(dict, "w"));
	}
	return Quaternion();
}

// Unity is left handed, Redot right handed: mirror X on positions and on the
// quaternion's Y/Z components, exactly like the scene builder does.
Vector3 _to_redot_position(const Vector3 &p_unity) {
	return Vector3(-p_unity.x, p_unity.y, p_unity.z);
}

Quaternion _to_redot_rotation(const Quaternion &p_unity) {
	Quaternion result(p_unity.x, -p_unity.y, -p_unity.z, p_unity.w);
	if (Math::is_zero_approx(result.length_squared())) {
		return Quaternion();
	}
	return result.normalized();
}

struct ScalarCurve {
	Vector<double> times;
	Vector<double> values;
};

struct CurveChannel {
	ScalarCurve axis[4];
	bool present[4] = { false, false, false, false };
};

double _sample_curve(const ScalarCurve &p_curve, double p_time) {
	const int count = p_curve.times.size();
	if (count == 0) {
		return 0.0;
	}
	if (p_time <= p_curve.times[0]) {
		return p_curve.values[0];
	}
	if (p_time >= p_curve.times[count - 1]) {
		return p_curve.values[count - 1];
	}
	for (int i = 1; i < count; i++) {
		if (p_time <= p_curve.times[i]) {
			const double span = p_curve.times[i] - p_curve.times[i - 1];
			const double weight = span > 0.0 ? (p_time - p_curve.times[i - 1]) / span : 0.0;
			return p_curve.values[i - 1] + (p_curve.values[i] - p_curve.values[i - 1]) * weight;
		}
	}
	return p_curve.values[count - 1];
}

void _merge_times(const ScalarCurve &p_curve, Vector<double> &r_times) {
	for (int i = 0; i < p_curve.times.size(); i++) {
		if (!r_times.has(p_curve.times[i])) {
			r_times.push_back(p_curve.times[i]);
		}
	}
}

// Keyframe arrays are `{time, value}` dictionaries. Reading them through this
// helper keeps the call sites about animation rather than YAML.
void _read_vector_keys(const Variant &p_keys, Vector<double> &r_times, Vector<Vector3> &r_values) {
	if (p_keys.get_type() != Variant::ARRAY) {
		return;
	}
	const Array keys = p_keys;
	for (int i = 0; i < keys.size(); i++) {
		const Variant &entry = keys[i];
		if (entry.get_type() != Variant::DICTIONARY) {
			continue;
		}
		const Dictionary key = entry;
		r_times.push_back(UnityYaml::get_number(key, "time"));
		r_values.push_back(_to_vector3(key.get("value", Variant())));
	}
}

void _read_quaternion_keys(const Variant &p_keys, Vector<double> &r_times, Vector<Quaternion> &r_values) {
	if (p_keys.get_type() != Variant::ARRAY) {
		return;
	}
	const Array keys = p_keys;
	for (int i = 0; i < keys.size(); i++) {
		const Variant &entry = keys[i];
		if (entry.get_type() != Variant::DICTIONARY) {
			continue;
		}
		const Dictionary key = entry;
		r_times.push_back(UnityYaml::get_number(key, "time"));
		r_values.push_back(_to_quaternion(key.get("value", Variant())));
	}
}

} // namespace

UnityAnimationConverter::Result UnityAnimationConverter::convert_clip(const String &p_path) {
	Result result;

	Vector<UnityYamlDocument> documents;
	if (UnityYaml::parse_file(p_path, documents) != OK) {
		result.warnings.push_back(vformat("Could not parse animation clip '%s'.", p_path.get_file()));
		return result;
	}

	const UnityYamlDocument *clip = nullptr;
	for (const UnityYamlDocument &document : documents) {
		if (document.class_id == UNITY_CLASS_ANIMATION_CLIP) {
			clip = &document;
			break;
		}
	}
	if (!clip) {
		result.warnings.push_back(vformat("'%s' does not contain an AnimationClip.", p_path.get_file()));
		return result;
	}

	result.name = clip->body.get("m_Name", p_path.get_file().get_basename());
	const double sample_rate = UnityYaml::get_number(clip->body, "m_SampleRate", 60.0);

	bool loop = false;
	const Variant settings_value = clip->body.get("m_AnimationClipSettings", Variant());
	if (settings_value.get_type() == Variant::DICTIONARY) {
		const Dictionary settings = settings_value;
		loop = UnityYaml::get_bool(settings, "loopTime", false);
	}

	Ref<Animation> animation;
	animation.instantiate();
	if (sample_rate > 0.0) {
		animation->set_step(1.0 / sample_rate);
	}
	animation->set_loop_mode(loop ? Animation::LOOP_LINEAR : Animation::LOOP_NONE);

	double length = 0.0;
	int track_count = 0;
	HashSet<String> used_tracks;

	auto add_transform_track = [&](const String &p_path_key, Animation::TrackType p_type, const String &p_type_key) -> int {
		const String track_key = p_path_key + "|" + p_type_key;
		if (used_tracks.has(track_key)) {
			return -1;
		}
		used_tracks.insert(track_key);
		const int track = animation->add_track(p_type);
		animation->track_set_path(track, p_path_key.is_empty() ? NodePath(".") : NodePath(p_path_key));
		track_count++;
		return track;
	};

	// Position, rotation and scale curves are stored as whole vectors in older
	// Unity versions and as per-axis float curves in newer ones. Both are read
	// into the same tracks.
	const struct {
		const char *key;
		Animation::TrackType type;
		const char *type_key;
	} vector_curves[] = {
		{ "m_PositionCurves", Animation::TYPE_POSITION_3D, "position" },
		{ "m_RotationCurves", Animation::TYPE_ROTATION_3D, "rotation" },
		{ "m_ScaleCurves", Animation::TYPE_SCALE_3D, "scale" },
	};

	for (const auto &curve_type : vector_curves) {
		const Variant curves_value = clip->body.get(curve_type.key, Variant());
		if (curves_value.get_type() != Variant::ARRAY) {
			continue;
		}
		const Array curves = curves_value;
		for (int i = 0; i < curves.size(); i++) {
			const Variant &entry = curves[i];
			if (entry.get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Dictionary curve_entry = entry;
			const String path = curve_entry.get("path", String());
			const Variant curve_value = curve_entry.get("curve", Variant());
			if (curve_value.get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Dictionary curve = curve_value;
			const int track = add_transform_track(path, curve_type.type, curve_type.type_key);
			if (track == -1) {
				continue;
			}
			if (curve_type.type == Animation::TYPE_ROTATION_3D) {
				Vector<double> times;
				Vector<Quaternion> values;
				_read_quaternion_keys(curve.get("m_Curve", Variant()), times, values);
				for (int k = 0; k < times.size(); k++) {
					animation->rotation_track_insert_key(track, times[k], _to_redot_rotation(values[k]));
					length = MAX(length, times[k]);
				}
			} else {
				Vector<double> times;
				Vector<Vector3> values;
				_read_vector_keys(curve.get("m_Curve", Variant()), times, values);
				for (int k = 0; k < times.size(); k++) {
					const Vector3 value = curve_type.type == Animation::TYPE_POSITION_3D ? _to_redot_position(values[k]) : values[k];
					if (curve_type.type == Animation::TYPE_POSITION_3D) {
						animation->position_track_insert_key(track, times[k], value);
					} else {
						animation->scale_track_insert_key(track, times[k], value);
					}
					length = MAX(length, times[k]);
				}
			}
		}
	}

	// Per-axis float curves, grouped by animated node and property.
	HashMap<String, CurveChannel> channels;
	HashSet<String> unsupported_attributes;
	const char *const float_curve_keys[] = { "m_FloatCurves", "m_EditorCurves" };
	for (const char *curve_key : float_curve_keys) {
		const Variant curves_value = clip->body.get(curve_key, Variant());
		if (curves_value.get_type() != Variant::ARRAY) {
			continue;
		}
		const Array curves = curves_value;
		for (int i = 0; i < curves.size(); i++) {
			const Variant &entry = curves[i];
			if (entry.get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Dictionary curve_entry = entry;
			const String attribute = curve_entry.get("attribute", String());
			const String path = curve_entry.get("path", String());
			if (attribute.is_empty()) {
				continue;
			}
			int axis = -1;
			const String suffix = attribute.substr(attribute.length() - 2);
			if (suffix == ".x") {
				axis = 0;
			} else if (suffix == ".y") {
				axis = 1;
			} else if (suffix == ".z") {
				axis = 2;
			} else if (suffix == ".w") {
				axis = 3;
			}
			if (axis == -1) {
				unsupported_attributes.insert(attribute);
				continue;
			}
			const String base = attribute.substr(0, attribute.length() - 2);
			const Variant curve_value = curve_entry.get("curve", Variant());
			if (curve_value.get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Array keys = Dictionary(curve_value).get("m_Curve", Variant());
			if (keys.is_empty()) {
				continue;
			}
			const String group_key = path + "|" + base;
			CurveChannel &channel = channels[group_key];
			for (int k = 0; k < keys.size(); k++) {
				const Variant &key_value = keys[k];
				if (key_value.get_type() != Variant::DICTIONARY) {
					continue;
				}
				const Dictionary key = key_value;
				channel.axis[axis].times.push_back(UnityYaml::get_number(key, "time"));
				channel.axis[axis].values.push_back(UnityYaml::get_number(key, "value"));
			}
			channel.present[axis] = !channel.axis[axis].times.is_empty();
		}
	}

	for (const KeyValue<String, CurveChannel> &entry : channels) {
		const Vector<String> parts = entry.key.split("|");
		const String path = parts[0];
		const String base = parts[1];
		const CurveChannel &channel = entry.value;

		Vector<double> times;
		for (int axis = 0; axis < 4; axis++) {
			if (channel.present[axis]) {
				_merge_times(channel.axis[axis], times);
			}
		}
		if (times.is_empty()) {
			continue;
		}
		times.sort();

		const bool is_position = base == "m_LocalPosition";
		const bool is_scale = base == "m_LocalScale";
		const bool is_rotation = base == "m_LocalRotation";
		const bool is_euler = base == "m_LocalEulerAnglesRaw" || base == "localEulerAnglesRaw" || base == "m_LocalEulerAngles";
		if (!is_position && !is_scale && !is_rotation && !is_euler) {
			unsupported_attributes.insert(base);
			continue;
		}

		if (is_position || is_scale) {
			const int track = add_transform_track(path, is_position ? Animation::TYPE_POSITION_3D : Animation::TYPE_SCALE_3D, is_position ? "position" : "scale");
			if (track == -1) {
				continue;
			}
			for (int k = 0; k < times.size(); k++) {
				Vector3 value(
						channel.present[0] ? _sample_curve(channel.axis[0], times[k]) : 0.0,
						channel.present[1] ? _sample_curve(channel.axis[1], times[k]) : 0.0,
						channel.present[2] ? _sample_curve(channel.axis[2], times[k]) : 0.0);
				if (is_position) {
					value = _to_redot_position(value);
					animation->position_track_insert_key(track, times[k], value);
				} else {
					animation->scale_track_insert_key(track, times[k], value);
				}
				length = MAX(length, times[k]);
			}
			continue;
		}

		const int track = add_transform_track(path, Animation::TYPE_ROTATION_3D, "rotation");
		if (track == -1) {
			continue;
		}
		for (int k = 0; k < times.size(); k++) {
			Quaternion rotation;
			if (is_euler) {
				const Vector3 euler(
						Math::deg_to_rad(channel.present[0] ? _sample_curve(channel.axis[0], times[k]) : 0.0),
						Math::deg_to_rad(channel.present[1] ? _sample_curve(channel.axis[1], times[k]) : 0.0),
						Math::deg_to_rad(channel.present[2] ? _sample_curve(channel.axis[2], times[k]) : 0.0));
				rotation = Quaternion(Basis::from_euler(euler, EulerOrder::ZXY));
			} else {
				rotation = Quaternion(
						channel.present[0] ? _sample_curve(channel.axis[0], times[k]) : 0.0,
						channel.present[1] ? _sample_curve(channel.axis[1], times[k]) : 0.0,
						channel.present[2] ? _sample_curve(channel.axis[2], times[k]) : 0.0,
						channel.present[3] ? _sample_curve(channel.axis[3], times[k]) : 1.0);
			}
			animation->rotation_track_insert_key(track, times[k], _to_redot_rotation(rotation));
			length = MAX(length, times[k]);
		}
	}

	Vector<String> details;
	for (const String &attribute : unsupported_attributes) {
		details.push_back(attribute);
	}
	if (!details.is_empty()) {
		result.warnings.push_back(vformat("Animation clip '%s' animates %d propert%s that are not converted (transform curves are kept): %s.",
				result.name, details.size(), details.size() == 1 ? "y" : "ies", String(", ").join(details)));
	}

	const Variant events_value = clip->body.get("m_Events", Variant());
	if (events_value.get_type() == Variant::ARRAY && !Array(events_value).is_empty()) {
		result.warnings.push_back(vformat("Animation clip '%s' has animation events; they were not converted to method tracks.", result.name));
	}

	animation->set_length(length > 0.0 ? length : 0.0);
	result.animation = animation;
	result.length = animation->get_length();
	result.track_count = track_count;
	return result;
}
