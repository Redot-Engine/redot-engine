/**************************************************************************/
/*  multiplayer_synchronizer.h                                            */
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
 * @file multiplayer_synchronizer.h
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "scene_replication_config.h"

#include "scene/main/node.h"

class MultiplayerSynchronizer : public Node {
	GDCLASS(MultiplayerSynchronizer, Node);

public:
	enum VisibilityUpdateMode {
		VISIBILITY_PROCESS_IDLE,
		VISIBILITY_PROCESS_PHYSICS,
		VISIBILITY_PROCESS_NONE,
	};

	struct InputEntry {
		uint32_t seq = 0;
		Variant input;
	};

	struct RewoundKinematic {
		ObjectID body;
		Variant physics_transform;
	};

private:
	struct Snapshot {
		double time_ms = 0;
		uint64_t layout = 0; ///< Identifies the properties the values belong to.
		Vector<Variant> values;
	};

	struct Watcher {
		NodePath prop;
		uint64_t last_change_usec = 0;
		Variant value;
	};

	Ref<SceneReplicationConfig> replication_config;
	NodePath root_path = NodePath(".."); ///< Start with parent, like with AnimationPlayer.
	uint64_t sync_interval_usec = 0;
	uint64_t delta_interval_usec = 0;
	VisibilityUpdateMode visibility_update_mode = VISIBILITY_PROCESS_IDLE;
	HashSet<Callable> visibility_filters;
	HashSet<int> peer_visibility;
	Vector<Watcher> watchers;
	uint64_t last_watch_usec = 0;
	uint64_t watched_run = 0;
	uint32_t watched_layout = 0;
	uint64_t run_version = 0; ///< Changes when the watched values are reset or the config is replaced.

	ObjectID root_node_cache;
	uint64_t last_sync_usec = 0;
	uint16_t last_inbound_sync = 0;
	uint32_t net_id = 0;
	uint32_t replication_slot = UINT32_MAX;
	bool sync_started = false;

	double interpolation_delay = 0.1;
	LocalVector<Snapshot> snapshots;
	bool snapshot_held = false;
	double sender_clock_offset = 0;
	int64_t sender_time_ms = 0;
	uint32_t last_sender_ms = 0;
	bool sender_clock_valid = false;
	double view_time_ms = -1;

	LocalVector<Snapshot> lag_history;
	double lag_window_ms = 0;
	Vector<Variant> rewind_saved;
	List<NodePath> rewind_saved_props;
	LocalVector<RewoundKinematic> rewound_kinematic; ///< Physics transforms of kinematic bodies moved by rewind().
	bool rewound = false;

	int input_authority = 0;
	LocalVector<InputEntry> pending_inputs;
	uint32_t next_input_seq = 1;
	uint32_t input_net_id = 0;
	bool inputs_dirty = false;
	int input_retries = 0;
	uint64_t last_input_send_usec = 0;
	LocalVector<InputEntry> input_queue;
	uint32_t last_received_input = 0;
	uint32_t last_processed_input = 0;
	bool adaptive_input_buffer = false;
	bool physics_rollback = false;
	int input_buffer_target = 1;
	bool input_refilling = true;
	int input_window_pops = 0;
	int input_window_min = INT_MAX;
	bool input_window_starved = false;
	float input_report_sum = 0;
	int input_report_count = 0;
	int8_t input_report = 0;
	float input_buffer_offset = 0;
	float input_time_integral = 0;

	double correction_smoothing = 0;
	real_t correction_snap_distance = 0;
	NodePath correction_node;
	bool correcting = false;
	Transform3D correction_rest_3d;
	Transform2D correction_rest_2d;
	uint64_t correction_usec = 0;

	real_t relevancy_radius = 0;
	float replication_priority = 1.0;
	real_t priority_distance = 0;
	HashSet<int> relevant_peers;
#ifdef DEBUG_ENABLED
	uint32_t debug_reconciles = 0;
	uint32_t debug_corrections = 0;
	double debug_error_sum = 0;
	double debug_error_max = 0;
#endif
	mutable bool correction_node_invalid_reported = false;
	HashSet<int> fast_relevant_peers;
	HashSet<int> fast_relevancy_dirty;
	bool fast_relevancy_synced = false;
	uint32_t fast_relevancy_epoch = 0;
	uint64_t last_relevancy_usec = 0;
	bool relevancy_frozen = false;

	bool _is_relevant_to(int p_peer);
	Node *_get_correction_node() const;
	void _restore_correction_rest(Node *p_visual);
	void _end_correction();
	uint64_t _get_sync_layout() const;
	void _apply_interpolated(const Vector<Variant> &p_from, const Vector<Variant> *p_to, real_t p_weight);

	static Object *_get_prop_target(Object *p_obj, const NodePath &p_prop);
	void _start();
	void _stop();
	void _restore_kinematic_bodies();
	void _update_process();
	Error _watch_changes(uint64_t p_usec);

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	static Error get_state(const List<NodePath> &p_properties, Object *p_obj, Vector<Variant> &r_variant, Vector<const Variant *> &r_variant_ptrs);
	static Error set_state(const List<NodePath> &p_properties, Object *p_obj, const Vector<Variant> &p_state);

	static Error encode_state_quantized(const Variant **p_variants, const int *p_precisions, int p_count, uint8_t *p_buffer, int &r_len, bool p_allow_object_decoding, int *r_offsets = nullptr, const SceneReplicationConfig::QuantizeRange *p_ranges = nullptr);
	static Error decode_state_quantized(Vector<Variant> &r_variants, const int *p_precisions, const uint8_t *p_buffer, int p_len, int &r_len, bool p_allow_object_decoding, int *r_offsets = nullptr, const SceneReplicationConfig::QuantizeRange *p_ranges = nullptr);

	Error apply_sync_state(const List<NodePath> &p_properties, Object *p_obj, const Vector<Variant> &p_state, bool p_has_time, uint32_t p_sender_ms, uint64_t p_local_usec);
	bool process_interpolation(uint64_t p_local_usec);
	void reset_interpolation();
	void shift_interpolation(double p_ms);
	double get_view_time() const;

	void record_lag_history(uint64_t p_usec, double p_window);
	void clear_lag_history();
	bool rewind(double p_time);
	void restore();
	bool is_rewound() const { return rewound; }

	static constexpr int MAX_PENDING_INPUTS = 256;
	static constexpr int MAX_INPUT_RETRIES = 20;
	static constexpr uint64_t INPUT_RETRY_USEC = 50000;
	static constexpr int MAX_QUEUED_INPUTS = 64;
	static constexpr int MAX_INPUT_BUFFER_TARGET = 16;
	static constexpr int INPUT_BUFFER_WINDOW = 64;
	static constexpr float INPUT_BUFFER_SETPOINT = 0.5f;

	void set_input_authority(int p_peer);
	int get_input_authority() const { return input_authority; }
	bool is_input_authority() const;
	int get_owner_peer() const { return input_authority ? input_authority : get_multiplayer_authority(); }
	SceneReplicationConfig::Audience get_audience_for(int p_peer) const { return p_peer == get_owner_peer() ? SceneReplicationConfig::AUDIENCE_OWNER : SceneReplicationConfig::AUDIENCE_OTHERS; }
	SceneReplicationConfig::Audience get_local_audience() const;
#ifdef DEBUG_ENABLED
	Dictionary take_prediction_stats();
	static double _prediction_error(const Variant &p_predicted, const Variant &p_actual);
	static double _prediction_magnitude(const Variant &p_value);
#endif
	int submit_input(const Variant &p_input);
	Variant pop_input();
	int get_pending_input_count() const { return input_queue.size(); }
	void set_adaptive_input_buffer(bool p_enabled);
	bool is_adaptive_input_buffer() const { return adaptive_input_buffer; }
	void set_physics_rollback(bool p_enabled) { physics_rollback = p_enabled; }
	bool is_physics_rollback() const { return physics_rollback; }
	int get_input_buffer_target() const { return input_buffer_target; }
	int8_t take_input_buffer_report();
	void receive_input_buffer_report(int8_t p_report);
	float get_input_buffer_offset() const { return input_buffer_offset; }
	float get_input_time_scale() const;
	int get_unacknowledged_input_count() const { return pending_inputs.size(); }
	void clear_inputs();

	const LocalVector<InputEntry> &get_pending_inputs() const { return pending_inputs; }
	bool has_inputs_to_send() const;
	bool take_inputs_due(uint64_t p_usec);
	uint32_t get_input_net_id() const { return input_net_id; }
	void set_input_net_id(uint32_t p_id) { input_net_id = p_id; }
	void queue_input(uint32_t p_seq, const Variant &p_input);
	uint32_t get_last_processed_input() const { return last_processed_input; }
	Error reconcile(const List<NodePath> &p_properties, Object *p_obj, const Vector<Variant> &p_state, uint32_t p_ack, uint64_t p_usec = 0);
	bool process_correction(uint64_t p_usec);
	bool is_correcting() const { return correcting; }
	void set_correction_smoothing(double p_time);
	double get_correction_smoothing() const { return correction_smoothing; }
	void set_correction_snap_distance(real_t p_distance);
	real_t get_correction_snap_distance() const { return correction_snap_distance; }
	void set_correction_node(const NodePath &p_path);
	NodePath get_correction_node() const { return correction_node; }
	void set_interpolation_delay(double p_delay);
	double get_interpolation_delay() const;

	void set_relevancy_radius(real_t p_radius);
	real_t get_relevancy_radius() const;
	void set_replication_priority(float p_priority);
	float get_replication_priority() const { return replication_priority; }
	void set_priority_distance(real_t p_distance);
	real_t get_priority_distance() const { return priority_distance; }

	void reset();
	Node *get_root_node();

	uint32_t get_net_id() const;
	void set_net_id(uint32_t p_net_id);
	uint32_t get_replication_slot() const { return replication_slot; }
	void set_replication_slot(uint32_t p_slot) { replication_slot = p_slot; }

	bool update_outbound_sync_time(uint64_t p_usec);
	bool update_inbound_sync_time(uint16_t p_network_time);

	PackedStringArray get_configuration_warnings() const override;

	void set_replication_interval(double p_interval);
	double get_replication_interval() const;

	void set_delta_interval(double p_interval);
	double get_delta_interval() const;

	void set_replication_config(Ref<SceneReplicationConfig> p_config);
	Ref<SceneReplicationConfig> get_replication_config();

	void set_root_path(const NodePath &p_path);
	NodePath get_root_path() const;
	virtual void set_multiplayer_authority(int p_peer_id, bool p_recursive = true) override;

	bool is_visibility_public() const;
	void set_visibility_public(bool p_public);
	bool has_visibility_filters() const { return !visibility_filters.is_empty(); }
	HashSet<int> &get_fast_relevant_peers() { return fast_relevant_peers; }
	HashSet<int> &get_relevant_peers() { return relevant_peers; }
	bool is_fast_relevancy_synced() const { return fast_relevancy_synced; }
	uint32_t get_fast_relevancy_epoch() const { return fast_relevancy_epoch; }
	void set_fast_relevancy_epoch(uint32_t p_epoch) { fast_relevancy_epoch = p_epoch; }
	void set_fast_relevancy_synced(bool p_synced) {
		fast_relevancy_synced = p_synced;
		fast_relevancy_dirty.clear();
	}
	void invalidate_fast_relevancy(int p_peer) {
		if (p_peer > 0 && fast_relevancy_synced) {
			fast_relevancy_dirty.insert(p_peer);
		} else {
			set_fast_relevancy_synced(false);
		}
	}
	HashSet<int> &get_fast_relevancy_dirty() { return fast_relevancy_dirty; }
	bool is_relevancy_frozen() const { return relevancy_frozen; }
	void set_relevancy_frozen(bool p_frozen) { relevancy_frozen = p_frozen; }
	bool is_visible_to(int p_peer);
	void set_visibility_for(int p_peer, bool p_visible);
	bool get_visibility_for(int p_peer) const;
	void update_visibility(int p_for_peer);
	void set_visibility_update_mode(VisibilityUpdateMode p_mode);
	void add_visibility_filter(Callable p_callback);
	void remove_visibility_filter(Callable p_callback);
	VisibilityUpdateMode get_visibility_update_mode() const;

	List<Variant> get_delta_state(uint64_t p_cur_usec, uint64_t p_last_usec, uint64_t &r_indexes);
	uint64_t get_delta_indexes(uint64_t p_cur_usec, uint64_t p_last_usec);
	uint64_t get_run_version() const { return run_version; }
	const Variant &get_watch_value(int p_index) const { return watchers[p_index].value; }
	List<NodePath> get_delta_properties(uint64_t p_indexes);
	SceneReplicationConfig *get_replication_config_ptr() const;

	MultiplayerSynchronizer();
};

VARIANT_ENUM_CAST(MultiplayerSynchronizer::VisibilityUpdateMode);
