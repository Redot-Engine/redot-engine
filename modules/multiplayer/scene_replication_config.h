/**************************************************************************/
/*  scene_replication_config.h                                            */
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

#pragma once

/**
 * @file scene_replication_config.h
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "core/io/resource.h"
#include "core/variant/typed_array.h"

class SceneReplicationConfig : public Resource {
	GDCLASS(SceneReplicationConfig, Resource);
	OBJ_SAVE_TYPE(SceneReplicationConfig);
	RES_BASE_EXTENSION("repl");

public:
	enum ReplicationMode {
		REPLICATION_MODE_NEVER,
		REPLICATION_MODE_ALWAYS,
		REPLICATION_MODE_ON_CHANGE,
	};

	enum ReplicationPrecision {
		PRECISION_FULL,
		PRECISION_HALF,
		PRECISION_RANGED,
	};

	struct QuantizeRange {
		float min = -1024.0f;
		float max = 1024.0f;
		int bits = 16;
	};

	enum ReplicationInterpolation {
		INTERPOLATION_NONE,
		INTERPOLATION_LINEAR,
		INTERPOLATION_ANGLE,
	};

	enum ReplicationCondition {
		CONDITION_NONE,
		CONDITION_OWNER_ONLY,
		CONDITION_SKIP_OWNER,
	};

	enum Audience {
		AUDIENCE_OWNER,
		AUDIENCE_OTHERS,
		AUDIENCE_MAX,
	};

	struct PropertySet {
		List<NodePath> props;
		Vector<int> precisions;
		Vector<QuantizeRange> ranges;
		Vector<int> interpolations;
		bool reduced = false;
		bool interpolated = false;
	};

private:
	struct ReplicationProperty {
		NodePath name;
		bool spawn = true;
		ReplicationMode mode = REPLICATION_MODE_ALWAYS;
		ReplicationPrecision precision = PRECISION_FULL;
		ReplicationInterpolation interpolation = INTERPOLATION_NONE;
		ReplicationCondition condition = CONDITION_NONE;
		QuantizeRange range;

		bool operator==(const ReplicationProperty &p_to) {
			return name == p_to.name;
		}

		ReplicationProperty() {}

		ReplicationProperty(const NodePath &p_name) {
			name = p_name;
		}
	};

	List<ReplicationProperty> properties;
	List<NodePath> spawn_props;
	List<NodePath> sync_props;
	List<NodePath> watch_props;
	Vector<int> spawn_precisions;
	Vector<int> sync_precisions;
	Vector<int> watch_precisions;
	Vector<QuantizeRange> spawn_ranges;
	Vector<QuantizeRange> sync_ranges;
	Vector<QuantizeRange> watch_ranges;
	Vector<int> sync_interpolations;
	PropertySet spawn_sets[AUDIENCE_MAX];
	PropertySet sync_sets[AUDIENCE_MAX];
	uint64_t watch_masks[AUDIENCE_MAX] = {};
	bool conditional = false;
	bool dirty = false;
	uint32_t layout_version = 0; ///< Changes when the property lists are rebuilt.
	bool sync_interpolated = false;
	bool reduced_precision = false;
	bool spawn_reduced_precision = false;
	bool sync_reduced_precision = false;
	bool watch_reduced_precision = false;

	void _update();

public:
	uint32_t get_layout_version();

protected:
	static void _bind_methods();

	bool _set(const StringName &p_name, const Variant &p_value);
	bool _get(const StringName &p_name, Variant &r_ret) const;
	void _get_property_list(List<PropertyInfo> *p_list) const;

public:
	virtual void reset_state() override; ///< Required since we use variable amount of properties.

	TypedArray<NodePath> get_properties() const;

	void add_property(const NodePath &p_path, int p_index = -1);
	void remove_property(const NodePath &p_path);
	bool has_property(const NodePath &p_path) const;

	int property_get_index(const NodePath &p_path) const;
	bool property_get_spawn(const NodePath &p_path);
	void property_set_spawn(const NodePath &p_path, bool p_enabled);

	bool property_get_sync(const NodePath &p_path);
	void property_set_sync(const NodePath &p_path, bool p_enabled);

	bool property_get_watch(const NodePath &p_path);
	void property_set_watch(const NodePath &p_path, bool p_enabled);

	ReplicationMode property_get_replication_mode(const NodePath &p_path);
	void property_set_replication_mode(const NodePath &p_path, ReplicationMode p_mode);

	ReplicationPrecision property_get_precision(const NodePath &p_path);
	void property_set_precision(const NodePath &p_path, ReplicationPrecision p_precision);

	Vector2 property_get_quantization_range(const NodePath &p_path);
	void property_set_quantization_range(const NodePath &p_path, const Vector2 &p_range);
	int property_get_quantization_bits(const NodePath &p_path);
	void property_set_quantization_bits(const NodePath &p_path, int p_bits);

	ReplicationInterpolation property_get_interpolation(const NodePath &p_path);
	void property_set_interpolation(const NodePath &p_path, ReplicationInterpolation p_interpolation);

	ReplicationCondition property_get_condition(const NodePath &p_path);
	void property_set_condition(const NodePath &p_path, ReplicationCondition p_condition);

	bool has_conditions();
	const PropertySet &get_spawn_set(Audience p_audience);
	const PropertySet &get_sync_set(Audience p_audience);
	uint64_t get_watch_mask(Audience p_audience);

	bool is_sync_interpolated();
	const Vector<int> &get_sync_interpolations();

	bool has_reduced_precision();
	bool is_spawn_reduced_precision();
	bool is_sync_reduced_precision();
	bool is_watch_reduced_precision();

	const List<NodePath> &get_spawn_properties();
	const List<NodePath> &get_sync_properties();
	const List<NodePath> &get_watch_properties();

	const Vector<int> &get_spawn_precisions();
	const Vector<int> &get_sync_precisions();
	const Vector<int> &get_watch_precisions();

	const Vector<QuantizeRange> &get_spawn_ranges();
	const Vector<QuantizeRange> &get_sync_ranges();
	const Vector<QuantizeRange> &get_watch_ranges();

	SceneReplicationConfig() {}
};

VARIANT_ENUM_CAST(SceneReplicationConfig::ReplicationMode);
VARIANT_ENUM_CAST(SceneReplicationConfig::ReplicationPrecision);
VARIANT_ENUM_CAST(SceneReplicationConfig::ReplicationInterpolation);
VARIANT_ENUM_CAST(SceneReplicationConfig::ReplicationCondition);
