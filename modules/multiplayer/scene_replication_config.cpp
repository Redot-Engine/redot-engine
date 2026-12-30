/**************************************************************************/
/*  scene_replication_config.cpp                                          */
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
 * @file scene_replication_config.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "scene_replication_config.h"

bool SceneReplicationConfig::_set(const StringName &p_name, const Variant &p_value) {
	String prop_name = p_name;

	if (prop_name.begins_with("properties/")) {
		int idx = prop_name.get_slicec('/', 1).to_int();
		String what = prop_name.get_slicec('/', 2);

		if (properties.size() == idx && what == "path") {
			ERR_FAIL_COND_V(p_value.get_type() != Variant::NODE_PATH, false);
			NodePath path = p_value;
			ERR_FAIL_COND_V(path.is_empty() || path.get_subname_count() == 0, false);
			add_property(path);
			return true;
		}
		ERR_FAIL_INDEX_V(idx, properties.size(), false);
		const ReplicationProperty &prop = properties.get(idx);
		if (what == "replication_mode") {
			ERR_FAIL_COND_V(p_value.get_type() != Variant::INT, false);
			ReplicationMode mode = (ReplicationMode)p_value.operator int();
			ERR_FAIL_COND_V(mode < REPLICATION_MODE_NEVER || mode > REPLICATION_MODE_ON_CHANGE, false);
			property_set_replication_mode(prop.name, mode);
			return true;
		} else if (what == "precision") {
			ERR_FAIL_COND_V(p_value.get_type() != Variant::INT, false);
			ReplicationPrecision precision = (ReplicationPrecision)p_value.operator int();
			ERR_FAIL_COND_V(precision < PRECISION_FULL || precision > PRECISION_RANGED, false);
			property_set_precision(prop.name, precision);
			return true;
		} else if (what == "quantization_range") {
			ERR_FAIL_COND_V(p_value.get_type() != Variant::VECTOR2, false);
			property_set_quantization_range(prop.name, p_value);
			return true;
		} else if (what == "quantization_bits") {
			ERR_FAIL_COND_V(p_value.get_type() != Variant::INT, false);
			property_set_quantization_bits(prop.name, p_value);
			return true;
		} else if (what == "interpolation") {
			ERR_FAIL_COND_V(p_value.get_type() != Variant::INT, false);
			ReplicationInterpolation interpolation = (ReplicationInterpolation)p_value.operator int();
			ERR_FAIL_COND_V(interpolation < INTERPOLATION_NONE || interpolation > INTERPOLATION_ANGLE, false);
			property_set_interpolation(prop.name, interpolation);
			return true;
		} else if (what == "condition") {
			ERR_FAIL_COND_V(p_value.get_type() != Variant::INT, false);
			ReplicationCondition condition = (ReplicationCondition)p_value.operator int();
			ERR_FAIL_COND_V(condition < CONDITION_NONE || condition > CONDITION_SKIP_OWNER, false);
			property_set_condition(prop.name, condition);
			return true;
		}
		ERR_FAIL_COND_V(p_value.get_type() != Variant::BOOL, false);
		if (what == "spawn") {
			property_set_spawn(prop.name, p_value);
			return true;
		} else if (what == "sync") {
			// Deprecated.
			property_set_sync(prop.name, p_value);
			return true;
		} else if (what == "watch") {
			// Deprecated.
			property_set_watch(prop.name, p_value);
			return true;
		}
	}
	return false;
}

bool SceneReplicationConfig::_get(const StringName &p_name, Variant &r_ret) const {
	String prop_name = p_name;

	if (prop_name.begins_with("properties/")) {
		int idx = prop_name.get_slicec('/', 1).to_int();
		String what = prop_name.get_slicec('/', 2);
		ERR_FAIL_INDEX_V(idx, properties.size(), false);
		const ReplicationProperty &prop = properties.get(idx);
		if (what == "path") {
			r_ret = prop.name;
			return true;
		} else if (what == "spawn") {
			r_ret = prop.spawn;
			return true;
		} else if (what == "replication_mode") {
			r_ret = prop.mode;
			return true;
		} else if (what == "precision") {
			r_ret = prop.precision;
			return true;
		} else if (what == "quantization_range") {
			r_ret = Vector2(prop.range.min, prop.range.max);
			return true;
		} else if (what == "quantization_bits") {
			r_ret = prop.range.bits;
			return true;
		} else if (what == "interpolation") {
			r_ret = prop.interpolation;
			return true;
		} else if (what == "condition") {
			r_ret = prop.condition;
			return true;
		}
	}
	return false;
}

void SceneReplicationConfig::_get_property_list(List<PropertyInfo> *p_list) const {
	for (int i = 0; i < properties.size(); i++) {
		p_list->push_back(PropertyInfo(Variant::STRING, "properties/" + itos(i) + "/path", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
		p_list->push_back(PropertyInfo(Variant::STRING, "properties/" + itos(i) + "/spawn", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
		p_list->push_back(PropertyInfo(Variant::INT, "properties/" + itos(i) + "/replication_mode", PROPERTY_HINT_ENUM, "Never,Always,On Change", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
		p_list->push_back(PropertyInfo(Variant::INT, "properties/" + itos(i) + "/precision", PROPERTY_HINT_ENUM, "Full,Half,Ranged", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
		if (properties.get(i).precision == PRECISION_RANGED) {
			p_list->push_back(PropertyInfo(Variant::VECTOR2, "properties/" + itos(i) + "/quantization_range", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
			p_list->push_back(PropertyInfo(Variant::INT, "properties/" + itos(i) + "/quantization_bits", PROPERTY_HINT_NONE, "", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
		}
		p_list->push_back(PropertyInfo(Variant::INT, "properties/" + itos(i) + "/interpolation", PROPERTY_HINT_ENUM, "None,Linear,Angle", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
		if (properties.get(i).condition != CONDITION_NONE) {
			p_list->push_back(PropertyInfo(Variant::INT, "properties/" + itos(i) + "/condition", PROPERTY_HINT_ENUM, "None,Owner Only,Skip Owner", PROPERTY_USAGE_NO_EDITOR | PROPERTY_USAGE_INTERNAL));
		}
	}
}

void SceneReplicationConfig::reset_state() {
	dirty = false;
	reduced_precision = false;
	spawn_reduced_precision = false;
	sync_reduced_precision = false;
	watch_reduced_precision = false;
	sync_interpolated = false;
	sync_interpolations.clear();
	properties.clear();
	sync_props.clear();
	spawn_props.clear();
	watch_props.clear();
	sync_precisions.clear();
	spawn_precisions.clear();
	watch_precisions.clear();
	sync_ranges.clear();
	spawn_ranges.clear();
	watch_ranges.clear();
	for (int a = 0; a < AUDIENCE_MAX; a++) {
		spawn_sets[a] = PropertySet();
		sync_sets[a] = PropertySet();
		watch_masks[a] = 0;
	}
	conditional = false;
}

TypedArray<NodePath> SceneReplicationConfig::get_properties() const {
	TypedArray<NodePath> paths;
	for (const ReplicationProperty &prop : properties) {
		paths.push_back(prop.name);
	}
	return paths;
}

void SceneReplicationConfig::add_property(const NodePath &p_path, int p_index) {
	ERR_FAIL_COND(properties.find(p_path));
	ERR_FAIL_COND(p_path == NodePath());

	if (p_index < 0 || p_index == properties.size()) {
		properties.push_back(ReplicationProperty(p_path));
		dirty = true;
		return;
	}

	ERR_FAIL_INDEX(p_index, properties.size());

	List<ReplicationProperty>::Element *I = properties.front();
	int c = 0;
	while (c < p_index) {
		I = I->next();
		c++;
	}
	properties.insert_before(I, ReplicationProperty(p_path));
	dirty = true;
}

void SceneReplicationConfig::remove_property(const NodePath &p_path) {
	properties.erase(p_path);
	dirty = true;
}

bool SceneReplicationConfig::has_property(const NodePath &p_path) const {
	for (const ReplicationProperty &property : properties) {
		if (property.name == p_path) {
			return true;
		}
	}
	return false;
}

int SceneReplicationConfig::property_get_index(const NodePath &p_path) const {
	int i = 0;
	for (List<ReplicationProperty>::ConstIterator itr = properties.begin(); itr != properties.end(); ++itr, ++i) {
		if (itr->name == p_path) {
			return i;
		}
	}
	ERR_FAIL_V(-1);
}

bool SceneReplicationConfig::property_get_spawn(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, false);
	return E->get().spawn;
}

void SceneReplicationConfig::property_set_spawn(const NodePath &p_path, bool p_enabled) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND(!E);
	if (E->get().spawn == p_enabled) {
		return;
	}
	E->get().spawn = p_enabled;
	dirty = true;
}

bool SceneReplicationConfig::property_get_sync(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, false);
	return E->get().mode == REPLICATION_MODE_ALWAYS;
}

void SceneReplicationConfig::property_set_sync(const NodePath &p_path, bool p_enabled) {
	if (p_enabled) {
		property_set_replication_mode(p_path, REPLICATION_MODE_ALWAYS);
	} else if (property_get_replication_mode(p_path) == REPLICATION_MODE_ALWAYS) {
		property_set_replication_mode(p_path, REPLICATION_MODE_NEVER);
	}
}

bool SceneReplicationConfig::property_get_watch(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, false);
	return E->get().mode == REPLICATION_MODE_ON_CHANGE;
}

void SceneReplicationConfig::property_set_watch(const NodePath &p_path, bool p_enabled) {
	if (p_enabled) {
		property_set_replication_mode(p_path, REPLICATION_MODE_ON_CHANGE);
	} else if (property_get_replication_mode(p_path) == REPLICATION_MODE_ON_CHANGE) {
		property_set_replication_mode(p_path, REPLICATION_MODE_NEVER);
	}
}

SceneReplicationConfig::ReplicationMode SceneReplicationConfig::property_get_replication_mode(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, REPLICATION_MODE_NEVER);
	return E->get().mode;
}

void SceneReplicationConfig::property_set_replication_mode(const NodePath &p_path, ReplicationMode p_mode) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND(!E);
	if (E->get().mode == p_mode) {
		return;
	}
	E->get().mode = p_mode;
	dirty = true;
}

SceneReplicationConfig::ReplicationPrecision SceneReplicationConfig::property_get_precision(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, PRECISION_FULL);
	return E->get().precision;
}

void SceneReplicationConfig::property_set_precision(const NodePath &p_path, ReplicationPrecision p_precision) {
	ERR_FAIL_COND(p_precision < PRECISION_FULL || p_precision > PRECISION_RANGED);
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND(!E);
	if (E->get().precision == p_precision) {
		return;
	}
	E->get().precision = p_precision;
	dirty = true;
}

Vector2 SceneReplicationConfig::property_get_quantization_range(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, Vector2());
	return Vector2(E->get().range.min, E->get().range.max);
}

void SceneReplicationConfig::property_set_quantization_range(const NodePath &p_path, const Vector2 &p_range) {
	const float range_min = p_range.x;
	const float range_max = p_range.y;
	ERR_FAIL_COND_MSG(!(range_min < range_max) || !Math::is_finite(range_max - range_min), "Quantization range must be finite with min < max in single precision.");
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND(!E);
	E->get().range.min = range_min;
	E->get().range.max = range_max;
	dirty = true;
}

int SceneReplicationConfig::property_get_quantization_bits(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, 0);
	return E->get().range.bits;
}

void SceneReplicationConfig::property_set_quantization_bits(const NodePath &p_path, int p_bits) {
	ERR_FAIL_COND_MSG(p_bits < 1 || p_bits > 30, "Quantization bits must be between 1 and 30.");
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND(!E);
	E->get().range.bits = p_bits;
	dirty = true;
}

SceneReplicationConfig::ReplicationInterpolation SceneReplicationConfig::property_get_interpolation(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, INTERPOLATION_NONE);
	return E->get().interpolation;
}

void SceneReplicationConfig::property_set_interpolation(const NodePath &p_path, ReplicationInterpolation p_interpolation) {
	ERR_FAIL_COND(p_interpolation < INTERPOLATION_NONE || p_interpolation > INTERPOLATION_ANGLE);
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND(!E);
	if (E->get().interpolation == p_interpolation) {
		return;
	}
	E->get().interpolation = p_interpolation;
	dirty = true;
}

bool SceneReplicationConfig::is_sync_interpolated() {
	if (dirty) {
		_update();
	}
	return sync_interpolated;
}

const Vector<int> &SceneReplicationConfig::get_sync_interpolations() {
	if (dirty) {
		_update();
	}
	return sync_interpolations;
}

bool SceneReplicationConfig::has_reduced_precision() {
	if (dirty) {
		_update();
	}
	return reduced_precision;
}

bool SceneReplicationConfig::is_spawn_reduced_precision() {
	if (dirty) {
		_update();
	}
	return spawn_reduced_precision;
}

bool SceneReplicationConfig::is_sync_reduced_precision() {
	if (dirty) {
		_update();
	}
	return sync_reduced_precision;
}

bool SceneReplicationConfig::is_watch_reduced_precision() {
	if (dirty) {
		_update();
	}
	return watch_reduced_precision;
}

void SceneReplicationConfig::_update() {
	if (!dirty) {
		return;
	}
	dirty = false;
	layout_version++;
	reduced_precision = false;
	spawn_reduced_precision = false;
	sync_reduced_precision = false;
	watch_reduced_precision = false;
	sync_props.clear();
	spawn_props.clear();
	watch_props.clear();
	sync_precisions.clear();
	spawn_precisions.clear();
	watch_precisions.clear();
	sync_ranges.clear();
	spawn_ranges.clear();
	watch_ranges.clear();
	sync_interpolated = false;
	sync_interpolations.clear();
	conditional = false;
	for (int a = 0; a < AUDIENCE_MAX; a++) {
		spawn_sets[a] = PropertySet();
		sync_sets[a] = PropertySet();
		watch_masks[a] = 0;
	}
	int watch_index = 0;
	for (const ReplicationProperty &prop : properties) {
		const bool prop_reduced = prop.precision != PRECISION_FULL;
		conditional |= prop.condition != CONDITION_NONE;
		for (int a = 0; a < AUDIENCE_MAX; a++) {
			if (prop.condition == (a == AUDIENCE_OWNER ? CONDITION_SKIP_OWNER : CONDITION_OWNER_ONLY)) {
				continue;
			}
			if (prop.spawn) {
				PropertySet &ps = spawn_sets[a];
				ps.props.push_back(prop.name);
				ps.precisions.push_back(prop.precision);
				ps.ranges.push_back(prop.range);
				ps.reduced |= prop_reduced;
			}
			if (prop.mode == REPLICATION_MODE_ALWAYS) {
				PropertySet &ps = sync_sets[a];
				ps.props.push_back(prop.name);
				ps.precisions.push_back(prop.precision);
				ps.ranges.push_back(prop.range);
				ps.interpolations.push_back(prop.interpolation);
				ps.reduced |= prop_reduced;
				ps.interpolated |= prop.interpolation != INTERPOLATION_NONE;
			} else if (prop.mode == REPLICATION_MODE_ON_CHANGE && watch_index < 64) {
				watch_masks[a] |= 1ULL << watch_index;
			}
		}
		if (prop.mode == REPLICATION_MODE_ON_CHANGE) {
			watch_index++;
		}
		if (prop_reduced) {
			reduced_precision = true;
		}
		if (prop.spawn) {
			spawn_props.push_back(prop.name);
			spawn_precisions.push_back(prop.precision);
			spawn_ranges.push_back(prop.range);
			spawn_reduced_precision |= prop_reduced;
		}
		switch (prop.mode) {
			case REPLICATION_MODE_ALWAYS:
				sync_props.push_back(prop.name);
				sync_precisions.push_back(prop.precision);
				sync_ranges.push_back(prop.range);
				sync_reduced_precision |= prop_reduced;
				sync_interpolations.push_back(prop.interpolation);
				sync_interpolated |= prop.interpolation != INTERPOLATION_NONE;
				break;
			case REPLICATION_MODE_ON_CHANGE:
				watch_props.push_back(prop.name);
				watch_precisions.push_back(prop.precision);
				watch_ranges.push_back(prop.range);
				watch_reduced_precision |= prop_reduced;
				break;
			default:
				break;
		}
	}
}

SceneReplicationConfig::ReplicationCondition SceneReplicationConfig::property_get_condition(const NodePath &p_path) {
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND_V(!E, CONDITION_NONE);
	return E->get().condition;
}

void SceneReplicationConfig::property_set_condition(const NodePath &p_path, ReplicationCondition p_condition) {
	ERR_FAIL_INDEX(p_condition, CONDITION_SKIP_OWNER + 1);
	List<ReplicationProperty>::Element *E = properties.find(p_path);
	ERR_FAIL_COND(!E);
	if (E->get().condition == p_condition) {
		return;
	}
	E->get().condition = p_condition;
	dirty = true;
}

bool SceneReplicationConfig::has_conditions() {
	if (dirty) {
		_update();
	}
	return conditional;
}

const SceneReplicationConfig::PropertySet &SceneReplicationConfig::get_spawn_set(Audience p_audience) {
	if (dirty) {
		_update();
	}
	return spawn_sets[p_audience];
}

const SceneReplicationConfig::PropertySet &SceneReplicationConfig::get_sync_set(Audience p_audience) {
	if (dirty) {
		_update();
	}
	return sync_sets[p_audience];
}

uint64_t SceneReplicationConfig::get_watch_mask(Audience p_audience) {
	if (dirty) {
		_update();
	}
	return watch_masks[p_audience];
}

const List<NodePath> &SceneReplicationConfig::get_spawn_properties() {
	if (dirty) {
		_update();
	}
	return spawn_props;
}

uint32_t SceneReplicationConfig::get_layout_version() {
	if (dirty) {
		_update();
	}
	return layout_version;
}

const List<NodePath> &SceneReplicationConfig::get_sync_properties() {
	if (dirty) {
		_update();
	}
	return sync_props;
}

const List<NodePath> &SceneReplicationConfig::get_watch_properties() {
	if (dirty) {
		_update();
	}
	return watch_props;
}

const Vector<int> &SceneReplicationConfig::get_spawn_precisions() {
	if (dirty) {
		_update();
	}
	return spawn_precisions;
}

const Vector<int> &SceneReplicationConfig::get_sync_precisions() {
	if (dirty) {
		_update();
	}
	return sync_precisions;
}

const Vector<int> &SceneReplicationConfig::get_watch_precisions() {
	if (dirty) {
		_update();
	}
	return watch_precisions;
}

const Vector<SceneReplicationConfig::QuantizeRange> &SceneReplicationConfig::get_spawn_ranges() {
	if (dirty) {
		_update();
	}
	return spawn_ranges;
}

const Vector<SceneReplicationConfig::QuantizeRange> &SceneReplicationConfig::get_sync_ranges() {
	if (dirty) {
		_update();
	}
	return sync_ranges;
}

const Vector<SceneReplicationConfig::QuantizeRange> &SceneReplicationConfig::get_watch_ranges() {
	if (dirty) {
		_update();
	}
	return watch_ranges;
}

void SceneReplicationConfig::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_properties"), &SceneReplicationConfig::get_properties);
	ClassDB::bind_method(D_METHOD("add_property", "path", "index"), &SceneReplicationConfig::add_property, DEFVAL(-1));
	ClassDB::bind_method(D_METHOD("has_property", "path"), &SceneReplicationConfig::has_property);
	ClassDB::bind_method(D_METHOD("remove_property", "path"), &SceneReplicationConfig::remove_property);
	ClassDB::bind_method(D_METHOD("property_get_index", "path"), &SceneReplicationConfig::property_get_index);
	ClassDB::bind_method(D_METHOD("property_get_spawn", "path"), &SceneReplicationConfig::property_get_spawn);
	ClassDB::bind_method(D_METHOD("property_set_spawn", "path", "enabled"), &SceneReplicationConfig::property_set_spawn);
	ClassDB::bind_method(D_METHOD("property_get_replication_mode", "path"), &SceneReplicationConfig::property_get_replication_mode);
	ClassDB::bind_method(D_METHOD("property_set_replication_mode", "path", "mode"), &SceneReplicationConfig::property_set_replication_mode);
	ClassDB::bind_method(D_METHOD("property_get_precision", "path"), &SceneReplicationConfig::property_get_precision);
	ClassDB::bind_method(D_METHOD("property_set_precision", "path", "precision"), &SceneReplicationConfig::property_set_precision);

	BIND_ENUM_CONSTANT(REPLICATION_MODE_NEVER);
	BIND_ENUM_CONSTANT(REPLICATION_MODE_ALWAYS);
	BIND_ENUM_CONSTANT(REPLICATION_MODE_ON_CHANGE);

	BIND_ENUM_CONSTANT(PRECISION_FULL);
	BIND_ENUM_CONSTANT(PRECISION_HALF);
	BIND_ENUM_CONSTANT(PRECISION_RANGED);

	ClassDB::bind_method(D_METHOD("property_get_quantization_range", "path"), &SceneReplicationConfig::property_get_quantization_range);
	ClassDB::bind_method(D_METHOD("property_set_quantization_range", "path", "range"), &SceneReplicationConfig::property_set_quantization_range);
	ClassDB::bind_method(D_METHOD("property_get_quantization_bits", "path"), &SceneReplicationConfig::property_get_quantization_bits);
	ClassDB::bind_method(D_METHOD("property_set_quantization_bits", "path", "bits"), &SceneReplicationConfig::property_set_quantization_bits);

	ClassDB::bind_method(D_METHOD("property_get_interpolation", "path"), &SceneReplicationConfig::property_get_interpolation);
	ClassDB::bind_method(D_METHOD("property_set_interpolation", "path", "interpolation"), &SceneReplicationConfig::property_set_interpolation);

	BIND_ENUM_CONSTANT(INTERPOLATION_NONE);
	BIND_ENUM_CONSTANT(INTERPOLATION_LINEAR);
	BIND_ENUM_CONSTANT(INTERPOLATION_ANGLE);

	ClassDB::bind_method(D_METHOD("property_get_condition", "path"), &SceneReplicationConfig::property_get_condition);
	ClassDB::bind_method(D_METHOD("property_set_condition", "path", "condition"), &SceneReplicationConfig::property_set_condition);

	BIND_ENUM_CONSTANT(CONDITION_NONE);
	BIND_ENUM_CONSTANT(CONDITION_OWNER_ONLY);
	BIND_ENUM_CONSTANT(CONDITION_SKIP_OWNER);

	// Deprecated.
	ClassDB::bind_method(D_METHOD("property_get_sync", "path"), &SceneReplicationConfig::property_get_sync);
	ClassDB::bind_method(D_METHOD("property_set_sync", "path", "enabled"), &SceneReplicationConfig::property_set_sync);
	ClassDB::bind_method(D_METHOD("property_get_watch", "path"), &SceneReplicationConfig::property_get_watch);
	ClassDB::bind_method(D_METHOD("property_set_watch", "path", "enabled"), &SceneReplicationConfig::property_set_watch);
}
