/**************************************************************************/
/*  scene_replication_interface.h                                         */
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
 * @file scene_replication_interface.h
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "multiplayer_spawner.h"
#include "multiplayer_synchronizer.h"

#include "core/object/ref_counted.h"

class SceneMultiplayer;
class SceneCacheInterface;

class SceneReplicationInterface : public RefCounted {
	GDCLASS(SceneReplicationInterface, RefCounted);

private:
	struct TrackedNode {
		ObjectID id;
		uint32_t net_id = 0;
		uint32_t remote_peer = 0;
		ObjectID spawner;
		HashSet<ObjectID> synchronizers;

		bool operator==(const ObjectID &p_other) { return id == p_other; }

		TrackedNode() {}
		TrackedNode(const ObjectID &p_id) { id = p_id; }
		TrackedNode(const ObjectID &p_id, uint32_t p_net_id) {
			id = p_id;
			net_id = p_net_id;
		}
	};

	static constexpr int SYNC_HISTORY = 64;
	static constexpr int SYNC_SENT_RECORDS = 256;
	static constexpr uint32_t THREADED_SYNC_MIN_PEERS = 16;

	struct StateSnapshot {
		uint32_t tick = 0;
		bool valid = false;
		LocalVector<uint8_t> data;
		LocalVector<int> offsets;
	};

	struct StateHistory {
		StateSnapshot slots[SYNC_HISTORY];

		const StateSnapshot *find(uint32_t p_tick) const {
			const StateSnapshot &s = slots[p_tick % SYNC_HISTORY];
			return s.valid && s.tick == p_tick ? &s : nullptr;
		}
		StateSnapshot &write(uint32_t p_tick) {
			StateSnapshot &s = slots[p_tick % SYNC_HISTORY];
			s.tick = p_tick;
			s.valid = true;
			return s;
		}
	};

	struct SentEntry {
		uint32_t slot = 0;
		uint32_t tick = 0;
		uint32_t epoch = 0;
	};

	struct SyncBaseline {
		uint32_t acked_tick = 0;
		uint32_t epoch = 0;
		bool has_ack = false;
		uint8_t audience = SceneReplicationConfig::AUDIENCE_OTHERS;
	};

	struct SentRecord {
		uint16_t seq = 0;
		bool valid = false;
		LocalVector<SentEntry> entries;
	};

	struct PeerInfo {
		HashSet<ObjectID> sync_nodes;
		HashSet<ObjectID> spawn_nodes;
		LocalVector<uint64_t> last_watch_usecs; ///< Indexed by replication slot.
		HashMap<uint32_t, ObjectID> recv_sync_ids;
		HashMap<uint32_t, ObjectID> recv_nodes;
		uint16_t last_sent_sync = 0;
		LocalVector<float> sync_pending; ///< Accumulated priority, indexed by replication slot. Negative when nothing is pending.
		double sync_tokens = 0;
		uint64_t sync_budget_usec = 0;

		// Delta compression, sending side.
		uint16_t sync_send_seq = 0;
		LocalVector<SentRecord> sent_records;
		LocalVector<SyncBaseline> baselines; ///< Indexed by synchronizer replication slot.

		// Delta compression, receiving side.
		bool ack_started = false;
		bool ack_dirty = false;
		uint16_t ack_latest = 0;
		uint32_t ack_bits = 0;
	};

	struct RankedSync {
		float priority = 0;
		uint32_t slot = 0;
	};
	struct RankedSyncLower {
		bool operator()(const RankedSync &p_a, const RankedSync &p_b) const { return p_a.priority < p_b.priority; }
	};

	struct EncodedState {
		uint64_t tick = 0;
		uint64_t indexes = 0;
		bool valid = false;
		Vector<uint8_t> data;
		LocalVector<int> offsets;
		StateHistory *history = nullptr;
	};

	/// Changed properties of a synchronizer, valid until it restarts or its config changes.
	struct PendingDelta {
		ObjectID oid;
		uint64_t indexes = 0;
		uint64_t run = 0;
		uint32_t layout = 0;
		uint32_t slot = UINT32_MAX;
	};

	/// Replication state.
	/// @{
	HashMap<int, PeerInfo> peers_info;
	uint32_t last_net_id = 0;
	HashMap<ObjectID, TrackedNode> tracked_nodes;
	HashMap<ObjectID, uint32_t> remote_spawn_counts;
	RBSet<ObjectID> spawned_nodes;
	HashSet<ObjectID> sync_nodes;
	/// @}

	struct RelevancyGrid {
		struct Entry {
			int peer = 0;
			Vector3 position;
		};
		struct Layer {
			HashMap<Vector3i, LocalVector<Entry>> cells;
			HashSet<int> always;
		};
		Layer layers[2]; // 2D, 3D.
		real_t cell = 0;
		uint32_t peer_count = 0;
		bool dirty = true;
		HashMap<int, int> peer_layers; ///< -1 without a view node, -2 when it is outside the grid.
		// Peers that changed layer, so synchronizers re-evaluate them. moved[i] is epoch moved_base + i + 1.
		LocalVector<int> moved;
		uint32_t moved_base = 0;
		uint32_t epoch = 0;
	};
	RelevancyGrid relevancy_grid;
	HashSet<int> relevancy_desired;
	LocalVector<int> relevancy_desired_list;
	LocalVector<int> relevancy_changed;

	void _rebuild_relevancy_grid();
	bool _update_relevancy_fast(MultiplayerSynchronizer *p_sync);

	/// Pending local spawn information (handles spawning nested nodes during ready).
	HashSet<ObjectID> spawn_queue;

	struct SyncSendState {
		uint64_t tick = 0;
		ObjectID oid;
		uint32_t net_id = 0;
		int owner = 0; ///< Peer receiving the owner audience, 0 without conditions.
		int input_authority = 0;
		uint32_t last_input = 0;
		int8_t input_report = 0;
		bool due = false;
		bool needed = false;
		int8_t layer = -1;
		float priority = 0;
		real_t falloff = 0;
		Vector3 position;
		bool has_state[2] = {}; ///< Others, owner. The caches can move while preparing, so no pointers.
	};
	struct SyncSendJob {
		int peer = 0;
		PeerInfo *info = nullptr;
		uint16_t sync_net_time = 0;
		int8_t viewer_layer = -1;
		Vector3 viewer_position;
		LocalVector<ObjectID> syncs;
		LocalVector<uint32_t> slots;
		LocalVector<RankedSync> ranked;
		LocalVector<uint8_t> delta;
		LocalVector<uint8_t> packet;
		LocalVector<uint8_t> out;
		LocalVector<int> out_sizes;
#ifdef DEBUG_ENABLED
		LocalVector<Pair<ObjectID, int>> profile;
#endif
	};
	ObjectID spawn_batch_oid; ///< Node whose generic spawn packet is reused during one relevancy pass.
	PackedByteArray spawn_batch_packet;
	LocalVector<SyncSendState> send_states; ///< Indexed by replication slot.
	LocalVector<SyncSendJob> send_jobs;
	uint64_t send_usec = 0;
	bool send_profiling = false;

	void _prepare_send_state(MultiplayerSynchronizer *p_sync, SyncSendState &r_state);
	void _build_sync_packets(uint32_t p_index, void *p_unused);
	void _prioritize_syncs(SyncSendJob &p_job);

	/// @name Pending Remote Spawn Information.
	/// @{
	ObjectID pending_spawn;
	int pending_spawn_remote = 0;
	const uint8_t *pending_buffer = nullptr;
	int pending_buffer_size = 0;
	List<uint32_t> pending_sync_net_ids;
	/// @}
	/// @name Replicator Config
	/// @{
	SceneMultiplayer *multiplayer = nullptr;
	SceneCacheInterface *multiplayer_cache = nullptr;
	PackedByteArray packet_cache;
	LocalVector<uint8_t> delta_packet;
	uint64_t network_tick = 0;
	int sync_bandwidth_limit = 0;
	bool sync_delta_compression = true;
	uint32_t sync_slot_count = 0;
	uint64_t topology_version = 0;
	uint64_t verified_version = 0; ///< Topology version when the network IDs to send were verified.
	uint64_t hidden_version = 0; ///< Incremented when a synchronizer is hidden from a peer.
	LocalVector<PendingDelta> pending_deltas;
	bool sending_syncs = false;
	int8_t pending_delta_compression = -1;
	LocalVector<uint32_t> free_sync_slots;
	HashMap<ObjectID, StateHistory> sync_history;
	HashMap<ObjectID, StateHistory> sync_history_owner;
	HashMap<ObjectID, StateHistory> recv_history;
	LocalVector<uint8_t> rebuild_scratch;
	LocalVector<EncodedState> sync_state_cache; ///< Indexed by replication slot.
	LocalVector<EncodedState> sync_state_cache_owner; ///< Owner audience, for configs with conditions.
	LocalVector<EncodedState> delta_state_cache; ///< Indexed by replication slot.
	EncodedState *_get_state_cache(LocalVector<EncodedState> &p_cache, const MultiplayerSynchronizer *p_sync);
	HashSet<ObjectID> interpolating_syncs;
	HashSet<ObjectID> correcting_syncs;
	HashSet<ObjectID> input_senders;
	HashMap<uint32_t, ObjectID> authority_net_ids;
	double lag_compensation_window = 0;
	LocalVector<ObjectID> rewound_syncs;
	int sync_mtu = 1350; ///< Highly dependent on underlying protocol.
	int delta_mtu = 65535;
	/// @}

	TrackedNode &_track(const ObjectID &p_id);
	void _untrack(const ObjectID &p_id);
	void _node_ready(const ObjectID &p_oid);

	bool _has_authority(const Node *p_node);
	bool _verify_synchronizer(int p_peer, MultiplayerSynchronizer *p_sync, uint32_t &r_net_id);
	MultiplayerSynchronizer *_find_synchronizer(int p_peer, uint32_t p_net_ida);

	const EncodedState *_get_sync_state(MultiplayerSynchronizer *p_sync, Node *p_node, SceneReplicationConfig::Audience p_audience);
	static SceneReplicationConfig::Audience _send_audience(MultiplayerSynchronizer *p_sync, SceneReplicationConfig *p_config, int p_peer);
	const EncodedState *_get_delta_state(MultiplayerSynchronizer *p_sync, uint64_t p_indexes);
	static bool _is_delta_current(const PendingDelta &p_delta, const PeerInfo &p_info, MultiplayerSynchronizer *p_sync);
	void _send_delta(int p_peer, const LocalVector<ObjectID> &p_synchronizers, uint64_t p_usec);
	static int _encode_varint(uint32_t p_value, uint8_t *p_buffer);
	static int _decode_varint(const uint8_t *p_buffer, int p_len, uint32_t &r_value);
	SentRecord &_begin_sent_record(PeerInfo &p_info);
	void _clear_sync_pending(PeerInfo &p_info, uint32_t p_slot);
	void _forget_watch_usec(PeerInfo &p_info, uint32_t p_slot);
	void _forget_sync_baseline(PeerInfo &p_info, uint32_t p_slot);
	static int _write_sync_delta(const EncodedState &p_state, const StateSnapshot &p_base, uint8_t p_age, LocalVector<uint8_t> &r_out);
	void _record_received_sync(int p_from, uint16_t p_seq);
	void _apply_sync_ack(PeerInfo &p_info, uint16_t p_seq);
	Error _on_sync_ack(int p_from, const uint8_t *p_buffer, int p_buffer_len);
	void _send_sync_acks();
	Error _make_spawn_packet(Node *p_node, MultiplayerSpawner *p_spawner, int &r_len, int p_peer);
	bool _has_conditional_spawn_state(const ObjectID &p_oid);
	bool _is_spawn_owner(const ObjectID &p_oid, int p_peer);
	int _count_synchronizers(const Node *p_node, int p_authority) const;
	Error _adopt_predicted(int p_from, MultiplayerSpawner *p_spawner, Node *p_node, const String &p_name, uint32_t p_net_id, List<uint32_t> &p_sync_ids);
	Error _make_despawn_packet(Node *p_node, int &r_len);
	Error _send_raw(const uint8_t *p_buffer, int p_size, int p_peer, bool p_reliable);
	void _send_inputs(uint64_t p_usec);
	Error _on_sync_input(int p_from, const uint8_t *p_buffer, int p_buffer_len);

	void _visibility_changed(int p_peer, ObjectID p_oid);
	Error _update_sync_visibility(int p_peer, MultiplayerSynchronizer *p_sync);
	Error _update_spawn_visibility(int p_peer, const ObjectID &p_oid);
	void _free_remotes(const PeerInfo &p_info);

	template <typename T>
	static T *get_id_as(const ObjectID &p_id) {
		return p_id.is_valid() ? ObjectDB::get_instance<T>(p_id) : nullptr;
	}

#ifdef DEBUG_ENABLED
	_FORCE_INLINE_ void _profile_node_data(const char *p_what, ObjectID p_id, int p_size);
#endif

public:
	void mark_relevancy_dirty() { relevancy_grid.dirty = true; }
	static void make_default();

	void on_reset();
	void detach_remote_nodes();
	const HashSet<ObjectID> &get_sync_nodes() const { return sync_nodes; }
	void on_peer_change(int p_id, bool p_connected);

	Error on_spawn(Object *p_obj, Variant p_config);
	Error on_despawn(Object *p_obj, Variant p_config);
	Error on_replication_start(Object *p_obj, Variant p_config);
	Error on_replication_stop(Object *p_obj, Variant p_config);
	void on_network_process();

	Error on_spawn_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len);
	Error on_despawn_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len);
	Error on_sync_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len);
	Error on_delta_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len);

	bool is_rpc_visible(const ObjectID &p_oid, int p_peer) const;

	void set_max_sync_packet_size(int p_size);
	int get_max_sync_packet_size() const;
	void set_sync_bandwidth_limit(int p_bytes_per_second);
	int get_sync_bandwidth_limit() const;
	void set_sync_delta_compression(bool p_enabled);
	bool is_sync_delta_compression_enabled() const;

	void set_lag_compensation_window(double p_seconds);
	double get_lag_compensation_window() const;
	int rewind(double p_time, const HashSet<ObjectID> &p_exclude);
	bool has_rewound() const;
	void restore();
	void shift_interpolation(double p_ms);
	void notify_input_submitted(MultiplayerSynchronizer *p_sync);

	void set_max_delta_packet_size(int p_size);
	int get_max_delta_packet_size() const;

	SceneReplicationInterface(SceneMultiplayer *p_multiplayer, SceneCacheInterface *p_cache) {
		multiplayer = p_multiplayer;
		multiplayer_cache = p_cache;
	}
};
