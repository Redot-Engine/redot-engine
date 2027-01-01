/**************************************************************************/
/*  multiplayer_synchronizer.cpp                                          */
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

/**
 * @file multiplayer_synchronizer.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "multiplayer_synchronizer.h"

#include "core/config/engine.h"
#include "core/debugger/engine_debugger.h"
#include "core/io/marshalls.h"
#include "core/math/math_funcs.h"
#include "core/os/os.h"
#include "core/variant/typed_array.h"
#include "scene/main/multiplayer_api.h"
#include "scene_multiplayer.h"

#include "scene/2d/node_2d.h"
#ifndef PHYSICS_2D_DISABLED
#include "scene/2d/physics/area_2d.h"
#include "scene/2d/physics/rigid_body_2d.h"
#include "servers/physics_2d/physics_server_2d.h"
#endif
#ifndef _3D_DISABLED
#include "scene/3d/node_3d.h"
#ifndef PHYSICS_3D_DISABLED
#include "scene/3d/physics/area_3d.h"
#include "scene/3d/physics/rigid_body_3d.h"
#include "servers/physics_3d/physics_server_3d.h"
#endif
#endif

static int _half_float_component_count(Variant::Type p_type) {
	switch (p_type) {
		case Variant::FLOAT:
			return 1;
		case Variant::VECTOR2:
			return 2;
		case Variant::VECTOR3:
			return 3;
		case Variant::VECTOR4:
		case Variant::QUATERNION:
		case Variant::COLOR:
			return 4;
		default:
			return 0;
	}
}

template <typename T>
static void _variant_to_floats(const Variant &p_v, Variant::Type p_type, T *r_components) {
	switch (p_type) {
		case Variant::FLOAT:
			r_components[0] = (T)(double)p_v;
			break;
		case Variant::VECTOR2: {
			Vector2 v = p_v;
			r_components[0] = v.x;
			r_components[1] = v.y;
		} break;
		case Variant::VECTOR3: {
			Vector3 v = p_v;
			r_components[0] = v.x;
			r_components[1] = v.y;
			r_components[2] = v.z;
		} break;
		case Variant::VECTOR4: {
			Vector4 v = p_v;
			r_components[0] = v.x;
			r_components[1] = v.y;
			r_components[2] = v.z;
			r_components[3] = v.w;
		} break;
		case Variant::QUATERNION: {
			Quaternion q = p_v;
			r_components[0] = q.x;
			r_components[1] = q.y;
			r_components[2] = q.z;
			r_components[3] = q.w;
		} break;
		case Variant::COLOR: {
			Color c = p_v;
			r_components[0] = c.r;
			r_components[1] = c.g;
			r_components[2] = c.b;
			r_components[3] = c.a;
		} break;
		default:
			break;
	}
}

template <typename T>
static Variant _floats_to_variant(Variant::Type p_type, const T *p_components) {
	switch (p_type) {
		case Variant::FLOAT:
			return (double)p_components[0];
		case Variant::VECTOR2:
			return Vector2(p_components[0], p_components[1]);
		case Variant::VECTOR3:
			return Vector3(p_components[0], p_components[1], p_components[2]);
		case Variant::VECTOR4:
			return Vector4(p_components[0], p_components[1], p_components[2], p_components[3]);
		case Variant::QUATERNION:
			return Quaternion(p_components[0], p_components[1], p_components[2], p_components[3]);
		case Variant::COLOR:
			return Color(p_components[0], p_components[1], p_components[2], p_components[3]);
		default:
			return Variant();
	}
}

static int _ranged_bit_count(Variant::Type p_type, int p_bits) {
	if (p_type == Variant::QUATERNION) {
		return 2 + 3 * p_bits;
	}
	return _half_float_component_count(p_type) * p_bits;
}

static void _pack_bits(uint8_t *p_dst, int &r_bitpos, uint32_t p_value, int p_bits) {
	for (int b = 0; b < p_bits; b++, r_bitpos++) {
		if (p_value & (1u << b)) {
			p_dst[r_bitpos >> 3] |= 1 << (r_bitpos & 7);
		}
	}
}

static uint32_t _unpack_bits(const uint8_t *p_src, int &r_bitpos, int p_bits) {
	uint32_t v = 0;
	for (int b = 0; b < p_bits; b++, r_bitpos++) {
		if (p_src[r_bitpos >> 3] & (1 << (r_bitpos & 7))) {
			v |= 1u << b;
		}
	}
	return v;
}

static uint32_t _quantize(double p_value, double p_min, double p_max, int p_bits) {
	const uint32_t steps = (1u << p_bits) - 1;
	if (!(p_value > p_min)) {
		return 0;
	}
	if (p_value >= p_max) {
		return steps;
	}
	return (uint32_t)Math::round((p_value - p_min) / (p_max - p_min) * steps);
}

static double _dequantize(uint32_t p_q, double p_min, double p_max, int p_bits) {
	const uint32_t steps = (1u << p_bits) - 1;
	return p_min + (p_max - p_min) * ((double)p_q / steps);
}

static void _encode_ranged(const Variant &p_v, Variant::Type p_type, const SceneReplicationConfig::QuantizeRange &p_range, uint8_t *p_dst) {
	int bitpos = 0;
	if (p_type == Variant::QUATERNION) {
		Quaternion q = p_v;
		const real_t len = q.length();
		q = len > 0 ? q / len : Quaternion();
		real_t c[4] = { q.x, q.y, q.z, q.w };
		int largest = 0;
		for (int i = 1; i < 4; i++) {
			if (Math::abs(c[i]) > Math::abs(c[largest])) {
				largest = i;
			}
		}
		const real_t sign = c[largest] < 0 ? -1 : 1;
		_pack_bits(p_dst, bitpos, largest, 2);
		for (int i = 0; i < 4; i++) {
			if (i != largest) {
				_pack_bits(p_dst, bitpos, _quantize(c[i] * sign, -Math::SQRT12, Math::SQRT12, p_range.bits), p_range.bits);
			}
		}
		return;
	}
	double components[4];
	_variant_to_floats(p_v, p_type, components);
	const int nc = _half_float_component_count(p_type);
	for (int i = 0; i < nc; i++) {
		_pack_bits(p_dst, bitpos, _quantize(components[i], p_range.min, p_range.max, p_range.bits), p_range.bits);
	}
}

static Variant _decode_ranged(Variant::Type p_type, const SceneReplicationConfig::QuantizeRange &p_range, const uint8_t *p_src) {
	int bitpos = 0;
	if (p_type == Variant::QUATERNION) {
		const int largest = _unpack_bits(p_src, bitpos, 2);
		real_t c[4];
		real_t sum = 0;
		for (int i = 0; i < 4; i++) {
			if (i != largest) {
				c[i] = _dequantize(_unpack_bits(p_src, bitpos, p_range.bits), -Math::SQRT12, Math::SQRT12, p_range.bits);
				sum += c[i] * c[i];
			}
		}
		c[largest] = Math::sqrt(MAX((real_t)0, 1 - sum));
		return Quaternion(c[0], c[1], c[2], c[3]).normalized();
	}
	double components[4] = { 0, 0, 0, 0 };
	const int nc = _half_float_component_count(p_type);
	for (int i = 0; i < nc; i++) {
		components[i] = _dequantize(_unpack_bits(p_src, bitpos, p_range.bits), p_range.min, p_range.max, p_range.bits);
	}
	return _floats_to_variant(p_type, components);
}

Object *MultiplayerSynchronizer::_get_prop_target(Object *p_obj, const NodePath &p_path) {
	if (p_path.get_name_count() == 0) {
		return p_obj;
	}
	Node *node = Object::cast_to<Node>(p_obj);
	ERR_FAIL_NULL_V_MSG(node, nullptr, vformat("Node '%s' not found.", p_path));
	if (p_path.get_name_count() == 1 && p_path.get_name(0) == SNAME(".")) {
		return node;
	}
	Node *target = node->get_node_or_null(p_path);
	ERR_FAIL_NULL_V_MSG(target, nullptr, vformat("Node '%s' not found.", p_path));
	return target;
}

void MultiplayerSynchronizer::_stop() {
#ifdef TOOLS_ENABLED
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
#endif
	restore();
	root_node_cache = ObjectID();
	Node *node = is_inside_tree() ? get_node_or_null(root_path) : nullptr;
	if (node) {
		get_multiplayer()->object_configuration_remove(node, this);
	}
	reset();
}

void MultiplayerSynchronizer::_start() {
#ifdef TOOLS_ENABLED
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
#endif
	root_node_cache = ObjectID();
	reset();
	Node *node = is_inside_tree() ? get_node_or_null(root_path) : nullptr;
	if (node) {
		root_node_cache = node->get_instance_id();
		get_multiplayer()->object_configuration_add(node, this);
		_update_process();
	}
}

void MultiplayerSynchronizer::_update_process() {
#ifdef TOOLS_ENABLED
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
#endif
	Node *node = is_inside_tree() ? get_node_or_null(root_path) : nullptr;
	if (!node) {
		return;
	}
	set_process_internal(false);
	set_physics_process_internal(false);
	if (!visibility_filters.size() && relevancy_radius <= 0) {
		return;
	}
	switch (visibility_update_mode) {
		case VISIBILITY_PROCESS_IDLE:
			set_process_internal(true);
			break;
		case VISIBILITY_PROCESS_PHYSICS:
			set_physics_process_internal(true);
			break;
		case VISIBILITY_PROCESS_NONE:
			break;
	}
}

Node *MultiplayerSynchronizer::get_root_node() {
	return root_node_cache.is_valid() ? ObjectDB::get_instance<Node>(root_node_cache) : nullptr;
}

void MultiplayerSynchronizer::reset() {
	net_id = 0;
	last_sync_usec = 0;
	last_inbound_sync = 0;
	last_watch_usec = 0;
	sync_started = false;
	watchers.clear();
	run_version++;
	relevant_peers.clear();
	fast_relevant_peers.clear();
	set_fast_relevancy_synced(false);
	reset_interpolation();
	clear_lag_history();
	clear_inputs();
	_end_correction();
}

static Variant _interpolate_value(const Variant &p_a, const Variant &p_b, real_t p_weight, int p_mode) {
	if (p_a.get_type() != p_b.get_type()) {
		return p_a;
	}
	const bool angle = p_mode == SceneReplicationConfig::INTERPOLATION_ANGLE;
	switch (p_a.get_type()) {
		case Variant::FLOAT: {
			const double a = p_a;
			const double b = p_b;
			return angle ? Math::lerp_angle(a, b, (double)p_weight) : Math::lerp(a, b, (double)p_weight);
		}
		case Variant::VECTOR2: {
			const Vector2 a = p_a;
			const Vector2 b = p_b;
			if (angle) {
				return Vector2(Math::lerp_angle(a.x, b.x, p_weight), Math::lerp_angle(a.y, b.y, p_weight));
			}
			return a.lerp(b, p_weight);
		}
		case Variant::VECTOR3: {
			const Vector3 a = p_a;
			const Vector3 b = p_b;
			if (angle) {
				return Vector3(Math::lerp_angle(a.x, b.x, p_weight), Math::lerp_angle(a.y, b.y, p_weight), Math::lerp_angle(a.z, b.z, p_weight));
			}
			return a.lerp(b, p_weight);
		}
		case Variant::VECTOR4:
			return Vector4(p_a).lerp(Vector4(p_b), p_weight);
		case Variant::COLOR:
			return Color(p_a).lerp(Color(p_b), p_weight);
		case Variant::QUATERNION: {
			const Quaternion a = Quaternion(p_a).normalized();
			const Quaternion b = Quaternion(p_b).normalized();
			if (!a.is_normalized() || !b.is_normalized()) {
				return p_weight < 0.5 ? p_a : p_b;
			}
			return a.slerp(b, p_weight);
		}
		case Variant::TRANSFORM2D:
			return Transform2D(p_a).interpolate_with(Transform2D(p_b), p_weight);
		case Variant::TRANSFORM3D:
			return Transform3D(p_a).interpolate_with(Transform3D(p_b), p_weight);
		case Variant::BASIS:
			return Transform3D(Basis(p_a), Vector3()).interpolate_with(Transform3D(Basis(p_b), Vector3()), p_weight).basis;
		default:
			return p_a;
	}
}

void MultiplayerSynchronizer::_apply_interpolated(const Vector<Variant> &p_from, const Vector<Variant> *p_to, real_t p_weight) {
	Node *node = get_root_node();
	if (!node || replication_config.is_null()) {
		return;
	}
	const SceneReplicationConfig::PropertySet &set = replication_config->get_sync_set(get_local_audience());
	const List<NodePath> &props = set.props;
	const Vector<int> &modes = set.interpolations;
	ERR_FAIL_COND(modes.size() != p_from.size() || (p_to && p_to->size() != p_from.size()));
	int i = 0;
	for (const NodePath &prop : props) {
		if (modes[i] != SceneReplicationConfig::INTERPOLATION_NONE) {
			Object *obj = _get_prop_target(node, prop);
			if (obj) {
				obj->set_indexed(prop.get_subnames(), p_to ? _interpolate_value(p_from[i], (*p_to)[i], p_weight, modes[i]) : p_from[i]);
			}
		}
		i++;
	}
}

Error MultiplayerSynchronizer::apply_sync_state(const List<NodePath> &p_properties, Object *p_obj, const Vector<Variant> &p_state, bool p_has_time, uint32_t p_sender_ms, uint64_t p_local_usec) {
	if (p_has_time) {
		if (sender_clock_valid) {
			sender_time_ms += int32_t(p_sender_ms - last_sender_ms);
		} else {
			sender_time_ms = p_sender_ms;
		}
		last_sender_ms = p_sender_ms;
		const double sample = double(p_local_usec) / 1000.0 - double(sender_time_ms);
		if (!sender_clock_valid || sample < sender_clock_offset) {
			sender_clock_offset = sample;
		} else {
			sender_clock_offset += (sample - sender_clock_offset) * 0.01;
		}
		sender_clock_valid = true;
	}
	const SceneReplicationConfig::PropertySet *set = replication_config.is_valid() ? &replication_config->get_sync_set(get_local_audience()) : nullptr;
	if (!p_has_time || interpolation_delay <= 0 || !set || !set->interpolated) {
		view_time_ms = p_has_time ? double(sender_time_ms) : -1;
		return set_state(p_properties, p_obj, p_state);
	}
	const Vector<int> &modes = set->interpolations;
	ERR_FAIL_COND_V(modes.size() != p_state.size(), ERR_BUG);
	const uint64_t layout = _get_sync_layout();
	if (!snapshots.is_empty() && snapshots[0].layout != layout) {
		snapshots.clear(); // Recorded for other properties.
	}

	const bool snap = snapshots.is_empty();
	int i = 0;
	for (const NodePath &prop : p_properties) {
		if (snap || modes[i] == SceneReplicationConfig::INTERPOLATION_NONE) {
			Object *obj = _get_prop_target(p_obj, prop);
			ERR_FAIL_NULL_V(obj, FAILED);
			obj->set_indexed(prop.get_subnames(), p_state[i]);
		}
		i++;
	}

	if (!snapshots.is_empty() && double(sender_time_ms) <= snapshots[snapshots.size() - 1].time_ms) {
		return OK;
	}
	if (snapshots.size() >= 64) {
		snapshots.remove_at(0);
	}
	Snapshot s;
	s.time_ms = double(sender_time_ms);
	s.layout = layout;
	s.values = p_state;
	snapshots.push_back(s);
	snapshot_held = false;
	return OK;
}

bool MultiplayerSynchronizer::process_interpolation(uint64_t p_local_usec) {
	if (!snapshots.is_empty() && snapshots[0].layout != _get_sync_layout()) {
		snapshots.clear(); // Recorded for other properties.
	}
	if (snapshots.is_empty()) {
		return false;
	}
	const double render_ms = double(p_local_usec) / 1000.0 - sender_clock_offset - interpolation_delay * 1000.0;
	while (snapshots.size() >= 2 && snapshots[1].time_ms <= render_ms) {
		snapshots.remove_at(0);
		snapshot_held = false;
	}
	const Snapshot &a = snapshots[0];
	view_time_ms = CLAMP(render_ms, a.time_ms, snapshots[snapshots.size() - 1].time_ms);
	if (snapshots.size() == 1 || render_ms <= a.time_ms) {
		if (!snapshot_held) {
			_apply_interpolated(a.values, nullptr, 0);
			snapshot_held = true;
		}
		return true;
	}
	const Snapshot &b = snapshots[1];
	const real_t weight = CLAMP((render_ms - a.time_ms) / (b.time_ms - a.time_ms), 0.0, 1.0);
	_apply_interpolated(a.values, &b.values, weight);
	snapshot_held = false;
	return true;
}

uint64_t MultiplayerSynchronizer::_get_sync_layout() const {
	return replication_config.is_valid() ? (uint64_t(replication_config->get_layout_version()) << 1) | (get_local_audience() == SceneReplicationConfig::AUDIENCE_OWNER ? 1 : 0) : 0;
}

void MultiplayerSynchronizer::shift_interpolation(double p_ms) {
	for (Snapshot &s : snapshots) {
		s.time_ms += p_ms;
	}
	snapshot_held = false;
}

void MultiplayerSynchronizer::reset_interpolation() {
	snapshots.clear();
	snapshot_held = false;
	sender_clock_valid = false;
	sender_clock_offset = 0;
	view_time_ms = -1;
}

double MultiplayerSynchronizer::get_view_time() const {
	return view_time_ms < 0 ? -1 : view_time_ms / 1000.0;
}

// Arrays and dictionaries are shared by reference, so history keeps its own copies.
static void _copy_containers(Vector<Variant> &r_values) {
	for (int i = 0; i < r_values.size(); i++) {
		const Variant::Type type = r_values[i].get_type();
		if (type == Variant::ARRAY || type == Variant::DICTIONARY) {
			r_values.write[i] = r_values[i].duplicate(true);
		}
	}
}

static Variant _copy_container(const Variant &p_value) {
	const Variant::Type type = p_value.get_type();
	return type == Variant::ARRAY || type == Variant::DICTIONARY ? p_value.duplicate(true) : p_value;
}

void MultiplayerSynchronizer::record_lag_history(uint64_t p_usec, double p_window) {
	Node *node = get_root_node();
	if (rewound || !node || replication_config.is_null()) {
		return;
	}
	const Ref<SceneReplicationConfig> config = replication_config; // Getters may replace it.
	const uint64_t run = run_version;
	const List<NodePath> &props = config->get_sync_properties();
	if (props.is_empty()) {
		return;
	}
	const uint32_t layout = config->get_layout_version();
	if (!lag_history.is_empty() && lag_history[0].layout != layout) {
		lag_history.clear(); // Recorded for other properties.
	}
	lag_window_ms = p_window * 1000.0;
	const double now_ms = double(p_usec / 1000);
	if (!lag_history.is_empty() && lag_history[lag_history.size() - 1].time_ms >= now_ms) {
		return;
	}
	uint32_t drop = 0;
	while (drop + 1 < lag_history.size() && lag_history[drop + 1].time_ms <= now_ms - lag_window_ms) {
		drop++;
	}
	if (lag_history.size() - drop >= 256) {
		drop++;
	}
	if (drop) {
		for (uint32_t i = drop; i < lag_history.size(); i++) {
			lag_history[i - drop] = lag_history[i];
		}
		lag_history.resize(lag_history.size() - drop);
	}
	Snapshot s;
	s.time_ms = now_ms;
	s.layout = layout;
	Vector<const Variant *> ptrs;
	if (get_state(props, node, s.values, ptrs) == OK && run_version == run) {
		_copy_containers(s.values);
		lag_history.push_back(s);
	}
}

void MultiplayerSynchronizer::clear_lag_history() {
	restore();
	lag_history.clear();
}

// Transform notifications are skipped for nodes whose global transform is already dirty,
// so collision objects are moved on the physics server directly.
enum class FlushMode {
	SYNC,
	REWIND,
	RESTORE,
};

template <typename T, typename X>
static void _move_body(T *p_server, RID p_body, const X &p_transform, FlushMode p_mode, LocalVector<MultiplayerSynchronizer::RewoundKinematic> *r_kinematic, ObjectID p_id) {
	if (p_mode == FlushMode::SYNC) {
		p_server->body_set_state(p_body, T::BODY_STATE_TRANSFORM, p_transform);
		return;
	}
	// Queries made while rewound must see the new pose now, also when physics runs on a thread.
	if (p_server->body_get_mode(p_body) == T::BODY_MODE_KINEMATIC) {
		if (p_mode == FlushMode::RESTORE) {
			// The pose was restored already; the live transform is the pending kinematic motion again.
			p_server->body_set_state(p_body, T::BODY_STATE_TRANSFORM, p_transform);
			return;
		}
		bool saved = false;
		for (const MultiplayerSynchronizer::RewoundKinematic &k : *r_kinematic) {
			saved = saved || k.body == p_id;
		}
		if (!saved) {
			r_kinematic->push_back({ p_id, p_server->body_get_state(p_body, T::BODY_STATE_TRANSFORM) });
		}
	}
	p_server->body_teleport(p_body, p_transform);
}

static void _flush_transforms(Node *p_node, FlushMode p_mode = FlushMode::SYNC, LocalVector<MultiplayerSynchronizer::RewoundKinematic> *r_kinematic = nullptr) {
	if (CanvasItem *ci = Object::cast_to<CanvasItem>(p_node)) {
		ci->force_update_transform();
#ifndef PHYSICS_2D_DISABLED
		if (CollisionObject2D *co = Object::cast_to<CollisionObject2D>(ci)) {
			if (Object::cast_to<Area2D>(co)) {
				PhysicsServer2D::get_singleton()->area_set_transform(co->get_rid(), co->get_global_transform());
			} else {
				_move_body(PhysicsServer2D::get_singleton(), co->get_rid(), co->get_global_transform(), p_mode, r_kinematic, co->get_instance_id());
			}
		}
#endif
	}
#ifndef _3D_DISABLED
	else if (Node3D *n3 = Object::cast_to<Node3D>(p_node)) {
		n3->force_update_transform();
#ifndef PHYSICS_3D_DISABLED
		if (CollisionObject3D *co = Object::cast_to<CollisionObject3D>(n3)) {
			if (Object::cast_to<Area3D>(co)) {
				PhysicsServer3D::get_singleton()->area_set_transform(co->get_rid(), co->get_global_transform());
			} else {
				_move_body(PhysicsServer3D::get_singleton(), co->get_rid(), co->get_global_transform(), p_mode, r_kinematic, co->get_instance_id());
			}
		}
#endif
	}
#endif
	for (int i = 0; i < p_node->get_child_count(); i++) {
		_flush_transforms(p_node->get_child(i), p_mode, r_kinematic);
	}
}

template <typename T, typename X>
static void _restore_kinematic(T *p_server, RID p_body, const X &p_transform) {
	if (p_server->body_get_mode(p_body) == T::BODY_MODE_KINEMATIC) {
		p_server->body_teleport(p_body, p_transform);
	}
}

void MultiplayerSynchronizer::_restore_kinematic_bodies() {
	for (const RewoundKinematic &k : rewound_kinematic) {
		Object *obj = ObjectDB::get_instance(k.body);
#ifndef PHYSICS_2D_DISABLED
		if (CollisionObject2D *co = Object::cast_to<CollisionObject2D>(obj)) {
			_restore_kinematic(PhysicsServer2D::get_singleton(), co->get_rid(), Transform2D(k.physics_transform));
		}
#endif
#if !defined(_3D_DISABLED) && !defined(PHYSICS_3D_DISABLED)
		if (CollisionObject3D *co = Object::cast_to<CollisionObject3D>(obj)) {
			_restore_kinematic(PhysicsServer3D::get_singleton(), co->get_rid(), Transform3D(k.physics_transform));
		}
#endif
	}
	rewound_kinematic.clear();
}

bool MultiplayerSynchronizer::rewind(double p_time) {
	ERR_FAIL_COND_V(!Math::is_finite(p_time), false);
	Node *node = get_root_node();
	if (!node || replication_config.is_null() || lag_history.is_empty()) {
		return false;
	}
	const List<NodePath> &props = replication_config->get_sync_properties();
	const Vector<int> &modes = replication_config->get_sync_interpolations();
	if (lag_history[0].layout != replication_config->get_layout_version() || lag_history[0].values.size() != props.size() || modes.size() != props.size()) {
		return false;
	}
	const uint64_t now_ms = OS::get_singleton()->get_ticks_usec() / 1000;
	const double t_ms = CLAMP(p_time, -1e9, 1e9) * 1000.0;
	const double whole = Math::floor(t_ms);
	const int32_t age = int32_t(uint32_t(now_ms) - uint32_t(int64_t(whole)));
	const double target = CLAMP(double(now_ms) - age + (t_ms - whole), double(now_ms) - lag_window_ms, double(now_ms));

	uint32_t i = 0;
	while (i + 1 < lag_history.size() && lag_history[i + 1].time_ms <= target) {
		i++;
	}
	const Snapshot &a = lag_history[i];
	const Snapshot *b = i + 1 < lag_history.size() ? &lag_history[i + 1] : nullptr;
	const real_t weight = b && target > a.time_ms ? CLAMP((target - a.time_ms) / (b->time_ms - a.time_ms), 0.0, 1.0) : 0;

	if (!rewound) {
		Vector<const Variant *> ptrs;
		if (get_state(props, node, rewind_saved, ptrs) != OK) {
			return false;
		}
		rewind_saved_props = props;
		rewound = true;
	}
	int k = 0;
	for (const NodePath &prop : props) {
		Object *obj = _get_prop_target(node, prop);
		if (obj) {
			const bool lerp = b && modes[k] != SceneReplicationConfig::INTERPOLATION_NONE;
			obj->set_indexed(prop.get_subnames(), _copy_container(lerp ? _interpolate_value(a.values[k], b->values[k], weight, modes[k]) : a.values[k]));
		}
		k++;
	}
	_flush_transforms(node, FlushMode::REWIND, &rewound_kinematic);
	return true;
}

void MultiplayerSynchronizer::restore() {
	if (!rewound) {
		return;
	}
	rewound = false;
	Node *node = get_root_node();
	if (node) {
		// The configuration may have changed since rewind().
		set_state(rewind_saved_props, node, rewind_saved);
		_restore_kinematic_bodies();
		if (node->is_inside_tree()) {
			_flush_transforms(node, FlushMode::RESTORE);
		}
	}
	_restore_kinematic_bodies();
	rewind_saved.clear();
	rewind_saved_props.clear();
}

void MultiplayerSynchronizer::set_input_authority(int p_peer) {
	if (input_authority == p_peer) {
		return;
	}
	input_authority = p_peer;
	clear_inputs();
}

SceneReplicationConfig::Audience MultiplayerSynchronizer::get_local_audience() const {
	if (!is_inside_tree() || get_multiplayer().is_null()) {
		return SceneReplicationConfig::AUDIENCE_OTHERS;
	}
	return get_audience_for(get_multiplayer()->get_unique_id());
}

bool MultiplayerSynchronizer::is_input_authority() const {
	if (input_authority == 0 || !is_inside_tree() || get_multiplayer().is_null() || get_multiplayer()->get_unique_id() != input_authority) {
		return false;
	}
	const SceneMultiplayer *mp = Object::cast_to<SceneMultiplayer>(get_multiplayer().ptr());
	return !mp || !mp->is_replaying();
}

int MultiplayerSynchronizer::submit_input(const Variant &p_input) {
	ERR_FAIL_COND_V_MSG(!is_input_authority(), 0, "Only the input authority can submit inputs.");
	if (is_multiplayer_authority()) {
		return 0;
	}
	if (pending_inputs.size() >= MAX_PENDING_INPUTS) {
		pending_inputs.remove_at(0);
	}
	const uint32_t seq = next_input_seq++;
	pending_inputs.push_back({ seq, _copy_container(p_input) });
	inputs_dirty = true;
	SceneMultiplayer *mp = Object::cast_to<SceneMultiplayer>(get_multiplayer().ptr());
	if (mp) {
		mp->notify_input_submitted(this);
	}
	return seq;
}

Variant MultiplayerSynchronizer::pop_input() {
	input_report_sum += float(input_queue.size()) - float(adaptive_input_buffer ? input_buffer_target : 1);
	input_report_count++;
	if (adaptive_input_buffer) {
		const int depth = input_queue.size();
		if (depth == 0 && !input_refilling) {
			input_refilling = true;
			if (!input_window_starved && input_buffer_target < MAX_INPUT_BUFFER_TARGET) {
				input_buffer_target++;
			}
			input_window_starved = true;
		}
		if (input_refilling && depth < input_buffer_target) {
			return Variant();
		}
		input_refilling = false;
		input_window_min = MIN(input_window_min, depth);
		if (++input_window_pops >= INPUT_BUFFER_WINDOW) {
			if (!input_window_starved && input_window_min > 1) {
				last_processed_input = input_queue[0].seq;
				input_queue.remove_at(0);
				if (input_buffer_target > 1) {
					input_buffer_target--;
				}
			}
			input_window_pops = 0;
			input_window_min = INT_MAX;
			input_window_starved = false;
		}
	}
	if (input_queue.is_empty()) {
		return Variant();
	}
	const Variant input = input_queue[0].input;
	last_processed_input = input_queue[0].seq;
	input_queue.remove_at(0);
	return input;
}

void MultiplayerSynchronizer::clear_inputs() {
	pending_inputs.clear();
	next_input_seq = 1;
	input_net_id = 0;
	inputs_dirty = false;
	input_queue.clear();
	last_received_input = 0;
	last_processed_input = 0;
	input_buffer_target = 1;
	input_refilling = true;
	input_window_pops = 0;
	input_window_min = INT_MAX;
	input_window_starved = false;
	input_report_sum = 0;
	input_report_count = 0;
	input_report = 0;
	input_buffer_offset = 0;
	input_time_integral = 0;
}

int8_t MultiplayerSynchronizer::take_input_buffer_report() {
	if (input_report_count > 0) {
		input_report = int8_t(CLAMP(Math::round(input_report_sum / input_report_count * 16.0f), -127.0f, 127.0f));
		input_report_sum = 0;
		input_report_count = 0;
	}
	return input_report;
}

void MultiplayerSynchronizer::receive_input_buffer_report(int8_t p_report) {
	input_buffer_offset = Math::lerp(input_buffer_offset, p_report / 16.0f, 0.1f);
	input_time_integral = CLAMP(input_time_integral + (p_report / 16.0f - INPUT_BUFFER_SETPOINT) * 0.002f, -0.05f, 0.05f);
}

float MultiplayerSynchronizer::get_input_time_scale() const {
	return 1.0f - CLAMP((input_buffer_offset - INPUT_BUFFER_SETPOINT) * 0.02f + input_time_integral, -0.05f, 0.05f);
}

void MultiplayerSynchronizer::set_adaptive_input_buffer(bool p_enabled) {
	adaptive_input_buffer = p_enabled;
	input_buffer_target = 1;
	input_refilling = true;
	input_window_pops = 0;
	input_window_min = INT_MAX;
	input_window_starved = false;
}

bool MultiplayerSynchronizer::has_inputs_to_send() const {
	return !pending_inputs.is_empty() && (inputs_dirty || input_retries < MAX_INPUT_RETRIES);
}

bool MultiplayerSynchronizer::take_inputs_due(uint64_t p_usec) {
	if (inputs_dirty) {
		inputs_dirty = false;
		input_retries = 0;
	} else {
		// The last packet may have been lost, repeat it for a while if nothing newer replaces it.
		if (p_usec - last_input_send_usec < INPUT_RETRY_USEC) {
			return false;
		}
		input_retries++;
	}
	last_input_send_usec = p_usec;
	return true;
}

void MultiplayerSynchronizer::queue_input(uint32_t p_seq, const Variant &p_input) {
	if (p_seq <= last_received_input) {
		return;
	}
	last_received_input = p_seq;
	if (input_queue.size() >= MAX_QUEUED_INPUTS) {
		last_processed_input = input_queue[0].seq;
		input_queue.remove_at(0);
	}
	input_queue.push_back({ p_seq, _copy_container(p_input) });
}

struct RollbackBody {
	RID space;
	TypedArray<RID> bodies;
	bool is_3d = false;
};

static bool _get_rollback_body(Node *p_root, RollbackBody &r_body) {
#ifndef PHYSICS_2D_DISABLED
	if (RigidBody2D *body = Object::cast_to<RigidBody2D>(p_root)) {
		r_body.space = PhysicsServer2D::get_singleton()->body_get_space(body->get_rid());
		r_body.bodies.push_back(body->get_rid());
		return r_body.space.is_valid();
	}
#endif
#if !defined(_3D_DISABLED) && !defined(PHYSICS_3D_DISABLED)
	if (RigidBody3D *body = Object::cast_to<RigidBody3D>(p_root)) {
		r_body.space = PhysicsServer3D::get_singleton()->body_get_space(body->get_rid());
		r_body.bodies.push_back(body->get_rid());
		r_body.is_3d = true;
		return r_body.space.is_valid();
	}
#endif
	return false;
}

static void _step_rollback(const RollbackBody &p_body, real_t p_delta) {
#if !defined(_3D_DISABLED) && !defined(PHYSICS_3D_DISABLED)
	if (p_body.is_3d) {
		PhysicsServer3D::get_singleton()->space_step(p_body.space, p_delta, p_body.bodies);
		return;
	}
#endif
#ifndef PHYSICS_2D_DISABLED
	PhysicsServer2D::get_singleton()->space_step(p_body.space, p_delta, p_body.bodies);
#endif
}

Error MultiplayerSynchronizer::reconcile(const List<NodePath> &p_properties, Object *p_obj, const Vector<Variant> &p_state, uint32_t p_ack, uint64_t p_usec) {
	Node *visual = correction_smoothing > 0 ? _get_correction_node() : nullptr;
	const ObjectID visual_id = visual ? visual->get_instance_id() : ObjectID();
	Node2D *visual_2d = Object::cast_to<Node2D>(visual);
#ifndef _3D_DISABLED
	Node3D *visual_3d = Object::cast_to<Node3D>(visual);
	Transform3D global_3d;
	if (visual_3d) {
		if (!correcting) {
			correction_rest_3d = visual_3d->get_transform();
		}
		global_3d = visual_3d->get_global_transform();
	}
#endif
	Transform2D global_2d;
	if (visual_2d) {
		if (!correcting) {
			correction_rest_2d = visual_2d->get_transform();
		}
		global_2d = visual_2d->get_global_transform();
	}

#ifdef DEBUG_ENABLED
	const bool profiling = EngineDebugger::is_profiling(SNAME("multiplayer:peers"));
	Vector<Variant> predicted;
	if (profiling) {
		Vector<const Variant *> ptrs;
		get_state(p_properties, p_obj, predicted, ptrs);
	}
#endif
	Error err = set_state(p_properties, p_obj, p_state);
	ERR_FAIL_COND_V(err != OK, err);
	uint32_t drop = 0;
	while (drop < pending_inputs.size() && pending_inputs[drop].seq <= p_ack) {
		drop++;
	}
	if (drop) {
		for (uint32_t i = drop; i < pending_inputs.size(); i++) {
			pending_inputs[i - drop] = pending_inputs[i];
		}
		pending_inputs.resize(pending_inputs.size() - drop);
	}
	const bool rolling_back = physics_rollback && !pending_inputs.is_empty();
	if (rolling_back) {
		// The authoritative transform must reach the physics server before stepping.
		_flush_transforms(get_root_node());
	}
	const real_t rollback_delta = 1.0 / MAX(1, Engine::get_singleton()->get_physics_ticks_per_second());
	const ObjectID self_id = get_instance_id();
	const ObjectID obj_id = p_obj->get_instance_id();
	// Handlers may submit inputs or free nodes, so replay a copy and recheck after each one.
	LocalVector<Variant> replay;
	replay.reserve(pending_inputs.size());
	for (const InputEntry &pending : pending_inputs) {
		replay.push_back(_copy_container(pending.input));
	}
	for (const Variant &input : replay) {
		emit_signal(SNAME("replay_input"), input);
		if (!ObjectDB::get_instance(self_id)) {
			return OK;
		}
		RollbackBody rollback;
		if (rolling_back && _get_rollback_body(get_root_node(), rollback)) {
			_step_rollback(rollback, rollback_delta);
		}
	}
	if (!ObjectDB::get_instance(obj_id)) {
		return OK;
	}
#ifdef DEBUG_ENABLED
	if (profiling && predicted.size()) {
		Vector<Variant> replayed;
		Vector<const Variant *> ptrs;
		if (get_state(p_properties, p_obj, replayed, ptrs) == OK && replayed.size() == predicted.size()) {
			bool corrected = false;
			double error = 0;
			const SceneReplicationConfig::PropertySet &set = replication_config->get_sync_set(get_local_audience());
			for (int i = 0; i < predicted.size(); i++) {
				const double e = _prediction_error(predicted[i], replayed[i]);
				// Differences within the property's precision are not mispredictions.
				double tolerance = 1e-5;
				if (i < set.precisions.size() && set.precisions[i] == SceneReplicationConfig::PRECISION_RANGED) {
					const SceneReplicationConfig::QuantizeRange &r = set.ranges[i];
					tolerance = 2.0 * (r.max - r.min) / double((1u << CLAMP(r.bits, 1, 31)) - 1);
				} else if (i < set.precisions.size() && set.precisions[i] == SceneReplicationConfig::PRECISION_HALF) {
					tolerance = 2e-3 * MAX(1.0, _prediction_magnitude(replayed[i]));
				}
				if (e > tolerance) {
					corrected = true;
					error = MAX(error, e);
				}
			}
			debug_reconciles++;
			if (corrected) {
				debug_corrections++;
				debug_error_sum += error;
				debug_error_max = MAX(debug_error_max, error);
			}
		}
	}
#endif

	if (!visual || !ObjectDB::get_instance(visual_id)) {
		return OK;
	}
#ifndef _3D_DISABLED
	if (visual_3d) {
		visual_3d->set_global_transform(global_3d);
		const Transform3D local = visual_3d->get_transform();
		if (!local.is_finite()) {
			// The parent became degenerate (for example zero scale), so there is nothing to smooth from.
			_restore_correction_rest(visual);
		} else if (correction_snap_distance > 0 && local.origin.distance_to(correction_rest_3d.origin) > correction_snap_distance) {
			_restore_correction_rest(visual);
		} else if (!local.is_equal_approx(correction_rest_3d)) {
			correcting = true;
			correction_usec = p_usec;
		}
	}
#endif
	if (visual_2d) {
		visual_2d->set_global_transform(global_2d);
		const Transform2D local = visual_2d->get_transform();
		if (!local.is_finite()) {
			_restore_correction_rest(visual);
		} else if (correction_snap_distance > 0 && local.get_origin().distance_to(correction_rest_2d.get_origin()) > correction_snap_distance) {
			_restore_correction_rest(visual);
		} else if (!local.is_equal_approx(correction_rest_2d)) {
			correcting = true;
			correction_usec = p_usec;
		}
	}
	return OK;
}

#ifdef DEBUG_ENABLED
double MultiplayerSynchronizer::_prediction_error(const Variant &p_predicted, const Variant &p_actual) {
	if (p_predicted.get_type() != p_actual.get_type()) {
		return 1.0;
	}
	switch (p_predicted.get_type()) {
		case Variant::INT:
		case Variant::FLOAT:
			return Math::abs(double(p_predicted) - double(p_actual));
		case Variant::VECTOR2:
			return Vector2(p_predicted).distance_to(p_actual);
		case Variant::VECTOR2I:
			return Vector2(Vector2i(p_predicted)).distance_to(Vector2(Vector2i(p_actual)));
		case Variant::VECTOR3:
			return Vector3(p_predicted).distance_to(p_actual);
		case Variant::VECTOR3I:
			return Vector3(Vector3i(p_predicted)).distance_to(Vector3(Vector3i(p_actual)));
		case Variant::TRANSFORM2D:
			return Transform2D(p_predicted).get_origin().distance_to(Transform2D(p_actual).get_origin());
		case Variant::TRANSFORM3D:
			return Transform3D(p_predicted).origin.distance_to(Transform3D(p_actual).origin);
		default:
			return p_predicted == p_actual ? 0.0 : 1.0;
	}
}

double MultiplayerSynchronizer::_prediction_magnitude(const Variant &p_value) {
	switch (p_value.get_type()) {
		case Variant::INT:
		case Variant::FLOAT:
			return Math::abs(double(p_value));
		case Variant::VECTOR2:
			return Vector2(p_value).length();
		case Variant::VECTOR3:
			return Vector3(p_value).length();
		case Variant::TRANSFORM2D:
			return Transform2D(p_value).get_origin().length();
		case Variant::TRANSFORM3D:
			return Transform3D(p_value).origin.length();
		default:
			return 1.0;
	}
}

Dictionary MultiplayerSynchronizer::take_prediction_stats() {
	Dictionary d;
	d["reconciles"] = debug_reconciles;
	d["corrections"] = debug_corrections;
	d["error_avg"] = debug_corrections ? debug_error_sum / debug_corrections : 0.0;
	d["error_max"] = debug_error_max;
	debug_reconciles = 0;
	debug_corrections = 0;
	debug_error_sum = 0;
	debug_error_max = 0;
	return d;
}
#endif

Node *MultiplayerSynchronizer::_get_correction_node() const {
	if (correction_node.is_empty() || !is_inside_tree()) {
		return nullptr;
	}
	Node *visual = get_node_or_null(correction_node);
	Node *root = root_path.is_empty() ? nullptr : get_node_or_null(root_path);
	// Smoothing moves the visual back toward the replicated state, so it cannot contain the synchronized node.
	if (visual && root && (visual == root || visual->is_ancestor_of(root))) {
		if (!correction_node_invalid_reported) {
			correction_node_invalid_reported = true;
			ERR_PRINT(vformat("The correction node of \"%s\" must be a child of the synchronized root node, not the root node itself or one of its ancestors.", get_path()));
		}
		return nullptr;
	}
	return visual;
}

void MultiplayerSynchronizer::_restore_correction_rest(Node *p_visual) {
	Node2D *visual_2d = Object::cast_to<Node2D>(p_visual);
	if (visual_2d) {
		visual_2d->set_transform(correction_rest_2d);
	}
#ifndef _3D_DISABLED
	Node3D *visual_3d = Object::cast_to<Node3D>(p_visual);
	if (visual_3d) {
		visual_3d->set_transform(correction_rest_3d);
	}
#endif
	correcting = false;
}

void MultiplayerSynchronizer::_end_correction() {
	if (correcting) {
		_restore_correction_rest(_get_correction_node());
	}
}

bool MultiplayerSynchronizer::process_correction(uint64_t p_usec) {
	if (!correcting) {
		return false;
	}
	Node *visual = correction_smoothing > 0 ? _get_correction_node() : nullptr;
	if (!visual) {
		correcting = false;
		return false;
	}
	const double dt = p_usec > correction_usec ? double(p_usec - correction_usec) / 1000000.0 : 0.0;
	correction_usec = p_usec;
	const real_t weight = 1.0 - Math::exp(-dt * 3.0 / correction_smoothing);
	bool done = true;
	Node2D *visual_2d = Object::cast_to<Node2D>(visual);
	if (visual_2d) {
		const Transform2D current = visual_2d->get_transform();
		const Transform2D local = current.is_finite() ? current.interpolate_with(correction_rest_2d, weight) : correction_rest_2d;
		done = !local.is_finite() || local.is_equal_approx(correction_rest_2d);
		visual_2d->set_transform(done ? correction_rest_2d : local);
	}
#ifndef _3D_DISABLED
	Node3D *visual_3d = Object::cast_to<Node3D>(visual);
	if (visual_3d) {
		const Transform3D current = visual_3d->get_transform();
		const Transform3D local = current.is_finite() ? current.interpolate_with(correction_rest_3d, weight) : correction_rest_3d;
		done = !local.is_finite() || local.is_equal_approx(correction_rest_3d);
		visual_3d->set_transform(done ? correction_rest_3d : local);
	}
#endif
	if (done) {
		correcting = false;
	}
	return !done;
}

void MultiplayerSynchronizer::set_correction_smoothing(double p_time) {
	ERR_FAIL_COND_MSG(!(p_time >= 0) || !Math::is_finite(p_time), "Correction smoothing must be a finite value greater or equal to 0 (where 0 disables it).");
	correction_smoothing = p_time;
	if (p_time == 0) {
		_end_correction();
	}
}

void MultiplayerSynchronizer::set_correction_snap_distance(real_t p_distance) {
	ERR_FAIL_COND_MSG(!(p_distance >= 0) || !Math::is_finite(p_distance), "Correction snap distance must be a finite value greater or equal to 0 (where 0 disables it).");
	correction_snap_distance = p_distance;
}

void MultiplayerSynchronizer::set_correction_node(const NodePath &p_path) {
	if (correction_node == p_path) {
		return;
	}
	_end_correction();
	correction_node = p_path;
	correction_node_invalid_reported = false;
}

void MultiplayerSynchronizer::set_interpolation_delay(double p_delay) {
	ERR_FAIL_COND_MSG(!(p_delay >= 0) || !Math::is_finite(p_delay), "Interpolation delay must be a finite value greater or equal to 0 (where 0 disables interpolation).");
	interpolation_delay = p_delay;
	if (p_delay == 0) {
		reset_interpolation();
	}
}

double MultiplayerSynchronizer::get_interpolation_delay() const {
	return interpolation_delay;
}

void MultiplayerSynchronizer::set_relevancy_radius(real_t p_radius) {
	ERR_FAIL_COND_MSG(!(p_radius >= 0) || !Math::is_finite(p_radius), "Relevancy radius must be a finite value greater or equal to 0 (where 0 disables it).");
	relevancy_radius = p_radius;
	relevant_peers.clear();
	fast_relevant_peers.clear();
	set_fast_relevancy_synced(false);
	_update_process();
}

real_t MultiplayerSynchronizer::get_relevancy_radius() const {
	return relevancy_radius;
}

void MultiplayerSynchronizer::set_replication_priority(float p_priority) {
	ERR_FAIL_COND_MSG(!Math::is_finite(p_priority), "Replication priority must be finite.");
	replication_priority = MAX(p_priority, 0.0f);
}

void MultiplayerSynchronizer::set_priority_distance(real_t p_distance) {
	ERR_FAIL_COND_MSG(!(p_distance >= 0) || !Math::is_finite(p_distance), "Priority distance must be a finite value greater or equal to 0 (where 0 disables it).");
	priority_distance = p_distance;
}

bool MultiplayerSynchronizer::_is_relevant_to(int p_peer) {
	if (p_peer <= 0) {
		return false;
	}
	SceneMultiplayer *mp = Object::cast_to<SceneMultiplayer>(get_multiplayer().ptr());
	Node *viewer = mp ? mp->get_peer_view_node(p_peer) : nullptr;
	Node *root = get_root_node();
	if (!viewer || !root) {
		return true;
	}
	real_t dist_sq;
	if (Node2D *a2 = Object::cast_to<Node2D>(root)) {
		Node2D *b2 = Object::cast_to<Node2D>(viewer);
		if (!b2) {
			return true;
		}
		if (relevancy_frozen) {
			return fast_relevant_peers.has(p_peer);
		}
		dist_sq = a2->get_global_position().distance_squared_to(b2->get_global_position());
	}
#ifndef _3D_DISABLED
	else if (Node3D *a3 = Object::cast_to<Node3D>(root)) {
		Node3D *b3 = Object::cast_to<Node3D>(viewer);
		if (!b3) {
			return true;
		}
		if (relevancy_frozen) {
			return fast_relevant_peers.has(p_peer);
		}
		dist_sq = a3->get_global_position().distance_squared_to(b3->get_global_position());
	}
#endif
	else {
		return true;
	}
	const bool was = relevant_peers.has(p_peer);
	const real_t radius = was ? relevancy_radius * 1.1f : relevancy_radius;
	const bool relevant = dist_sq <= radius * radius;
	if (relevant != was) {
		if (relevant) {
			relevant_peers.insert(p_peer);
		} else {
			relevant_peers.erase(p_peer);
		}
	}
	return relevant;
}

uint32_t MultiplayerSynchronizer::get_net_id() const {
	return net_id;
}

void MultiplayerSynchronizer::set_net_id(uint32_t p_net_id) {
	net_id = p_net_id;
}

bool MultiplayerSynchronizer::update_outbound_sync_time(uint64_t p_usec) {
	if (last_sync_usec == p_usec) {
		// last_sync_usec has been updated in this frame.
		return true;
	}
	if (p_usec < last_sync_usec + sync_interval_usec) {
		// Too soon, should skip this synchronization frame.
		return false;
	}
	last_sync_usec = p_usec;
	return true;
}

bool MultiplayerSynchronizer::update_inbound_sync_time(uint16_t p_network_time) {
	if (!sync_started) {
		sync_started = true;
	} else if (p_network_time <= last_inbound_sync && last_inbound_sync - p_network_time < 32767) {
		return false;
	}
	last_inbound_sync = p_network_time;
	return true;
}

PackedStringArray MultiplayerSynchronizer::get_configuration_warnings() const {
	PackedStringArray warnings = Node::get_configuration_warnings();

	if (root_path.is_empty() || !has_node(root_path)) {
		warnings.push_back(RTR("A valid NodePath must be set in the \"Root Path\" property in order for MultiplayerSynchronizer to be able to synchronize properties."));
	}

	return warnings;
}

Error MultiplayerSynchronizer::get_state(const List<NodePath> &p_properties, Object *p_obj, Vector<Variant> &r_variant, Vector<const Variant *> &r_variant_ptrs) {
	ERR_FAIL_NULL_V(p_obj, ERR_INVALID_PARAMETER);
	r_variant.resize(p_properties.size());
	r_variant_ptrs.resize(r_variant.size());
	int i = 0;
	for (const NodePath &prop : p_properties) {
		bool valid = false;
		const Object *obj = _get_prop_target(p_obj, prop);
		ERR_FAIL_NULL_V(obj, FAILED);
		r_variant.write[i] = obj->get_indexed(prop.get_subnames(), &valid);
		r_variant_ptrs.write[i] = &r_variant[i];
		ERR_FAIL_COND_V_MSG(!valid, ERR_INVALID_DATA, vformat("Property '%s' not found.", prop));
		i++;
	}
	return OK;
}

Error MultiplayerSynchronizer::set_state(const List<NodePath> &p_properties, Object *p_obj, const Vector<Variant> &p_state) {
	ERR_FAIL_NULL_V(p_obj, ERR_INVALID_PARAMETER);
	int i = 0;
	for (const NodePath &prop : p_properties) {
		Object *obj = _get_prop_target(p_obj, prop);
		ERR_FAIL_NULL_V(obj, FAILED);
		obj->set_indexed(prop.get_subnames(), p_state[i]);
		i += 1;
	}
	return OK;
}

Error MultiplayerSynchronizer::encode_state_quantized(const Variant **p_variants, const int *p_precisions, int p_count, uint8_t *p_buffer, int &r_len, bool p_allow_object_decoding, int *r_offsets, const SceneReplicationConfig::QuantizeRange *p_ranges) {
	r_len = 0;
	for (int i = 0; i < p_count; i++) {
		if (r_offsets) {
			r_offsets[i] = r_len;
		}
		const Variant &v = *p_variants[i];
		if (p_precisions && p_ranges && p_precisions[i] == SceneReplicationConfig::PRECISION_RANGED) {
			const Variant::Type type = v.get_type();
			const int nbits = _ranged_bit_count(type, p_ranges[i].bits);
			if (nbits > 0) {
				const int nbytes = (nbits + 7) >> 3;
				if (p_buffer) {
					p_buffer[r_len] = (uint8_t)type;
					memset(&p_buffer[r_len + 1], 0, nbytes);
					_encode_ranged(v, type, p_ranges[i], &p_buffer[r_len + 1]);
				}
				r_len += 1 + nbytes;
				continue;
			}
		}
		if (p_precisions && p_precisions[i] == SceneReplicationConfig::PRECISION_HALF) {
			const Variant::Type type = v.get_type();
			const int nc = _half_float_component_count(type);
			if (nc > 0) {
				if (p_buffer) {
					p_buffer[r_len] = (uint8_t)type;
					float components[4];
					_variant_to_floats(v, type, components);
					for (int c = 0; c < nc; c++) {
						float f = components[c];
						if (Math::is_finite(f)) {
							f = CLAMP(f, -65504.0f, 65504.0f);
						}
						encode_uint16(Math::make_half_float(f), &p_buffer[r_len + 1 + c * 2]);
					}
				}
				r_len += 1 + nc * 2;
				continue;
			}
		}
		int size = 0;
		Error err = MultiplayerAPI::encode_and_compress_variant(v, p_buffer ? p_buffer + r_len : nullptr, size, p_allow_object_decoding);
		ERR_FAIL_COND_V(err != OK, err);
		r_len += size;
	}
	if (r_offsets) {
		r_offsets[p_count] = r_len;
	}
	return OK;
}

Error MultiplayerSynchronizer::decode_state_quantized(Vector<Variant> &r_variants, const int *p_precisions, const uint8_t *p_buffer, int p_len, int &r_len, bool p_allow_object_decoding, int *r_offsets, const SceneReplicationConfig::QuantizeRange *p_ranges) {
	r_len = 0;
	const int count = r_variants.size();
	for (int i = 0; i < count; i++) {
		ERR_FAIL_COND_V(r_len >= p_len, ERR_INVALID_DATA);
		if (r_offsets) {
			r_offsets[i] = r_len;
		}
		if (p_precisions && p_ranges && p_precisions[i] == SceneReplicationConfig::PRECISION_RANGED) {
			const Variant::Type type = (Variant::Type)(p_buffer[r_len] & 0x3F);
			const int nbits = _ranged_bit_count(type, p_ranges[i].bits);
			if (nbits > 0) {
				const int nbytes = (nbits + 7) >> 3;
				ERR_FAIL_COND_V(r_len + 1 + nbytes > p_len, ERR_INVALID_DATA);
				r_variants.write[i] = _decode_ranged(type, p_ranges[i], &p_buffer[r_len + 1]);
				r_len += 1 + nbytes;
				continue;
			}
		}
		if (p_precisions && p_precisions[i] == SceneReplicationConfig::PRECISION_HALF) {
			const Variant::Type type = (Variant::Type)(p_buffer[r_len] & 0x3F);
			const int nc = _half_float_component_count(type);
			if (nc > 0) {
				ERR_FAIL_COND_V(r_len + 1 + nc * 2 > p_len, ERR_INVALID_DATA);
				float components[4] = { 0, 0, 0, 0 };
				for (int c = 0; c < nc; c++) {
					components[c] = Math::half_to_float(decode_uint16(&p_buffer[r_len + 1 + c * 2]));
				}
				r_variants.write[i] = _floats_to_variant(type, components);
				r_len += 1 + nc * 2;
				continue;
			}
		}
		int vlen = 0;
		Error err = MultiplayerAPI::decode_and_decompress_variant(r_variants.write[i], &p_buffer[r_len], p_len - r_len, &vlen, p_allow_object_decoding);
		ERR_FAIL_COND_V(err != OK, err);
		r_len += vlen;
	}
	if (r_offsets) {
		r_offsets[count] = r_len;
	}
	return OK;
}

bool MultiplayerSynchronizer::is_visibility_public() const {
	return peer_visibility.has(0);
}

void MultiplayerSynchronizer::set_visibility_public(bool p_visible) {
	set_visibility_for(0, p_visible);
}

bool MultiplayerSynchronizer::is_visible_to(int p_peer) {
	if (visibility_filters.size()) {
		Variant arg = p_peer;
		const Variant *argv[1] = { &arg };
		for (Callable filter : visibility_filters) {
			Variant ret;
			Callable::CallError err;
			filter.callp(argv, 1, ret, err);
			ERR_FAIL_COND_V(err.error != Callable::CallError::CALL_OK || ret.get_type() != Variant::BOOL, false);
			if (!ret.operator bool()) {
				return false;
			}
		}
	}
	if (!peer_visibility.has(0) && !peer_visibility.has(p_peer)) {
		return false;
	}
	if (relevancy_radius > 0) {
		return _is_relevant_to(p_peer);
	}
	return true;
}

void MultiplayerSynchronizer::add_visibility_filter(Callable p_callback) {
	visibility_filters.insert(p_callback);
	_update_process();
}

void MultiplayerSynchronizer::remove_visibility_filter(Callable p_callback) {
	visibility_filters.erase(p_callback);
	_update_process();
}

void MultiplayerSynchronizer::set_visibility_for(int p_peer, bool p_visible) {
	if (peer_visibility.has(p_peer) == p_visible) {
		return;
	}
	if (p_visible) {
		peer_visibility.insert(p_peer);
	} else {
		peer_visibility.erase(p_peer);
	}
	update_visibility(p_peer);
}

bool MultiplayerSynchronizer::get_visibility_for(int p_peer) const {
	return peer_visibility.has(p_peer);
}

void MultiplayerSynchronizer::set_visibility_update_mode(VisibilityUpdateMode p_mode) {
	visibility_update_mode = p_mode;
	_update_process();
}

MultiplayerSynchronizer::VisibilityUpdateMode MultiplayerSynchronizer::get_visibility_update_mode() const {
	return visibility_update_mode;
}

void MultiplayerSynchronizer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_root_path", "path"), &MultiplayerSynchronizer::set_root_path);
	ClassDB::bind_method(D_METHOD("get_root_path"), &MultiplayerSynchronizer::get_root_path);

	ClassDB::bind_method(D_METHOD("set_replication_interval", "milliseconds"), &MultiplayerSynchronizer::set_replication_interval);
	ClassDB::bind_method(D_METHOD("get_replication_interval"), &MultiplayerSynchronizer::get_replication_interval);

	ClassDB::bind_method(D_METHOD("set_delta_interval", "milliseconds"), &MultiplayerSynchronizer::set_delta_interval);
	ClassDB::bind_method(D_METHOD("get_delta_interval"), &MultiplayerSynchronizer::get_delta_interval);

	ClassDB::bind_method(D_METHOD("set_replication_config", "config"), &MultiplayerSynchronizer::set_replication_config);
	ClassDB::bind_method(D_METHOD("get_replication_config"), &MultiplayerSynchronizer::get_replication_config);

	ClassDB::bind_method(D_METHOD("set_visibility_update_mode", "mode"), &MultiplayerSynchronizer::set_visibility_update_mode);
	ClassDB::bind_method(D_METHOD("get_visibility_update_mode"), &MultiplayerSynchronizer::get_visibility_update_mode);
	ClassDB::bind_method(D_METHOD("update_visibility", "for_peer"), &MultiplayerSynchronizer::update_visibility, DEFVAL(0));

	ClassDB::bind_method(D_METHOD("set_visibility_public", "visible"), &MultiplayerSynchronizer::set_visibility_public);
	ClassDB::bind_method(D_METHOD("is_visibility_public"), &MultiplayerSynchronizer::is_visibility_public);

	ClassDB::bind_method(D_METHOD("add_visibility_filter", "filter"), &MultiplayerSynchronizer::add_visibility_filter);
	ClassDB::bind_method(D_METHOD("remove_visibility_filter", "filter"), &MultiplayerSynchronizer::remove_visibility_filter);
	ClassDB::bind_method(D_METHOD("set_visibility_for", "peer", "visible"), &MultiplayerSynchronizer::set_visibility_for);
	ClassDB::bind_method(D_METHOD("get_visibility_for", "peer"), &MultiplayerSynchronizer::get_visibility_for);

	ClassDB::bind_method(D_METHOD("set_interpolation_delay", "delay"), &MultiplayerSynchronizer::set_interpolation_delay);
	ClassDB::bind_method(D_METHOD("get_interpolation_delay"), &MultiplayerSynchronizer::get_interpolation_delay);
	ClassDB::bind_method(D_METHOD("reset_interpolation"), &MultiplayerSynchronizer::reset_interpolation);
	ClassDB::bind_method(D_METHOD("get_view_time"), &MultiplayerSynchronizer::get_view_time);
	ClassDB::bind_method(D_METHOD("set_input_authority", "peer"), &MultiplayerSynchronizer::set_input_authority);
	ClassDB::bind_method(D_METHOD("get_input_authority"), &MultiplayerSynchronizer::get_input_authority);
	ClassDB::bind_method(D_METHOD("is_input_authority"), &MultiplayerSynchronizer::is_input_authority);
	ClassDB::bind_method(D_METHOD("submit_input", "input"), &MultiplayerSynchronizer::submit_input);
	ClassDB::bind_method(D_METHOD("pop_input"), &MultiplayerSynchronizer::pop_input);
	ClassDB::bind_method(D_METHOD("get_pending_input_count"), &MultiplayerSynchronizer::get_pending_input_count);
	ClassDB::bind_method(D_METHOD("set_adaptive_input_buffer", "enabled"), &MultiplayerSynchronizer::set_adaptive_input_buffer);
	ClassDB::bind_method(D_METHOD("is_adaptive_input_buffer"), &MultiplayerSynchronizer::is_adaptive_input_buffer);
	ClassDB::bind_method(D_METHOD("set_physics_rollback", "enabled"), &MultiplayerSynchronizer::set_physics_rollback);
	ClassDB::bind_method(D_METHOD("is_physics_rollback"), &MultiplayerSynchronizer::is_physics_rollback);
	ClassDB::bind_method(D_METHOD("get_input_buffer_target"), &MultiplayerSynchronizer::get_input_buffer_target);
	ClassDB::bind_method(D_METHOD("get_input_buffer_offset"), &MultiplayerSynchronizer::get_input_buffer_offset);
	ClassDB::bind_method(D_METHOD("get_input_time_scale"), &MultiplayerSynchronizer::get_input_time_scale);
	ClassDB::bind_method(D_METHOD("get_unacknowledged_input_count"), &MultiplayerSynchronizer::get_unacknowledged_input_count);
	ClassDB::bind_method(D_METHOD("set_correction_smoothing", "time"), &MultiplayerSynchronizer::set_correction_smoothing);
	ClassDB::bind_method(D_METHOD("get_correction_smoothing"), &MultiplayerSynchronizer::get_correction_smoothing);
	ClassDB::bind_method(D_METHOD("set_correction_snap_distance", "distance"), &MultiplayerSynchronizer::set_correction_snap_distance);
	ClassDB::bind_method(D_METHOD("get_correction_snap_distance"), &MultiplayerSynchronizer::get_correction_snap_distance);
	ClassDB::bind_method(D_METHOD("set_correction_node", "path"), &MultiplayerSynchronizer::set_correction_node);
	ClassDB::bind_method(D_METHOD("get_correction_node"), &MultiplayerSynchronizer::get_correction_node);
	ClassDB::bind_method(D_METHOD("rewind", "time"), &MultiplayerSynchronizer::rewind);
	ClassDB::bind_method(D_METHOD("restore"), &MultiplayerSynchronizer::restore);
	ClassDB::bind_method(D_METHOD("is_rewound"), &MultiplayerSynchronizer::is_rewound);

	ClassDB::bind_method(D_METHOD("set_relevancy_radius", "radius"), &MultiplayerSynchronizer::set_relevancy_radius);
	ClassDB::bind_method(D_METHOD("get_relevancy_radius"), &MultiplayerSynchronizer::get_relevancy_radius);
	ClassDB::bind_method(D_METHOD("set_replication_priority", "priority"), &MultiplayerSynchronizer::set_replication_priority);
	ClassDB::bind_method(D_METHOD("get_replication_priority"), &MultiplayerSynchronizer::get_replication_priority);
	ClassDB::bind_method(D_METHOD("set_priority_distance", "distance"), &MultiplayerSynchronizer::set_priority_distance);
	ClassDB::bind_method(D_METHOD("get_priority_distance"), &MultiplayerSynchronizer::get_priority_distance);

	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "root_path"), "set_root_path", "get_root_path");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "replication_interval", PROPERTY_HINT_RANGE, "0,5,0.001,suffix:s"), "set_replication_interval", "get_replication_interval");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "delta_interval", PROPERTY_HINT_RANGE, "0,5,0.001,suffix:s"), "set_delta_interval", "get_delta_interval");
	ADD_PROPERTY(PropertyInfo(Variant::OBJECT, "replication_config", PROPERTY_HINT_RESOURCE_TYPE, "SceneReplicationConfig", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_EDITOR_INSTANTIATE_OBJECT), "set_replication_config", "get_replication_config");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "visibility_update_mode", PROPERTY_HINT_ENUM, "Idle,Physics,None"), "set_visibility_update_mode", "get_visibility_update_mode");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "public_visibility"), "set_visibility_public", "is_visibility_public");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "interpolation_delay", PROPERTY_HINT_RANGE, "0,1,0.001,or_greater,suffix:s"), "set_interpolation_delay", "get_interpolation_delay");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "relevancy_radius", PROPERTY_HINT_RANGE, "0,10000,0.1,or_greater"), "set_relevancy_radius", "get_relevancy_radius");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "input_authority", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NONE), "set_input_authority", "get_input_authority");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "adaptive_input_buffer"), "set_adaptive_input_buffer", "is_adaptive_input_buffer");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "physics_rollback"), "set_physics_rollback", "is_physics_rollback");
	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "correction_node", PROPERTY_HINT_NODE_PATH_VALID_TYPES, "Node2D,Node3D"), "set_correction_node", "get_correction_node");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "correction_smoothing", PROPERTY_HINT_RANGE, "0,1,0.001,or_greater,suffix:s"), "set_correction_smoothing", "get_correction_smoothing");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "correction_snap_distance", PROPERTY_HINT_RANGE, "0,100,0.01,or_greater"), "set_correction_snap_distance", "get_correction_snap_distance");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "replication_priority", PROPERTY_HINT_RANGE, "0,100,0.01,or_greater"), "set_replication_priority", "get_replication_priority");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "priority_distance", PROPERTY_HINT_RANGE, "0,10000,0.1,or_greater"), "set_priority_distance", "get_priority_distance");

	BIND_ENUM_CONSTANT(VISIBILITY_PROCESS_IDLE);
	BIND_ENUM_CONSTANT(VISIBILITY_PROCESS_PHYSICS);
	BIND_ENUM_CONSTANT(VISIBILITY_PROCESS_NONE);

	ADD_SIGNAL(MethodInfo("synchronized"));
	ADD_SIGNAL(MethodInfo("delta_synchronized"));
	ADD_SIGNAL(MethodInfo("replay_input", PropertyInfo(Variant::NIL, "input", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NIL_IS_VARIANT)));
	ADD_SIGNAL(MethodInfo("visibility_changed", PropertyInfo(Variant::INT, "for_peer")));
}

void MultiplayerSynchronizer::_notification(int p_what) {
#ifdef TOOLS_ENABLED
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
#endif
	if (root_path.is_empty()) {
		return;
	}

	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			_start();
		} break;

		case NOTIFICATION_EXIT_TREE: {
			_stop();
		} break;

		case NOTIFICATION_INTERNAL_PROCESS:
		case NOTIFICATION_INTERNAL_PHYSICS_PROCESS: {
			// Relevancy alone cannot change faster than state is sent.
			if (sync_interval_usec > 0 && relevancy_radius > 0 && visibility_filters.is_empty() && fast_relevancy_synced && fast_relevancy_dirty.is_empty()) {
				const uint64_t now = OS::get_singleton()->get_ticks_usec();
				if (now < last_relevancy_usec + sync_interval_usec) {
					break;
				}
				last_relevancy_usec = now;
			}
			update_visibility(0);
		} break;
	}
}

void MultiplayerSynchronizer::set_replication_interval(double p_interval) {
	ERR_FAIL_COND_MSG(!(p_interval >= 0) || !Math::is_finite(p_interval), "Interval must be a finite value greater or equal to 0 (where 0 means default)");
	sync_interval_usec = uint64_t(MIN(p_interval, 86400.0) * 1000 * 1000);
}

double MultiplayerSynchronizer::get_replication_interval() const {
	return double(sync_interval_usec) / 1000.0 / 1000.0;
}

void MultiplayerSynchronizer::set_delta_interval(double p_interval) {
	ERR_FAIL_COND_MSG(!(p_interval >= 0) || !Math::is_finite(p_interval), "Interval must be a finite value greater or equal to 0 (where 0 means default)");
	delta_interval_usec = uint64_t(MIN(p_interval, 86400.0) * 1000 * 1000);
}

double MultiplayerSynchronizer::get_delta_interval() const {
	return double(delta_interval_usec) / 1000.0 / 1000.0;
}

void MultiplayerSynchronizer::set_replication_config(Ref<SceneReplicationConfig> p_config) {
	if (p_config == replication_config) {
		return;
	}
	reset_interpolation();
	clear_lag_history();
	replication_config = p_config;
	run_version++;
}

Ref<SceneReplicationConfig> MultiplayerSynchronizer::get_replication_config() {
	return replication_config;
}

void MultiplayerSynchronizer::update_visibility(int p_for_peer) {
#ifdef TOOLS_ENABLED
	if (Engine::get_singleton()->is_editor_hint()) {
		return;
	}
#endif
	Node *node = is_inside_tree() ? get_node_or_null(root_path) : nullptr;
	if (node && get_multiplayer()->has_multiplayer_peer() && is_multiplayer_authority()) {
		emit_signal(SceneStringName(visibility_changed), p_for_peer);
	}
}

void MultiplayerSynchronizer::set_root_path(const NodePath &p_path) {
	if (p_path == root_path) {
		return;
	}
	_stop();
	root_path = p_path;
	_start();
	update_configuration_warnings();
}

NodePath MultiplayerSynchronizer::get_root_path() const {
	return root_path;
}

void MultiplayerSynchronizer::set_multiplayer_authority(int p_peer_id, bool p_recursive) {
	if (get_multiplayer_authority() == p_peer_id) {
		return;
	}
	_stop();
	Node::set_multiplayer_authority(p_peer_id, p_recursive);
	_start();
}

Error MultiplayerSynchronizer::_watch_changes(uint64_t p_usec) {
	ERR_FAIL_COND_V(replication_config.is_null(), FAILED);
	const Ref<SceneReplicationConfig> config = replication_config;
	const List<NodePath> &props = config->get_watch_properties();
	const uint32_t layout = config->get_layout_version();
	const uint64_t run = run_version;
	if (props.size() != watchers.size()) {
		watchers.resize(props.size());
	}
	if (props.is_empty()) {
		return OK;
	}
	Node *node = get_root_node();
	ERR_FAIL_NULL_V(node, FAILED);
	int idx = -1;
	Watcher *ptr = watchers.ptrw();
	for (const NodePath &prop : props) {
		idx++;
		bool valid = false;
		const Object *obj = _get_prop_target(node, prop);
		ERR_CONTINUE_MSG(!obj, vformat("Node not found for property '%s'.", prop));
		Variant v = obj->get_indexed(prop.get_subnames(), &valid);
		if (run_version != run || config->get_layout_version() != layout) {
			return ERR_BUSY; // The getter restarted this synchronizer or changed its config.
		}
		ERR_CONTINUE_MSG(!valid, vformat("Property '%s' not found.", prop));
		Watcher &w = ptr[idx];
		if (w.prop != prop) {
			w.prop = prop;
			w.value = v.duplicate(true);
			w.last_change_usec = p_usec;
		} else if (!w.value.hash_compare(v)) {
			w.value = v.duplicate(true);
			w.last_change_usec = p_usec;
		}
	}
	return OK;
}

uint64_t MultiplayerSynchronizer::get_delta_indexes(uint64_t p_cur_usec, uint64_t p_last_usec) {
	if (last_watch_usec == p_cur_usec) {
		// We already watched for changes in this frame.
		if (watched_run != run_version || replication_config.is_null() || watched_layout != replication_config->get_layout_version()) {
			return 0; // The config changed since, watch again in the next pass.
		}
	} else if (p_cur_usec < p_last_usec + delta_interval_usec) {
		// Too soon skip delta synchronization.
		return 0;

	} else {
		// Watch for changes.
		Error err = _watch_changes(p_cur_usec);
		if (err == ERR_BUSY) {
			return 0; // Try again in the next pass.
		}
		ERR_FAIL_COND_V(err != OK, 0);
		last_watch_usec = p_cur_usec;
		watched_run = run_version;
		watched_layout = replication_config->get_layout_version();
	}

	uint64_t indexes = 0;
	const Watcher *ptr = watchers.size() ? watchers.ptr() : nullptr;
	for (int i = 0; i < watchers.size() && i < 64; i++) {
		if (ptr[i].last_change_usec > p_last_usec) {
			indexes |= 1ULL << i;
		}
	}
	return indexes;
}

List<Variant> MultiplayerSynchronizer::get_delta_state(uint64_t p_cur_usec, uint64_t p_last_usec, uint64_t &r_indexes) {
	r_indexes = get_delta_indexes(p_cur_usec, p_last_usec);
	List<Variant> out;
	for (int i = 0; i < watchers.size() && i < 64; i++) {
		if (r_indexes & (1ULL << i)) {
			out.push_back(watchers[i].value);
		}
	}
	return out;
}

List<NodePath> MultiplayerSynchronizer::get_delta_properties(uint64_t p_indexes) {
	List<NodePath> out;
	ERR_FAIL_COND_V(replication_config.is_null(), out);
	const List<NodePath> &watch_props = replication_config->get_watch_properties();
	int idx = 0;
	for (const NodePath &prop : watch_props) {
		if (idx >= 64) {
			break;
		}
		if ((p_indexes & (1ULL << idx++)) == 0) {
			continue;
		}
		out.push_back(prop);
	}
	return out;
}

SceneReplicationConfig *MultiplayerSynchronizer::get_replication_config_ptr() const {
	return replication_config.ptr();
}

MultiplayerSynchronizer::MultiplayerSynchronizer() {
	// Publicly visible by default.
	peer_visibility.insert(0);
}
