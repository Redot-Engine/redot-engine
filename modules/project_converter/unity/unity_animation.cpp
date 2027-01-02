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
#include "scene/animation/animation_blend_tree.h"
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
		result.warnings.push_back(vformat("Animation clip '%s' animates %d unsupported %s that are not converted (transform curves are kept): %s.",
				result.name, details.size(), details.size() == 1 ? "property" : "properties", String(", ").join(details)));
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

namespace {

constexpr int UNITY_CLASS_ANIMATOR_CONTROLLER = 91;
constexpr int UNITY_CLASS_ANIMATOR_STATE_TRANSITION = 1101;
constexpr int UNITY_CLASS_ANIMATOR_STATE = 1102;
constexpr int UNITY_CLASS_ANIMATOR_STATE_MACHINE = 1107;
constexpr int UNITY_CLASS_ANIMATOR_BLEND_TREE = 206;

// Unity parameter types, used to tell bools and triggers from numbers.
enum UnityAnimatorParameterType {
	UNITY_ANIMATOR_PARAMETER_FLOAT = 1,
	UNITY_ANIMATOR_PARAMETER_INT = 3,
	UNITY_ANIMATOR_PARAMETER_BOOL = 4,
	UNITY_ANIMATOR_PARAMETER_TRIGGER = 9,
};

String _sanitize_state_name(const String &p_name) {
	String name = p_name.strip_edges();
	if (name.is_empty()) {
		name = "State";
	}
	// `/` separates grouped state machines, so it cannot appear in a name.
	name = name.replace("/", "_").replace("\\", "_");
	return name;
}

String _number_literal(double p_value) {
	if (Math::is_equal_approx(p_value, Math::round(p_value))) {
		return itos((int64_t)Math::round(p_value));
	}
	return String::num(p_value, 4);
}

struct ControllerBuilder {
	HashMap<int64_t, const UnityYamlDocument *> documents;
	HashMap<String, int> parameter_types;
	HashSet<String> used_names;
	HashSet<String> warnings;
	Vector<String> warning_list;
	HashSet<String> numeric_parameter_set;
	Vector<String> numeric_parameter_list;
	HashMap<String, String> clips;
	int state_count = 0;
	String path;

	void warn(const String &p_message) {
		if (warnings.has(p_message)) {
			return;
		}
		warnings.insert(p_message);
		warning_list.push_back(p_message);
	}

	void note_numeric_parameter(const String &p_name) {
		if (!numeric_parameter_set.has(p_name)) {
			numeric_parameter_set.insert(p_name);
			numeric_parameter_list.push_back(p_name);
		}
	}

	const UnityYamlDocument *_document(int64_t p_id) const {
		const UnityYamlDocument *const *found = documents.getptr(p_id);
		return found ? *found : nullptr;
	}

	String _unique_name(const String &p_name) {
		const String base = _sanitize_state_name(p_name);
		String name = base;
		int suffix = 2;
		while (used_names.has(name)) {
			name = vformat("%s_%d", base, suffix++);
		}
		used_names.insert(name);
		return name;
	}

	// Unity conditions describe when a transition may be taken. Redot state
	// machines have the same idea through advance conditions/expressions.
	String _condition_expression(const String &p_name, int p_mode, double p_threshold) {
		const int type = parameter_types.has(p_name) ? parameter_types[p_name] : UNITY_ANIMATOR_PARAMETER_FLOAT;
		const bool is_bool = type == UNITY_ANIMATOR_PARAMETER_BOOL || type == UNITY_ANIMATOR_PARAMETER_TRIGGER;
		if (!is_bool || (p_mode != 1 && p_mode != 2)) {
			note_numeric_parameter(p_name);
		}
		const String parameter = vformat("get_parameter(\"parameters/%s\")", p_name);
		switch (p_mode) {
			case 1: // If
				return is_bool ? p_name : vformat("bool(%s)", parameter);
			case 2: // If Not
				return vformat("not %s", p_name);
			case 3: // Greater
				return vformat("%s > %s", parameter, _number_literal(p_threshold));
			case 4: // Less
				return vformat("%s < %s", parameter, _number_literal(p_threshold));
			case 6: // Equals
				return vformat("int(%s) == %s", parameter, _number_literal(p_threshold));
			case 7: // Not Equal
				return vformat("int(%s) != %s", parameter, _number_literal(p_threshold));
			default:
				return String();
		}
	}

	Ref<AnimationNodeStateMachineTransition> _make_transition(const Dictionary &p_body) {
		Ref<AnimationNodeStateMachineTransition> transition;
		transition.instantiate();

		const double duration = UnityYaml::get_number(p_body, "m_TransitionDuration", 0.0);
		transition->set_xfade_time((float)MAX(0.0, duration));

		const bool has_exit_time = UnityYaml::get_bool(p_body, "m_HasExitTime", false);
		const double exit_time = UnityYaml::get_number(p_body, "m_ExitTime", 1.0);
		if (has_exit_time) {
			transition->set_switch_mode(AnimationNodeStateMachineTransition::SWITCH_MODE_AT_END);
			if (exit_time < 0.999) {
				warn(vformat("Animation transitions with an exit time below the clip end (%.2f) become end-of-animation transitions.", exit_time));
			}
		} else {
			transition->set_switch_mode(AnimationNodeStateMachineTransition::SWITCH_MODE_IMMEDIATE);
		}

		Vector<String> conditions;
		const Variant conditions_value = p_body.get("m_Conditions", Variant());
		if (conditions_value.get_type() == Variant::ARRAY) {
			const Array condition_array = conditions_value;
			for (int i = 0; i < condition_array.size(); i++) {
				if (condition_array[i].get_type() != Variant::DICTIONARY) {
					continue;
				}
				const Dictionary condition = condition_array[i];
				const String name = condition.get("m_ConditionEvent", String());
				if (name.is_empty()) {
					continue;
				}
				const int mode = (int)UnityYaml::get_int(condition, "m_ConditionMode", 1);
				const double threshold = UnityYaml::get_number(condition, "m_EventTreshold",
						UnityYaml::get_number(condition, "m_EventThreshold", 0.0));
				const String expression = _condition_expression(name, mode, threshold);
				if (!expression.is_empty()) {
					conditions.push_back(expression);
				}
				if (mode == 1 && parameter_types.get(name) == UNITY_ANIMATOR_PARAMETER_TRIGGER) {
					warn(vformat("Animator trigger '%s' becomes a bool parameter; reset `parameters/%s` after the transition fires.", name, name));
				}
			}
		} else {
			// Older Unity versions store a single condition directly on the transition.
			const String name = p_body.get("m_ConditionEvent", String());
			if (!name.is_empty()) {
				const int mode = (int)UnityYaml::get_int(p_body, "m_ConditionMode", 1);
				const double threshold = UnityYaml::get_number(p_body, "m_EventTreshold",
						UnityYaml::get_number(p_body, "m_EventThreshold", 0.0));
				const String expression = _condition_expression(name, mode, threshold);
				if (!expression.is_empty()) {
					conditions.push_back(expression);
				}
			}
		}

		if (conditions.size() == 1 && !conditions[0].contains("get_parameter")) {
			// A plain bool is exactly what advance_condition expects, and it
			// also makes the parameter show up in the AnimationTree.
			transition->set_advance_condition(conditions[0]);
			transition->set_advance_mode(AnimationNodeStateMachineTransition::ADVANCE_MODE_AUTO);
		} else if (!conditions.is_empty()) {
			transition->set_advance_expression(String(" and ").join(conditions));
			transition->set_advance_mode(AnimationNodeStateMachineTransition::ADVANCE_MODE_AUTO);
		} else if (has_exit_time) {
			transition->set_advance_mode(AnimationNodeStateMachineTransition::ADVANCE_MODE_AUTO);
		} else {
			// Unconditional transitions without an exit time would fire
			// immediately, so they stay disabled until something travels.
			transition->set_advance_mode(AnimationNodeStateMachineTransition::ADVANCE_MODE_DISABLED);
			warn("An animation transition has no condition and no exit time; it is kept but will not trigger automatically.");
		}
		return transition;
	}

	Ref<AnimationNodeStateMachine> _build_state_machine(int64_t p_id, const String &p_prefix, String &r_name) {
		const UnityYamlDocument *document = _document(p_id);
		if (!document || document->class_id != UNITY_CLASS_ANIMATOR_STATE_MACHINE) {
			return Ref<AnimationNodeStateMachine>();
		}
		const Dictionary body = document->body;
		const String machine_name = body.get("m_Name", String("State Machine"));
		r_name = _unique_name(machine_name);

		Ref<AnimationNodeStateMachine> machine;
		machine.instantiate();

		Vector<String> local_states;
		HashMap<int64_t, String> state_names;

		Array states;
		const Variant child_states = body.get("m_ChildStates", Variant());
		if (child_states.get_type() == Variant::ARRAY) {
			states = child_states;
		} else {
			states = Array(body.get("m_States", Array()));
		}
		for (int i = 0; i < states.size(); i++) {
			if (states[i].get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Dictionary entry = states[i];
			int64_t state_id = UnityYaml::ref_file_id(entry.get("m_State", Variant()));
			const UnityYamlDocument *state_document = state_id != 0 ? _document(state_id) : nullptr;
			Dictionary state_body = state_document ? state_document->body : entry;
			if (state_document && state_document->class_id != UNITY_CLASS_ANIMATOR_STATE) {
				continue;
			}

			const String state_name = _unique_name(p_prefix + String(state_body.get("m_Name", vformat("State %d", i + 1))));
			const Vector3 state_position = UnityYaml::get_vector3(entry, "m_Position", Vector3());
			const Vector2 position(state_position.x, state_position.y);

			const Variant motion = state_body.get("m_Motion", Variant());
			const String clip_guid = UnityYaml::ref_guid(motion);
			const String clip_name = UnityAnimationConverter::animation_name_for_clip(clip_guid);
			if (!clip_name.is_empty()) {
				clips[clip_name] = clip_guid;
			} else {
				const int64_t motion_id = UnityYaml::ref_file_id(motion);
				if (motion_id != 0 && _document(motion_id) && _document(motion_id)->class_id == UNITY_CLASS_ANIMATOR_BLEND_TREE) {
					warn("Unity blend tree states are not converted; the state has no motion.");
				} else if (motion_id == 0 && clip_guid.is_empty()) {
					warn(vformat("Animator state '%s' has no motion; it is kept as an empty state.", String(state_body.get("m_Name", String()))));
				}
			}

			Ref<AnimationNodeAnimation> animation_node;
			animation_node.instantiate();
			if (!clip_name.is_empty()) {
				animation_node->set_animation(clip_name);
			}
			machine->add_node(state_name, animation_node, position);
			state_count++;
			local_states.push_back(state_name);
			if (state_id != 0) {
				state_names[state_id] = state_name;
			}
		}

		Array child_machines = body.get("m_ChildStateMachines", Array());
		for (int i = 0; i < child_machines.size(); i++) {
			if (child_machines[i].get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Dictionary entry = child_machines[i];
			const int64_t child_id = UnityYaml::ref_file_id(entry.get("m_StateMachine", Variant()));
			const UnityYamlDocument *child_document = _document(child_id);
			if (!child_document) {
				continue;
			}
			const String child_machine_name = child_document->body.get("m_Name", String("State Machine"));
			String child_name;
			const String child_prefix = p_prefix + _sanitize_state_name(child_machine_name) + "_";
			Ref<AnimationNodeStateMachine> child = _build_state_machine(child_id, child_prefix, child_name);
			if (child.is_valid()) {
				const Vector3 child_position = UnityYaml::get_vector3(entry, "m_Position", Vector3());
				const Vector2 position(child_position.x, child_position.y);
				machine->add_node(child_name, child, position);
			}
		}

		// Redot state machines enter through a Start node, Unity through its
		// default state, so the two are connected explicitly.
		const int64_t default_id = UnityYaml::ref_file_id(body.get("m_DefaultState", Variant()));
		String default_name;
		if (default_id != 0 && state_names.has(default_id)) {
			default_name = state_names[default_id];
		} else if (!local_states.is_empty()) {
			default_name = local_states[0];
		}
		if (!default_name.is_empty()) {
			Ref<AnimationNodeStateMachineTransition> start_transition;
			start_transition.instantiate();
			start_transition->set_advance_mode(AnimationNodeStateMachineTransition::ADVANCE_MODE_AUTO);
			machine->add_transition("Start", default_name, start_transition);
		}

		// Transitions are stored on the state they leave.
		HashSet<String> transition_pairs;
		auto add_transition_once = [&](const String &p_from, const String &p_to, Ref<AnimationNodeStateMachineTransition> p_transition) {
			const String pair = p_from + "\n" + p_to;
			if (transition_pairs.has(pair)) {
				warn(vformat("Multiple Unity transitions from '%s' to '%s' were merged into one; additional condition sets need manual porting.", p_from, p_to));
				return;
			}
			transition_pairs.insert(pair);
			machine->add_transition(p_from, p_to, p_transition);
		};
		for (const KeyValue<int64_t, String> &entry : state_names) {
			const UnityYamlDocument *state_document = _document(entry.key);
			if (!state_document) {
				continue;
			}
			const Array transitions = state_document->body.get("m_Transitions", Array());
			for (int i = 0; i < transitions.size(); i++) {
				const int64_t transition_id = UnityYaml::ref_file_id(transitions[i]);
				const UnityYamlDocument *transition_document = _document(transition_id);
				if (!transition_document || transition_document->class_id != UNITY_CLASS_ANIMATOR_STATE_TRANSITION) {
					continue;
				}
				const Dictionary transition_body = transition_document->body;
				const int64_t destination_id = UnityYaml::ref_file_id(transition_body.get("m_DstState", Variant()));
				if (destination_id == 0 || !state_names.has(destination_id)) {
					// Exit/state-machine transitions have no plain destination.
					if (UnityYaml::ref_file_id(transition_body.get("m_DstStateMachine", Variant())) != 0) {
						warn("Animation transitions into sub-state machines are not converted.");
					}
					continue;
				}
				add_transition_once(entry.value, state_names[destination_id], _make_transition(transition_body));
			}
		}

		// Unity's Any State transitions apply to every state in the machine.
		const Array any_transitions = body.get("m_AnyStateTransitions", Array());
		for (int i = 0; i < any_transitions.size(); i++) {
			const int64_t transition_id = UnityYaml::ref_file_id(any_transitions[i]);
			const UnityYamlDocument *transition_document = _document(transition_id);
			if (!transition_document || transition_document->class_id != UNITY_CLASS_ANIMATOR_STATE_TRANSITION) {
				continue;
			}
			const Dictionary transition_body = transition_document->body;
			const int64_t destination_id = UnityYaml::ref_file_id(transition_body.get("m_DstState", Variant()));
			if (destination_id == 0 || !state_names.has(destination_id)) {
				continue;
			}
			for (const String &state_name : local_states) {
				if (state_name == state_names[destination_id]) {
					continue;
				}
				add_transition_once(state_name, state_names[destination_id], _make_transition(transition_body));
			}
		}

		return machine;
	}
};

} // namespace

String UnityAnimationConverter::animation_name_for_clip(const String &p_clip_guid) {
	if (p_clip_guid.is_empty()) {
		return String();
	}
	return "clip_" + p_clip_guid.substr(0, MIN(8, p_clip_guid.length())).to_lower();
}

UnityAnimationConverter::ControllerResult UnityAnimationConverter::convert_controller(const String &p_path) {
	ControllerResult result;

	Vector<UnityYamlDocument> documents;
	if (UnityYaml::parse_file(p_path, documents) != OK) {
		result.warnings.push_back(vformat("Could not parse animation controller '%s'.", p_path.get_file()));
		return result;
	}

	ControllerBuilder builder;
	builder.path = p_path;
	const UnityYamlDocument *controller = nullptr;
	for (const UnityYamlDocument &document : documents) {
		builder.documents[document.file_id] = &document;
		if (document.class_id == UNITY_CLASS_ANIMATOR_CONTROLLER) {
			controller = &document;
		}
	}
	if (!controller) {
		result.warnings.push_back(vformat("'%s' does not contain an AnimatorController.", p_path.get_file()));
		return result;
	}

	result.name = controller->body.get("m_Name", p_path.get_file().get_basename());

	const Array parameters = controller->body.get("m_AnimatorParameters", Array());
	for (int i = 0; i < parameters.size(); i++) {
		if (parameters[i].get_type() != Variant::DICTIONARY) {
			continue;
		}
		const Dictionary parameter = parameters[i];
		const String name = parameter.get("m_Name", String());
		if (!name.is_empty()) {
			builder.parameter_types[name] = (int)UnityYaml::get_int(parameter, "m_Type", UNITY_ANIMATOR_PARAMETER_FLOAT);
		}
	}

	const Array layers = controller->body.get("m_AnimatorLayers", Array());
	if (layers.is_empty()) {
		result.warnings.push_back(vformat("Animation controller '%s' has no layers.", result.name));
		return result;
	}
	if (layers.size() > 1) {
		result.warnings.push_back(vformat("Animation controller '%s' has %d layers; only the base layer is converted.", result.name, layers.size()));
	}
	const Dictionary base_layer = layers[0];
	const int64_t state_machine_id = UnityYaml::ref_file_id(base_layer.get("m_StateMachine", Variant()));
	if (state_machine_id == 0) {
		result.warnings.push_back(vformat("Animation controller '%s' has no base state machine.", result.name));
		return result;
	}

	String root_name;
	Ref<AnimationNodeStateMachine> machine = builder._build_state_machine(state_machine_id, String(), root_name);
	if (machine.is_null()) {
		result.warnings.push_back(vformat("Animation controller '%s' has an unreadable base state machine.", result.name));
		return result;
	}

	result.state_machine = machine;
	result.clips = builder.clips;
	result.warnings.append_array(builder.warning_list);
	if (!builder.numeric_parameter_list.is_empty()) {
		result.warnings.push_back(vformat("Animator conditions on %s use advance expressions; point AnimationTree.advance_expression_base_node at a script that provides get_parameter(), or drive the tree from code.",
				String(", ").join(builder.numeric_parameter_list)));
	}
	result.state_count = builder.state_count;
	return result;
}
