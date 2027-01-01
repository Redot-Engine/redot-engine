/**************************************************************************/
/*  scene_replication_interface.cpp                                       */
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
 * @file scene_replication_interface.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "scene_replication_interface.h"

#include "scene_multiplayer.h"

#include "core/debugger/engine_debugger.h"
#include "core/io/marshalls.h"
#include "core/object/worker_thread_pool.h"
#include "core/variant/struct.h"
#include "scene/2d/node_2d.h"
#include "scene/main/node.h"
#ifndef _3D_DISABLED
#include "scene/3d/node_3d.h"
#endif

#define MAKE_ROOM(m_amount)             \
	if (packet_cache.size() < m_amount) \
		packet_cache.resize(m_amount);

#ifdef DEBUG_ENABLED
_FORCE_INLINE_ void SceneReplicationInterface::_profile_node_data(const char *p_what, ObjectID p_id, int p_size) {
	if (EngineDebugger::is_profiling(SNAME("multiplayer:replication"))) {
		Array values = { String(p_what), p_id, p_size };
		EngineDebugger::profiler_add_frame_data(SNAME("multiplayer:replication"), values);
	}
}
#endif

static bool _is_finite_value(const Variant &p_value, int p_depth = 0) {
	switch (p_value.get_type()) {
		case Variant::FLOAT:
			return Math::is_finite(double(p_value));
		case Variant::VECTOR2:
			return Vector2(p_value).is_finite();
		case Variant::VECTOR3:
			return Vector3(p_value).is_finite();
		case Variant::VECTOR4:
			return Vector4(p_value).is_finite();
		case Variant::QUATERNION:
			return Quaternion(p_value).is_finite();
		case Variant::BASIS:
			return Basis(p_value).is_finite();
		case Variant::TRANSFORM2D:
			return Transform2D(p_value).is_finite();
		case Variant::TRANSFORM3D:
			return Transform3D(p_value).is_finite();
		case Variant::RECT2:
			return Rect2(p_value).is_finite();
		case Variant::AABB:
			return AABB(p_value).is_finite();
		case Variant::PLANE:
			return Plane(p_value).is_finite();
		case Variant::COLOR: {
			const Color c = p_value;
			return Math::is_finite(c.r) && Math::is_finite(c.g) && Math::is_finite(c.b) && Math::is_finite(c.a);
		}
		case Variant::PACKED_FLOAT32_ARRAY: {
			for (const float f : PackedFloat32Array(p_value)) {
				if (!Math::is_finite(f)) {
					return false;
				}
			}
			return true;
		}
		case Variant::PACKED_FLOAT64_ARRAY: {
			for (const double f : PackedFloat64Array(p_value)) {
				if (!Math::is_finite(f)) {
					return false;
				}
			}
			return true;
		}
		case Variant::PACKED_VECTOR2_ARRAY: {
			for (const Vector2 &v : PackedVector2Array(p_value)) {
				if (!v.is_finite()) {
					return false;
				}
			}
			return true;
		}
		case Variant::PACKED_VECTOR3_ARRAY: {
			for (const Vector3 &v : PackedVector3Array(p_value)) {
				if (!v.is_finite()) {
					return false;
				}
			}
			return true;
		}
		case Variant::PACKED_COLOR_ARRAY: {
			for (const Color &col : PackedColorArray(p_value)) {
				if (!Math::is_finite(col.r) || !Math::is_finite(col.g) || !Math::is_finite(col.b) || !Math::is_finite(col.a)) {
					return false;
				}
			}
			return true;
		}
		case Variant::PROJECTION: {
			const Projection pr = p_value;
			for (int i = 0; i < 4; i++) {
				if (!pr.columns[i].is_finite()) {
					return false;
				}
			}
			return true;
		}
		case Variant::PACKED_VECTOR4_ARRAY: {
			for (const Vector4 &v : PackedVector4Array(p_value)) {
				if (!v.is_finite()) {
					return false;
				}
			}
			return true;
		}
		case Variant::STRUCT: {
			if (p_depth >= 16) {
				return false;
			}
			const Struct s = p_value;
			for (int i = 0; i < s.get_field_count(); i++) {
				if (!_is_finite_value(s.get_member(i), p_depth + 1)) {
					return false;
				}
			}
			return true;
		}
		case Variant::ARRAY: {
			if (p_depth >= 16) {
				return false;
			}
			const Array arr = p_value;
			for (const Variant &v : arr) {
				if (!_is_finite_value(v, p_depth + 1)) {
					return false;
				}
			}
			return true;
		}
		case Variant::DICTIONARY: {
			if (p_depth >= 16) {
				return false;
			}
			const Dictionary dict = p_value;
			for (const KeyValue<Variant, Variant> &kv : dict) {
				if (!_is_finite_value(kv.key, p_depth + 1) || !_is_finite_value(kv.value, p_depth + 1)) {
					return false;
				}
			}
			return true;
		}
		default:
			return true;
	}
}

// Replicated state and inputs are never valid with NaN or infinite values.
static bool _is_finite_state(const Vector<Variant> &p_state) {
	for (const Variant &v : p_state) {
		if (!_is_finite_value(v)) {
			return false;
		}
	}
	return true;
}

SceneReplicationInterface::TrackedNode &SceneReplicationInterface::_track(const ObjectID &p_id) {
	if (!tracked_nodes.has(p_id)) {
		tracked_nodes[p_id] = TrackedNode(p_id);
		Node *node = get_id_as<Node>(p_id);
		node->connect(SceneStringName(tree_exited), callable_mp(this, &SceneReplicationInterface::_untrack).bind(p_id), Node::CONNECT_ONE_SHOT);
	}
	return tracked_nodes[p_id];
}

void SceneReplicationInterface::_untrack(const ObjectID &p_id) {
	if (!tracked_nodes.has(p_id)) {
		return;
	}
	uint32_t net_id = tracked_nodes[p_id].net_id;
	uint32_t peer = tracked_nodes[p_id].remote_peer;
	if (peer) {
		const ObjectID spawner_id = tracked_nodes[p_id].spawner;
		uint32_t *count = remote_spawn_counts.getptr(spawner_id);
		if (count && --(*count) == 0) {
			remote_spawn_counts.erase(spawner_id);
		}
	}
	tracked_nodes.erase(p_id);
	// If it was spawned by a remote, remove it from the received nodes.
	if (peer && peers_info.has(peer)) {
		peers_info[peer].recv_nodes.erase(net_id);
	}
	// If we spawned or synced it, we need to remove it from any peer it was sent to.
	if (net_id || peer == 0) {
		for (KeyValue<int, PeerInfo> &E : peers_info) {
			E.value.spawn_nodes.erase(p_id);
		}
	}
}

void SceneReplicationInterface::_free_remotes(const PeerInfo &p_info) {
	for (const KeyValue<uint32_t, ObjectID> &E : p_info.recv_nodes) {
		Node *node = tracked_nodes.has(E.value) ? get_id_as<Node>(E.value) : nullptr;
		ERR_CONTINUE(!node);
		node->queue_free();
	}
}

void SceneReplicationInterface::detach_remote_nodes() {
	LocalVector<ObjectID> remotes;
	for (KeyValue<int, PeerInfo> &E : peers_info) {
		for (const KeyValue<uint32_t, ObjectID> &N : E.value.recv_nodes) {
			remotes.push_back(N.value);
		}
		E.value.recv_nodes.clear();
	}
	for (const ObjectID &oid : remotes) {
		Node *node = get_id_as<Node>(oid);
		if (!node) {
			continue;
		}
		if (node->get_parent()) {
			node->get_parent()->remove_child(node);
		}
		node->queue_free();
	}
}

bool SceneReplicationInterface::_has_authority(const Node *p_node) {
	return multiplayer->is_local_authority(p_node);
}

void SceneReplicationInterface::on_peer_change(int p_id, bool p_connected) {
	topology_version++;
	if (p_connected) {
		peers_info[p_id] = PeerInfo();
		for (const ObjectID &oid : spawned_nodes) {
			_update_spawn_visibility(p_id, oid);
		}
		for (const ObjectID &oid : sync_nodes) {
			_update_sync_visibility(p_id, get_id_as<MultiplayerSynchronizer>(oid));
		}
	} else {
		ERR_FAIL_COND(!peers_info.has(p_id));
		_free_remotes(peers_info[p_id]);
		peers_info.erase(p_id);
	}
}

void SceneReplicationInterface::on_reset() {
	topology_version++;
	for (const KeyValue<int, PeerInfo> &E : peers_info) {
		_free_remotes(E.value);
	}
	peers_info.clear();
	// Tracked nodes are cleared on deletion, here we only reset the ids so they can be later re-assigned.
	for (KeyValue<ObjectID, TrackedNode> &E : tracked_nodes) {
		TrackedNode &tobj = E.value;
		tobj.net_id = 0;
		tobj.remote_peer = 0;
	}
	for (const ObjectID &oid : sync_nodes) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(oid);
		ERR_CONTINUE(!sync);
		sync->reset();
	}
	sync_state_cache.clear();
	sync_state_cache_owner.clear();
	delta_state_cache.clear();
	interpolating_syncs.clear();
	correcting_syncs.clear();
	remote_spawn_counts.clear();
	rewound_syncs.clear();
	input_senders.clear();
	authority_net_ids.clear();
	sync_history.clear();
	sync_history_owner.clear();
	recv_history.clear();
	last_net_id = 0;
}

void SceneReplicationInterface::on_network_process() {
	relevancy_grid.dirty = true;
	// Prevent endless stalling in case of unforeseen spawn errors.
	if (spawn_queue.size()) {
		ERR_PRINT("An error happened during last spawn, this usually means the 'ready' signal was not emitted by the spawned node.");
		for (const ObjectID &oid : spawn_queue) {
			Node *node = get_id_as<Node>(oid);
			ERR_CONTINUE(!node);
			if (node->is_connected(SceneStringName(ready), callable_mp(this, &SceneReplicationInterface::_node_ready))) {
				node->disconnect(SceneStringName(ready), callable_mp(this, &SceneReplicationInterface::_node_ready));
			}
		}
		spawn_queue.clear();
	}

	// Process syncs.
	network_tick++;
	uint64_t usec = OS::get_singleton()->get_ticks_usec();

	if (rewound_syncs.size()) {
		WARN_PRINT_ONCE("Synchronizers were still rewound at the next network tick. Call SceneMultiplayer.restore() after rewind().");
		restore();
	}
	if (lag_compensation_window > 0) {
		for (const ObjectID &sid : sync_nodes) {
			MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
			if (sync && _has_authority(sync) && sync->update_outbound_sync_time(usec)) {
				sync->record_lag_history(usec, lag_compensation_window);
			}
		}
	}

	const uint64_t sync_clock_usec = multiplayer->get_sync_clock_usec();
	for (HashSet<ObjectID>::Iterator I = interpolating_syncs.begin(); I;) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(*I);
		const ObjectID sid = *I;
		++I;
		if (!sync || !sync->process_interpolation(sync_clock_usec)) {
			interpolating_syncs.erase(sid);
		}
	}
	for (HashSet<ObjectID>::Iterator I = correcting_syncs.begin(); I;) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(*I);
		const ObjectID sid = *I;
		++I;
		if (!sync || !sync->process_correction(sync_clock_usec)) {
			correcting_syncs.erase(sid);
		}
	}
	const bool limited = sync_bandwidth_limit > 0;
	send_usec = usec;
#ifdef DEBUG_ENABLED
	send_profiling = EngineDebugger::is_profiling(SNAME("multiplayer:replication"));
#endif
	if (send_states.size() < sync_slot_count) {
		send_states.resize(sync_slot_count);
	}
	if (sync_state_cache.size() < sync_slot_count) {
		sync_state_cache.resize(sync_slot_count);
	}
	if (sync_state_cache_owner.size() < sync_slot_count) {
		sync_state_cache_owner.resize(sync_slot_count);
	}
	uint32_t job_count = 0;
	verified_version = topology_version;
	for (KeyValue<int, PeerInfo> &E : peers_info) {
		if (E.value.sync_nodes.is_empty()) {
			continue; // Nothing to sync
		}
		if (job_count == send_jobs.size()) {
			send_jobs.resize(job_count + 1);
		}
		SyncSendJob &job = send_jobs[job_count++];
		job.peer = E.key;
		job.info = &E.value;
		job.syncs.clear();
		job.slots.clear();
		// Snapshot: property getters may change visibility while sending.
		for (const ObjectID &oid : E.value.sync_nodes) {
			MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(oid);
			ERR_CONTINUE(!sync || !sync->get_replication_config_ptr() || !_has_authority(sync));
			uint32_t net_id;
			if (!_verify_synchronizer(E.key, sync, net_id)) {
				continue;
			}
			const uint32_t slot = sync->get_replication_slot();
			ERR_CONTINUE(slot == UINT32_MAX || slot >= send_states.size());
			job.syncs.push_back(oid);
			job.slots.push_back(slot);
			SyncSendState &st = send_states[slot];
			if (st.tick != network_tick) {
				st.tick = network_tick;
				st.oid = oid;
				st.needed = false;
				st.has_state[0] = st.has_state[1] = false;
				st.due = sync->update_outbound_sync_time(usec);
			}
			st.needed |= st.due || (limited && slot < E.value.sync_pending.size() && E.value.sync_pending[slot] >= 0);
		}
		job.sync_net_time = ++E.value.last_sent_sync;
		job.viewer_layer = -1;
		if (limited) {
			Node *viewer = multiplayer->get_peer_view_node(E.key);
			if (const Node2D *v2 = Object::cast_to<Node2D>(viewer)) {
				const Vector2 p = v2->get_global_position();
				job.viewer_position = Vector3(p.x, p.y, 0);
				job.viewer_layer = 0;
			}
#ifndef _3D_DISABLED
			else if (const Node3D *v3 = Object::cast_to<Node3D>(viewer)) {
				job.viewer_position = v3->get_global_position();
				job.viewer_layer = 1;
			}
#endif
		}
	}
	sending_syncs = true;
	const uint64_t prepared_version = topology_version;
	const uint64_t prepared_hidden = hidden_version;
	for (uint32_t i = 0; i < job_count; i++) {
		for (const uint32_t slot : send_jobs[i].slots) {
			SyncSendState &st = send_states[slot];
			if (st.needed) {
				st.needed = false;
				MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(st.oid);
				// A getter may have restarted this synchronizer on another slot.
				if (sync && sync->get_replication_slot() == slot) {
					_prepare_send_state(sync, st);
				} else {
					st.due = false;
				}
			}
		}
	}
	if (topology_version != prepared_version) {
		// Property getters added or removed peers or synchronizers.
		for (uint32_t i = 0; i < job_count; i++) {
			SyncSendJob &job = send_jobs[i];
			uint32_t verified = 0;
			for (uint32_t k = 0; k < job.syncs.size() && peers_info.has(job.peer); k++) {
				// Peers don't know the new ID of a restarted synchronizer yet.
				MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(job.syncs[k]);
				uint32_t net_id = 0;
				if (sync && _verify_synchronizer(job.peer, sync, net_id)) {
					job.syncs[verified] = job.syncs[k];
					job.slots[verified] = job.slots[k];
					verified++;
				}
			}
			job.syncs.resize(verified);
			job.slots.resize(verified);
		}
		uint32_t live = 0;
		for (uint32_t i = 0; i < job_count; i++) {
			SyncSendJob &job = send_jobs[i];
			job.info = peers_info.getptr(job.peer);
			if (!job.info) {
				continue;
			}
			for (const uint32_t slot : job.slots) {
				SyncSendState &st = send_states[slot];
				if (st.tick != network_tick) {
					continue;
				}
				const MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(st.oid);
				if (!sync || sync->get_replication_slot() != slot) {
					st.has_state[0] = st.has_state[1] = false;
					st.due = false;
				}
			}
			if (live != i) {
				SWAP(send_jobs[live], send_jobs[i]);
			}
			live++;
		}
		job_count = live;
	}
	if (hidden_version != prepared_hidden) {
		// Property getters hid synchronizers from some peers.
		for (uint32_t i = 0; i < job_count; i++) {
			SyncSendJob &job = send_jobs[i];
			uint32_t live = 0;
			for (uint32_t k = 0; k < job.syncs.size(); k++) {
				if (job.info->sync_nodes.has(job.syncs[k])) {
					job.syncs[live] = job.syncs[k];
					job.slots[live] = job.slots[k];
					live++;
				}
			}
			job.syncs.resize(live);
			job.slots.resize(live);
		}
	}
	const uint64_t built_hidden = hidden_version;

	if (job_count >= THREADED_SYNC_MIN_PEERS) {
		WorkerThreadPool::GroupID group = WorkerThreadPool::get_singleton()->add_template_group_task(this, &SceneReplicationInterface::_build_sync_packets, (void *)nullptr, job_count, -1, true, "Multiplayer sync");
		WorkerThreadPool::get_singleton()->wait_for_group_task_completion(group);
	} else {
		for (uint32_t i = 0; i < job_count; i++) {
			_build_sync_packets(i, nullptr);
		}
	}

	for (uint32_t i = 0; i < job_count; i++) {
		SyncSendJob &job = send_jobs[i];
		bool send = true;
		if (hidden_version != built_hidden) {
			// Getters of another peer's delta pass hid synchronizers. Drop packets that may contain them,
			// the next state replaces them like any lost unreliable packet.
			const PeerInfo *info = peers_info.getptr(job.peer);
			for (uint32_t k = 0; send && info && k < job.syncs.size(); k++) {
				send = info->sync_nodes.has(job.syncs[k]);
			}
		}
		int ofs = 0;
		for (uint32_t k = 0; send && k < job.out_sizes.size(); k++) {
			_send_raw(job.out.ptr() + ofs, job.out_sizes[k], job.peer, false);
			ofs += job.out_sizes[k];
		}
#ifdef DEBUG_ENABLED
		for (const Pair<ObjectID, int> &E : job.profile) {
			_profile_node_data("sync_out", E.first, E.second);
		}
#endif
		_send_delta(job.peer, job.syncs, usec);
	}
	sending_syncs = false;
	if (pending_delta_compression >= 0) {
		const bool enabled = pending_delta_compression == 1;
		pending_delta_compression = -1;
		set_sync_delta_compression(enabled);
	}
	_send_inputs(usec);
	_send_sync_acks();
}

Error SceneReplicationInterface::on_spawn(Object *p_obj, Variant p_config) {
	Node *node = Object::cast_to<Node>(p_obj);
	ERR_FAIL_COND_V(!node || p_config.get_type() != Variant::OBJECT, ERR_INVALID_PARAMETER);
	MultiplayerSpawner *spawner = Object::cast_to<MultiplayerSpawner>(p_config.get_validated_object());
	ERR_FAIL_NULL_V(spawner, ERR_INVALID_PARAMETER);
	// Track node.
	const ObjectID oid = node->get_instance_id();
	TrackedNode &tobj = _track(oid);

	// Spawn state needs to be callected after "ready", but the spawn order follows "enter_tree".
	ERR_FAIL_COND_V(tobj.spawner != ObjectID(), ERR_ALREADY_IN_USE);
	tobj.spawner = spawner->get_instance_id();
	spawn_queue.insert(oid);
	node->connect(SceneStringName(ready), callable_mp(this, &SceneReplicationInterface::_node_ready).bind(oid), Node::CONNECT_ONE_SHOT);
	return OK;
}

void SceneReplicationInterface::_node_ready(const ObjectID &p_oid) {
	ERR_FAIL_COND(!spawn_queue.has(p_oid)); // Bug.

	// If we are a nested spawn, we need to wait until the parent is ready.
	if (p_oid != *(spawn_queue.begin())) {
		return;
	}

	for (const ObjectID &oid : spawn_queue) {
		ERR_CONTINUE(!tracked_nodes.has(oid));

		TrackedNode &tobj = tracked_nodes[oid];
		MultiplayerSpawner *spawner = get_id_as<MultiplayerSpawner>(tobj.spawner);
		ERR_CONTINUE(!spawner);

		spawned_nodes.insert(oid);
		if (_has_authority(spawner)) {
			_update_spawn_visibility(0, oid);
		}
	}
	spawn_queue.clear();
}

Error SceneReplicationInterface::on_despawn(Object *p_obj, Variant p_config) {
	Node *node = Object::cast_to<Node>(p_obj);
	ERR_FAIL_COND_V(!node || p_config.get_type() != Variant::OBJECT, ERR_INVALID_PARAMETER);
	MultiplayerSpawner *spawner = Object::cast_to<MultiplayerSpawner>(p_config.get_validated_object());
	ERR_FAIL_COND_V(!p_obj || !spawner, ERR_INVALID_PARAMETER);
	// Forcibly despawn to all peers that knowns me.
	int len = 0;
	Error err = _make_despawn_packet(node, len);
	ERR_FAIL_COND_V(err != OK, ERR_BUG);
	const ObjectID oid = p_obj->get_instance_id();
	for (const KeyValue<int, PeerInfo> &E : peers_info) {
		if (!E.value.spawn_nodes.has(oid)) {
			continue;
		}
		_send_raw(packet_cache.ptr(), len, E.key, true);
	}
	// Also remove spawner tracking from the replication state.
	ERR_FAIL_COND_V(!tracked_nodes.has(oid), ERR_INVALID_PARAMETER);
	TrackedNode &tobj = _track(oid);
	ERR_FAIL_COND_V(tobj.spawner != spawner->get_instance_id(), ERR_INVALID_PARAMETER);
	tobj.spawner = ObjectID();
	spawned_nodes.erase(oid);
	for (KeyValue<int, PeerInfo> &E : peers_info) {
		E.value.spawn_nodes.erase(oid);
	}
	return OK;
}

Error SceneReplicationInterface::on_replication_start(Object *p_obj, Variant p_config) {
	topology_version++;
	Node *node = Object::cast_to<Node>(p_obj);
	ERR_FAIL_COND_V(!node || p_config.get_type() != Variant::OBJECT, ERR_INVALID_PARAMETER);
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(p_config.get_validated_object());
	ERR_FAIL_NULL_V(sync, ERR_INVALID_PARAMETER);

	// Add to synchronizer list.
	TrackedNode &tobj = _track(p_obj->get_instance_id());
	const ObjectID sid = sync->get_instance_id();
	tobj.synchronizers.insert(sid);
	sync_nodes.insert(sid);
	if (sync->get_replication_slot() == UINT32_MAX) {
		if (free_sync_slots.size()) {
			sync->set_replication_slot(free_sync_slots[free_sync_slots.size() - 1]);
			free_sync_slots.remove_at(free_sync_slots.size() - 1);
		} else {
			sync->set_replication_slot(sync_slot_count++);
		}
	}

	// Update visibility.
	sync->connect(SceneStringName(visibility_changed), callable_mp(this, &SceneReplicationInterface::_visibility_changed).bind(sync->get_instance_id()));
	_update_sync_visibility(0, sync);

	if (pending_spawn == p_obj->get_instance_id() && sync->get_multiplayer_authority() == pending_spawn_remote) {
		// Try to apply synchronizer Net ID
		ERR_FAIL_COND_V_MSG(pending_sync_net_ids.is_empty(), ERR_INVALID_DATA, vformat("The MultiplayerSynchronizer at path \"%s\" is unable to process the pending spawn since it has no network ID. This might happen when changing the multiplayer authority during the \"_ready\" callback. Make sure to only change the authority of multiplayer synchronizers during the \"_enter_tree\" callback of their multiplayer spawner.", sync->get_path()));
		ERR_FAIL_COND_V(!peers_info.has(pending_spawn_remote), ERR_INVALID_DATA);
		uint32_t net_id = pending_sync_net_ids.front()->get();
		pending_sync_net_ids.pop_front();
		peers_info[pending_spawn_remote].recv_sync_ids[net_id] = sync->get_instance_id();
		sync->set_net_id(net_id);

		// Try to apply spawn state (before ready).
		if (pending_buffer_size > 0) {
			const Ref<SceneReplicationConfig> scfg = sync->get_replication_config_ptr(); // Setters may replace it.
			ERR_FAIL_COND_V(!node || scfg.is_null(), ERR_UNCONFIGURED);
			int consumed = 0;
			const SceneReplicationConfig::PropertySet &sset = scfg->get_spawn_set(sync->get_local_audience());
			const List<NodePath> &props = sset.props;
			Vector<Variant> vars;
			vars.resize(props.size());
			Error err = sset.reduced
					? MultiplayerSynchronizer::decode_state_quantized(vars, sset.precisions.ptr(), pending_buffer, pending_buffer_size, consumed, false, nullptr, sset.ranges.ptr())
					: MultiplayerAPI::decode_and_decompress_variants(vars, pending_buffer, pending_buffer_size, consumed);
			ERR_FAIL_COND_V(err, err);
			if (consumed > 0) {
				pending_buffer += consumed;
				pending_buffer_size -= consumed;
				ERR_FAIL_COND_V_MSG(!_is_finite_state(vars), ERR_INVALID_DATA, "Ignoring spawn state with non-finite values.");
				err = MultiplayerSynchronizer::set_state(props, node, vars);
				ERR_FAIL_COND_V(err, err);
			}
		}
	}
	return OK;
}

Error SceneReplicationInterface::on_replication_stop(Object *p_obj, Variant p_config) {
	topology_version++;
	Node *node = Object::cast_to<Node>(p_obj);
	ERR_FAIL_COND_V(!node || p_config.get_type() != Variant::OBJECT, ERR_INVALID_PARAMETER);
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(p_config.get_validated_object());
	ERR_FAIL_NULL_V(sync, ERR_INVALID_PARAMETER);
	sync->disconnect(SceneStringName(visibility_changed), callable_mp(this, &SceneReplicationInterface::_visibility_changed));
	// Untrack synchronizer.
	const ObjectID oid = node->get_instance_id();
	const ObjectID sid = sync->get_instance_id();
	ERR_FAIL_COND_V(!tracked_nodes.has(oid), ERR_INVALID_PARAMETER);
	TrackedNode &tobj = _track(oid);
	tobj.synchronizers.erase(sid);
	sync_nodes.erase(sid);
	const uint32_t stopped_slot = sync->get_replication_slot();
	if (stopped_slot < sync_state_cache.size()) {
		sync_state_cache[stopped_slot] = EncodedState();
	}
	if (stopped_slot < sync_state_cache_owner.size()) {
		sync_state_cache_owner[stopped_slot] = EncodedState();
	}
	if (stopped_slot < delta_state_cache.size()) {
		delta_state_cache[stopped_slot] = EncodedState();
	}
	interpolating_syncs.erase(sid);
	correcting_syncs.erase(sid);
	rewound_syncs.erase(sid);
	input_senders.erase(sid);
	const ObjectID *auth_sid = authority_net_ids.getptr(sync->get_net_id());
	if (auth_sid && *auth_sid == sid) {
		authority_net_ids.erase(sync->get_net_id());
	}
	sync->clear_lag_history();
	sync_history.erase(sid);
	sync_history_owner.erase(sid);
	recv_history.erase(sid);
	const uint32_t slot = sync->get_replication_slot();
	if (slot != UINT32_MAX) {
		sync->set_replication_slot(UINT32_MAX);
		free_sync_slots.push_back(slot);
	}
	for (KeyValue<int, PeerInfo> &E : peers_info) {
		E.value.sync_nodes.erase(sid);
		_forget_watch_usec(E.value, slot);
		_clear_sync_pending(E.value, slot);
		_forget_sync_baseline(E.value, slot);
		const ObjectID *recv_sid = sync->get_net_id() ? E.value.recv_sync_ids.getptr(sync->get_net_id()) : nullptr;
		if (recv_sid && *recv_sid == sid) {
			E.value.recv_sync_ids.erase(sync->get_net_id());
		}
	}
	return OK;
}

void SceneReplicationInterface::_visibility_changed(int p_peer, ObjectID p_sid) {
	MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(p_sid);
	ERR_FAIL_NULL(sync); // Bug.
	Node *node = sync->get_root_node();
	ERR_FAIL_NULL(node); // Bug.
	if (p_peer == 0 && _update_relevancy_fast(sync)) {
		return;
	}
	const ObjectID oid = node->get_instance_id();
	if (spawned_nodes.has(oid) && p_peer != multiplayer->get_unique_id()) {
		_update_spawn_visibility(p_peer, oid);
	}
	_update_sync_visibility(p_peer, sync);
}

// Cell coordinates must fit in an int with room for the neighbor cells around them.
static bool _fits_relevancy_grid(const Vector3 &p_pos, real_t p_cell) {
	const real_t limit = p_cell * real_t(1 << 30);
	return p_pos.is_finite() && Math::abs(p_pos.x) < limit && Math::abs(p_pos.y) < limit && Math::abs(p_pos.z) < limit;
}

void SceneReplicationInterface::_rebuild_relevancy_grid() {
	for (RelevancyGrid::Layer &layer : relevancy_grid.layers) {
		layer.cells.clear();
		layer.always.clear();
	}
	const real_t cell = relevancy_grid.cell;
	HashMap<int, int> layers;
	for (const KeyValue<int, PeerInfo> &E : peers_info) {
		Node *viewer = multiplayer->get_peer_view_node(E.key);
		int layer = -1;
		Vector3 pos;
		if (Node2D *v2 = Object::cast_to<Node2D>(viewer)) {
			const Vector2 p = v2->get_global_position();
			pos = Vector3(p.x, p.y, 0);
			layer = 0;
		}
#ifndef _3D_DISABLED
		else if (Node3D *v3 = Object::cast_to<Node3D>(viewer)) {
			pos = v3->get_global_position();
			layer = 1;
		}
#endif
		for (int i = 0; i < 2; i++) {
			if (i != layer) {
				relevancy_grid.layers[i].always.insert(E.key);
			}
		}
		if (layer >= 0 && !_fits_relevancy_grid(pos, cell)) {
			layer = -2; // Sees nothing on its own layer.
		}
		if (layer >= 0) {
			const Vector3i key(Math::floor(pos.x / cell), Math::floor(pos.y / cell), Math::floor(pos.z / cell));
			relevancy_grid.layers[layer].cells[key].push_back({ E.key, pos });
		}
		const int *old_layer = relevancy_grid.peer_layers.getptr(E.key);
		if (old_layer && *old_layer != layer) {
			if (relevancy_grid.moved.size() >= 1024) {
				relevancy_grid.moved.clear();
				relevancy_grid.moved_base = relevancy_grid.epoch;
			}
			relevancy_grid.moved.push_back(E.key);
			relevancy_grid.epoch++;
		}
		layers.insert(E.key, layer);
	}
	relevancy_grid.peer_layers = std::move(layers);
	relevancy_grid.peer_count = peers_info.size();
	relevancy_grid.dirty = false;
}

bool SceneReplicationInterface::_update_relevancy_fast(MultiplayerSynchronizer *p_sync) {
	const real_t radius = p_sync->get_relevancy_radius();
	if (radius <= 0 || p_sync->has_visibility_filters() || !p_sync->is_visibility_public() || !_has_authority(p_sync)) {
		return false;
	}
	Node *root = p_sync->get_root_node();
	int layer;
	Vector3 pos;
	if (Node2D *n2 = Object::cast_to<Node2D>(root)) {
		const Vector2 p = n2->get_global_position();
		pos = Vector3(p.x, p.y, 0);
		layer = 0;
	}
#ifndef _3D_DISABLED
	else if (Node3D *n3 = Object::cast_to<Node3D>(root)) {
		pos = n3->get_global_position();
		layer = 1;
	}
#endif
	else {
		return false;
	}

	const real_t reach = radius * 1.1f;
	if (reach > relevancy_grid.cell) {
		relevancy_grid.cell = reach;
		relevancy_grid.dirty = true;
	}
	if (relevancy_grid.dirty || relevancy_grid.peer_count != peers_info.size()) {
		_rebuild_relevancy_grid();
	}

	const real_t cell = relevancy_grid.cell;
	const RelevancyGrid::Layer &grid = relevancy_grid.layers[layer];
	HashSet<int> &relevant = p_sync->get_fast_relevant_peers();
	relevancy_desired_list.clear();
	const real_t radius_sq = radius * radius;
	const real_t reach_sq = reach * reach;
	const real_t reach_z = layer ? reach : 0;
	if (!_fits_relevancy_grid(pos, cell)) {
		return false;
	}
	const Vector3i lo(Math::floor((pos.x - reach) / cell), Math::floor((pos.y - reach) / cell), Math::floor((pos.z - reach_z) / cell));
	const Vector3i hi(Math::floor((pos.x + reach) / cell), Math::floor((pos.y + reach) / cell), Math::floor((pos.z + reach_z) / cell));
	for (int x = lo.x; x <= hi.x; x++) {
		for (int y = lo.y; y <= hi.y; y++) {
			for (int z = lo.z; z <= hi.z; z++) {
				const LocalVector<RelevancyGrid::Entry> *bucket = grid.cells.getptr(Vector3i(x, y, z));
				if (!bucket) {
					continue;
				}
				for (const RelevancyGrid::Entry &e : *bucket) {
					const real_t d_sq = pos.distance_squared_to(e.position);
					if (d_sq <= radius_sq || (d_sq <= reach_sq && relevant.has(e.peer))) {
						relevancy_desired_list.push_back(e.peer);
					}
				}
			}
		}
	}

	const ObjectID sid = p_sync->get_instance_id();
	const ObjectID oid = root->get_instance_id();
	relevancy_changed.clear();
	HashSet<int> &dirty = p_sync->get_fast_relevancy_dirty();
	const uint32_t seen = p_sync->get_fast_relevancy_epoch();
	if (seen != relevancy_grid.epoch) {
		// A pass that is not synced yet checks every peer anyway.
		if (!p_sync->is_fast_relevancy_synced() || seen < relevancy_grid.moved_base) {
			p_sync->set_fast_relevancy_synced(false);
		} else {
			for (uint32_t e = seen; e < relevancy_grid.epoch; e++) {
				dirty.insert(relevancy_grid.moved[e - relevancy_grid.moved_base]);
			}
		}
		p_sync->set_fast_relevancy_epoch(relevancy_grid.epoch);
	}
	bool unchanged = p_sync->is_fast_relevancy_synced() && dirty.is_empty() && relevancy_desired_list.size() == relevant.size();
	for (uint32_t i = 0; unchanged && i < relevancy_desired_list.size(); i++) {
		unchanged = relevant.has(relevancy_desired_list[i]);
	}
	if (!unchanged) {
		relevancy_desired.clear();
		for (const int p : relevancy_desired_list) {
			relevancy_desired.insert(p);
		}
		if (!p_sync->is_fast_relevancy_synced()) {
			relevant = relevancy_desired;
			// Only peers that will see it or already know about it can change.
			for (const KeyValue<int, PeerInfo> &E : peers_info) {
				if (relevancy_desired.has(E.key) || E.value.sync_nodes.has(sid) || E.value.spawn_nodes.has(oid)) {
					relevancy_changed.push_back(E.key);
				}
			}
		}
		for (const int p : relevant) {
			if (!relevancy_desired.has(p)) {
				relevancy_changed.push_back(p);
			}
		}
		for (const int p : relevancy_changed) {
			relevant.erase(p);
		}
		for (const int p : relevancy_desired) {
			if (!relevant.has(p)) {
				relevant.insert(p);
				relevancy_changed.push_back(p);
			}
		}
		// Peers whose visibility was updated elsewhere since the last pass.
		for (const int p : dirty) {
			if (relevancy_desired.has(p)) {
				relevant.insert(p);
			} else {
				relevant.erase(p);
			}
			if (relevancy_changed.find(p) < 0) {
				relevancy_changed.push_back(p);
			}
		}
		dirty.clear();

		HashSet<int> &live = p_sync->get_relevant_peers();
		for (const int p : relevancy_changed) {
			if (relevant.has(p)) {
				live.insert(p);
			} else {
				live.erase(p);
			}
		}
	}

	const bool spawned = spawned_nodes.has(oid);
	p_sync->set_relevancy_frozen(true);
	spawn_batch_oid = oid;
	spawn_batch_packet.clear();
	LocalVector<int> failed_spawns;
	for (const int p : relevancy_changed) {
		if (!peers_info.has(p)) {
			continue;
		}
		if (spawned) {
			_update_spawn_visibility(p, oid);
			const PeerInfo *pinfo = peers_info.getptr(p);
			if (pinfo && relevant.has(p) && !pinfo->spawn_nodes.has(oid)) {
				failed_spawns.push_back(p);
			}
		}
		_update_sync_visibility(p, p_sync);
	}
	for (const int p : grid.always) {
		const PeerInfo *pinfo = peers_info.getptr(p);
		if (!pinfo || (pinfo->sync_nodes.has(sid) && (!spawned || pinfo->spawn_nodes.has(oid)))) {
			continue;
		}
		if (spawned) {
			_update_spawn_visibility(p, oid);
		}
		_update_sync_visibility(p, p_sync);
	}
	spawn_batch_oid = ObjectID();
	p_sync->set_relevancy_frozen(false);
	p_sync->set_fast_relevancy_synced(true);
	for (const int p : failed_spawns) {
		p_sync->invalidate_fast_relevancy(p); // Try again in the next pass.
	}
	return true;
}

bool SceneReplicationInterface::is_rpc_visible(const ObjectID &p_oid, int p_peer) const {
	if (!tracked_nodes.has(p_oid)) {
		return true; // Untracked nodes are always visible to RPCs.
	}
	ERR_FAIL_COND_V(p_peer < 0, false);
	const TrackedNode &tnode = tracked_nodes[p_oid];
	if (tnode.synchronizers.is_empty()) {
		return true; // No synchronizers means no visibility restrictions.
	}
	if (tnode.remote_peer && uint32_t(p_peer) == tnode.remote_peer) {
		return true; // RPCs on spawned nodes are always visible to spawner.
	} else if (spawned_nodes.has(p_oid)) {
		// It's a spawned node we control, this can be fast.
		if (p_peer) {
			return peers_info.has(p_peer) && peers_info[p_peer].spawn_nodes.has(p_oid);
		} else {
			for (const KeyValue<int, PeerInfo> &E : peers_info) {
				if (!E.value.spawn_nodes.has(p_oid)) {
					return false; // Not public.
				}
			}
			return true; // All peers have this node.
		}
	} else {
		// Cycle object synchronizers to check visibility.
		for (const ObjectID &sid : tnode.synchronizers) {
			MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
			ERR_CONTINUE(!sync);
			// RPC visibility is composed using OR when multiple synchronizers are present.
			// Note that we don't really care about authority here which may lead to unexpected
			// results when using multiple synchronizers to control the same node.
			if (sync->is_visible_to(p_peer)) {
				return true;
			}
		}
		return false; // Not visible.
	}
}

Error SceneReplicationInterface::_update_sync_visibility(int p_peer, MultiplayerSynchronizer *p_sync) {
	ERR_FAIL_NULL_V(p_sync, ERR_BUG);
	if (!_has_authority(p_sync) || p_peer == multiplayer->get_unique_id()) {
		return OK;
	}

	if (!p_sync->is_relevancy_frozen()) {
		p_sync->invalidate_fast_relevancy(p_peer);
	}
	const ObjectID &sid = p_sync->get_instance_id();
	bool is_visible = p_sync->is_visible_to(p_peer);
	if (p_peer == 0) {
		for (KeyValue<int, PeerInfo> &E : peers_info) {
			// Might be visible to this specific peer.
			bool is_visible_to_peer = is_visible || p_sync->is_visible_to(E.key);
			if (is_visible_to_peer == E.value.sync_nodes.has(sid)) {
				continue;
			}
			if (is_visible_to_peer) {
				E.value.sync_nodes.insert(sid);
			} else {
				E.value.sync_nodes.erase(sid);
				hidden_version++;
				_forget_watch_usec(E.value, p_sync->get_replication_slot());
				_clear_sync_pending(E.value, p_sync->get_replication_slot());
				_forget_sync_baseline(E.value, p_sync->get_replication_slot());
			}
		}
		return OK;
	} else {
		ERR_FAIL_COND_V(!peers_info.has(p_peer), ERR_INVALID_PARAMETER);
		if (is_visible == peers_info[p_peer].sync_nodes.has(sid)) {
			return OK;
		}
		if (is_visible) {
			peers_info[p_peer].sync_nodes.insert(sid);
		} else {
			peers_info[p_peer].sync_nodes.erase(sid);
			hidden_version++;
			_forget_watch_usec(peers_info[p_peer], p_sync->get_replication_slot());
			_clear_sync_pending(peers_info[p_peer], p_sync->get_replication_slot());
			_forget_sync_baseline(peers_info[p_peer], p_sync->get_replication_slot());
		}
		return OK;
	}
}

Error SceneReplicationInterface::_update_spawn_visibility(int p_peer, const ObjectID &p_oid) {
	const TrackedNode *tnode = tracked_nodes.getptr(p_oid);
	ERR_FAIL_NULL_V(tnode, ERR_BUG);
	MultiplayerSpawner *spawner = get_id_as<MultiplayerSpawner>(tnode->spawner);
	Node *node = get_id_as<Node>(p_oid);
	ERR_FAIL_NULL_V(node, ERR_BUG);
	ERR_FAIL_NULL_V(spawner, ERR_BUG);
	ERR_FAIL_COND_V(!_has_authority(spawner), ERR_BUG);
	ERR_FAIL_COND_V(!tracked_nodes.has(p_oid), ERR_BUG);
	const HashSet<ObjectID> &synchronizers = tnode->synchronizers;
	bool is_visible = true;
	for (const ObjectID &sid : synchronizers) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		ERR_CONTINUE(!sync);
		if (!_has_authority(sync)) {
			continue;
		}
		if (!sync->is_relevancy_frozen()) {
			sync->invalidate_fast_relevancy(p_peer);
		}
		// Spawn visibility is composed using OR when multiple synchronizers are present.
		if (sync->is_visible_to(p_peer)) {
			is_visible = true;
			break;
		}
		is_visible = false;
	}
	// Spawn (and despawn) when needed.
	const int *spawn_peers = nullptr;
	uint32_t spawn_count = 0;
	LocalVector<int> all_peers;
	if (p_peer) {
		PeerInfo *pinfo = peers_info.getptr(p_peer);
		ERR_FAIL_NULL_V(pinfo, ERR_INVALID_PARAMETER);
		if (is_visible == pinfo->spawn_nodes.has(p_oid)) {
			return OK;
		}
		if (!is_visible) {
			int len = 0;
			_make_despawn_packet(node, len);
			pinfo->spawn_nodes.erase(p_oid);
			_send_raw(packet_cache.ptr(), len, p_peer, true);
			return OK;
		}
		spawn_peers = &p_peer;
		spawn_count = 1;
	} else {
		// Check visibility for each peers.
		for (const KeyValue<int, PeerInfo> &E : peers_info) {
			if (is_visible) {
				// This is fast, since the object is visible to everyone, we don't need to check each peer.
				if (E.value.spawn_nodes.has(p_oid)) {
					// Already spawned.
					continue;
				}
				all_peers.push_back(E.key);
			} else {
				// Need to check visibility for each peer.
				_update_spawn_visibility(E.key, p_oid);
			}
		}
		spawn_peers = all_peers.ptr();
		spawn_count = all_peers.size();
	}
	if (spawn_count) {
		int predicted_peer = 0;
		uint32_t prediction_key = 0;
		const bool predicted = spawner->get_spawn_prediction(p_oid, predicted_peer, prediction_key);
		const bool conditional = _has_conditional_spawn_state(p_oid);
		if (spawn_batch_oid != p_oid || spawn_batch_packet.is_empty()) {
			int len = 0;
			ERR_FAIL_COND_V(_make_spawn_packet(node, spawner, len, 0) != OK, ERR_BUG);
			spawn_batch_packet.resize(len);
			memcpy(spawn_batch_packet.ptrw(), packet_cache.ptr(), len);
		}
		// Kept locally, building a per-peer packet may run property getters.
		const PackedByteArray generic = spawn_batch_packet;
		for (uint32_t i = 0; i < spawn_count; i++) {
			const int pid = spawn_peers[i];
			ERR_CONTINUE(!peers_info.has(pid));
			int path_id;
			multiplayer_cache->send_object_cache(spawner, pid, path_id);
			// Only the predicting peer and owner audiences get their own packet.
			if ((predicted && pid == predicted_peer) || (conditional && _is_spawn_owner(p_oid, pid))) {
				int len = 0;
				ERR_CONTINUE(_make_spawn_packet(node, spawner, len, pid) != OK);
				if (_send_raw(packet_cache.ptr(), len, pid, true) != OK) {
					continue;
				}
			} else if (_send_raw(generic.ptr(), generic.size(), pid, true) != OK) {
				continue;
			}
			PeerInfo *pi = peers_info.getptr(pid);
			if (!pi) {
				continue; // A property getter disconnected this peer.
			}
			if (predicted && pid == predicted_peer) {
				spawner->clear_spawn_prediction(p_oid);
			}
			pi->spawn_nodes.insert(p_oid);
		}
	}
	return OK;
}

Error SceneReplicationInterface::_send_raw(const uint8_t *p_buffer, int p_size, int p_peer, bool p_reliable) {
	ERR_FAIL_COND_V(!p_buffer || p_size < 1, ERR_INVALID_PARAMETER);

	Ref<MultiplayerPeer> peer = multiplayer->get_multiplayer_peer();
	ERR_FAIL_COND_V(peer.is_null(), ERR_UNCONFIGURED);
	peer->set_transfer_channel(0);
	peer->set_transfer_mode(p_reliable ? MultiplayerPeer::TRANSFER_MODE_RELIABLE : MultiplayerPeer::TRANSFER_MODE_UNRELIABLE);
	return multiplayer->send_command(p_peer, p_buffer, p_size);
}

bool SceneReplicationInterface::_has_conditional_spawn_state(const ObjectID &p_oid) {
	const TrackedNode *tnode = tracked_nodes.getptr(p_oid);
	if (!tnode) {
		return false;
	}
	for (const ObjectID &sid : tnode->synchronizers) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		if (sync && sync->get_replication_config_ptr() && sync->get_replication_config_ptr()->has_conditions()) {
			return true;
		}
	}
	return false;
}

bool SceneReplicationInterface::_is_spawn_owner(const ObjectID &p_oid, int p_peer) {
	const TrackedNode *tnode = tracked_nodes.getptr(p_oid);
	if (!tnode) {
		return false;
	}
	for (const ObjectID &sid : tnode->synchronizers) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		if (sync && _has_authority(sync) && sync->get_replication_config_ptr() && sync->get_replication_config_ptr()->has_conditions() && sync->get_owner_peer() == p_peer) {
			return true;
		}
	}
	return false;
}

Error SceneReplicationInterface::_make_spawn_packet(Node *p_node, MultiplayerSpawner *p_spawner, int &r_len, int p_peer) {
	ERR_FAIL_COND_V(!multiplayer || !p_node || !p_spawner, ERR_BUG);

	const ObjectID oid = p_node->get_instance_id();
	TrackedNode *tnode = tracked_nodes.getptr(oid);
	ERR_FAIL_NULL_V(tnode, ERR_INVALID_PARAMETER);

	if (tnode->net_id == 0) {
		// Ensure the node has an ID.
		tnode->net_id = ++last_net_id;
	}
	uint32_t nid = tnode->net_id;
	ERR_FAIL_COND_V(!nid, ERR_UNCONFIGURED);

	// Prepare custom arg and scene_id
	uint8_t scene_id = p_spawner->find_spawnable_scene_index_from_object(oid);
	bool is_custom = scene_id == MultiplayerSpawner::INVALID_ID;
	Variant spawn_arg = p_spawner->get_spawn_argument(oid);
	int spawn_arg_size = 0;
	if (is_custom) {
		Error err = MultiplayerAPI::encode_and_compress_variant(spawn_arg, nullptr, spawn_arg_size, false);
		ERR_FAIL_COND_V(err, err);
	}

	// Prepare spawn state.
	List<NodePath> state_props;
	Vector<int> state_precisions;
	Vector<SceneReplicationConfig::QuantizeRange> state_ranges;
	bool spawn_reduced = false;
	List<uint32_t> sync_ids;
	const HashSet<ObjectID> synchronizers = tnode->synchronizers;
	for (const ObjectID &sid : synchronizers) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		if (!_has_authority(sync)) {
			continue;
		}
		ERR_CONTINUE(!sync);
		SceneReplicationConfig *scfg = sync->get_replication_config_ptr();
		ERR_FAIL_NULL_V(scfg, ERR_BUG);
		const SceneReplicationConfig::PropertySet &sset = scfg->get_spawn_set(_send_audience(sync, scfg, p_peer));
		for (const NodePath &prop : sset.props) {
			state_props.push_back(prop);
		}
		for (int i = 0; i < sset.precisions.size(); i++) {
			state_precisions.push_back(sset.precisions[i]);
			state_ranges.push_back(sset.ranges[i]);
		}
		spawn_reduced |= sset.reduced;
		// Ensure the synchronizer has an ID.
		if (sync->get_net_id() == 0) {
			sync->set_net_id(++last_net_id);
			authority_net_ids[last_net_id] = sync->get_instance_id();
		}
		sync_ids.push_back(sync->get_net_id());
	}
	int state_size = 0;
	Vector<Variant> state_vars;
	Vector<const Variant *> state_varp;
	if (state_props.size()) {
		Error err = MultiplayerSynchronizer::get_state(state_props, p_node, state_vars, state_varp);
		ERR_FAIL_COND_V_MSG(err != OK, err, "Unable to retrieve spawn state.");
		err = spawn_reduced
				? MultiplayerSynchronizer::encode_state_quantized(state_varp.ptrw(), state_precisions.ptr(), state_varp.size(), nullptr, state_size, false, nullptr, state_ranges.ptr())
				: MultiplayerAPI::encode_and_compress_variants(state_varp.ptrw(), state_varp.size(), nullptr, state_size);
		ERR_FAIL_COND_V_MSG(err != OK, err, "Unable to encode spawn state.");
	}

	// Encode scene ID, path ID, net ID, node name.
	int path_id = multiplayer_cache->make_object_cache(p_spawner);
	CharString cname = p_node->get_name().operator String().utf8();
	int nlen = encode_cstring(cname.get_data(), nullptr);
	int predicted_peer = 0;
	uint32_t prediction_key = 0;
	const bool confirms = p_peer != 0 && p_spawner->get_spawn_prediction(oid, predicted_peer, prediction_key) && predicted_peer == p_peer;
	MAKE_ROOM(1 + 1 + 4 + 4 + 4 + 4 * sync_ids.size() + 4 + nlen + 4 + (is_custom ? 4 + spawn_arg_size : 0) + state_size);
	uint8_t *ptr = packet_cache.ptrw();
	ptr[0] = (uint8_t)SceneMultiplayer::NETWORK_COMMAND_SPAWN | (confirms ? (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT) : 0);
	ptr[1] = scene_id;
	int ofs = 2;
	ofs += encode_uint32(path_id, &ptr[ofs]);
	ofs += encode_uint32(nid, &ptr[ofs]);
	ofs += encode_uint32(sync_ids.size(), &ptr[ofs]);
	ofs += encode_uint32(nlen, &ptr[ofs]);
	for (uint32_t snid : sync_ids) {
		ofs += encode_uint32(snid, &ptr[ofs]);
	}
	ofs += encode_cstring(cname.get_data(), &ptr[ofs]);
	if (confirms) {
		ofs += encode_uint32(prediction_key, &ptr[ofs]);
	}
	// Write args
	if (is_custom) {
		ofs += encode_uint32(spawn_arg_size, &ptr[ofs]);
		Error err = MultiplayerAPI::encode_and_compress_variant(spawn_arg, &ptr[ofs], spawn_arg_size, false);
		ERR_FAIL_COND_V(err, err);
		ofs += spawn_arg_size;
	}
	// Write state.
	if (state_size) {
		Error err = spawn_reduced
				? MultiplayerSynchronizer::encode_state_quantized(state_varp.ptrw(), state_precisions.ptr(), state_varp.size(), &ptr[ofs], state_size, false, nullptr, state_ranges.ptr())
				: MultiplayerAPI::encode_and_compress_variants(state_varp.ptrw(), state_varp.size(), &ptr[ofs], state_size);
		ERR_FAIL_COND_V(err, err);
		ofs += state_size;
	}
	r_len = ofs;
	return OK;
}

Error SceneReplicationInterface::_make_despawn_packet(Node *p_node, int &r_len) {
	const ObjectID oid = p_node->get_instance_id();
	const TrackedNode *tnode = tracked_nodes.getptr(oid);
	ERR_FAIL_NULL_V(tnode, ERR_INVALID_PARAMETER);
	MAKE_ROOM(5);
	uint8_t *ptr = packet_cache.ptrw();
	ptr[0] = (uint8_t)SceneMultiplayer::NETWORK_COMMAND_DESPAWN;
	int ofs = 1;
	uint32_t nid = tnode->net_id;
	ofs += encode_uint32(nid, &ptr[ofs]);
	r_len = ofs;
	return OK;
}

Error SceneReplicationInterface::on_spawn_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len) {
	ERR_FAIL_COND_V_MSG(p_buffer_len < 18, ERR_INVALID_DATA, "Invalid spawn packet received");
	int ofs = 1; // The spawn/despawn command.
	uint8_t scene_id = p_buffer[ofs];
	ofs += 1;
	uint32_t node_target = decode_uint32(&p_buffer[ofs]);
	ofs += 4;
	MultiplayerSpawner *spawner = Object::cast_to<MultiplayerSpawner>(multiplayer_cache->get_cached_object(p_from, node_target));
	ERR_FAIL_NULL_V(spawner, ERR_DOES_NOT_EXIST);
	ERR_FAIL_COND_V(p_from != spawner->get_multiplayer_authority(), ERR_UNAUTHORIZED);

	uint32_t net_id = decode_uint32(&p_buffer[ofs]);
	ofs += 4;
	uint32_t sync_len = decode_uint32(&p_buffer[ofs]);
	ofs += 4;
	uint32_t name_len = decode_uint32(&p_buffer[ofs]);
	ofs += 4;
	const uint64_t wants = uint64_t(name_len) + uint64_t(sync_len) * 4;
	ERR_FAIL_COND_V_MSG(wants > uint64_t(p_buffer_len - ofs), ERR_INVALID_DATA, vformat("Invalid spawn packet size: %d, wants: %d", p_buffer_len, uint64_t(ofs) + wants));
	List<uint32_t> sync_ids;
	for (uint32_t i = 0; i < sync_len; i++) {
		sync_ids.push_back(decode_uint32(&p_buffer[ofs]));
		ofs += 4;
	}
	ERR_FAIL_COND_V_MSG(name_len < 1, ERR_INVALID_DATA, "Zero spawn name size.");

	// We need to make sure no trickery happens here, but we want to allow autogenerated ("@") node names.
	const String name = String::utf8((const char *)&p_buffer[ofs], name_len);
	ERR_FAIL_COND_V_MSG(name.validate_node_name() != name, ERR_INVALID_DATA, vformat("Invalid node name received: '%s'. Make sure to add nodes via 'add_child(node, true)' remotely.", name));
	ofs += name_len;
	uint32_t prediction_key = 0;
	if (p_buffer[0] & (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT)) {
		ERR_FAIL_COND_V(p_buffer_len - ofs < 4, ERR_INVALID_DATA);
		prediction_key = decode_uint32(&p_buffer[ofs]);
		ofs += 4;
	}

	// Check that we can spawn.
	Node *parent = spawner->get_node_or_null(spawner->get_spawn_path());
	ERR_FAIL_NULL_V(parent, ERR_UNCONFIGURED);
	ERR_FAIL_COND_V(!peers_info.has(p_from), ERR_UNAVAILABLE);
	ERR_FAIL_COND_V(peers_info[p_from].recv_nodes.has(net_id), ERR_ALREADY_IN_USE);
	const ObjectID spawner_id = spawner->get_instance_id();
	const uint32_t limit = spawner->get_spawn_limit();
	ERR_FAIL_COND_V_MSG(limit && remote_spawn_counts.has(spawner_id) && remote_spawn_counts[spawner_id] >= limit, ERR_OUT_OF_MEMORY, "Spawn limit reached!");

	Node *predicted = prediction_key ? spawner->take_predicted_node(prediction_key) : nullptr;
	Node *holder = parent->get_node_or_null(name);
	if (holder && holder != predicted && spawner->is_predicted(holder)) {
		holder->set_name(name + "_"); // Its name is only temporary.
	}
	if (predicted && (int64_t)_count_synchronizers(predicted, p_from) != (int64_t)sync_ids.size()) {
		WARN_PRINT(vformat("The predicted node \"%s\" has a different number of synchronizers than the authority's, spawning it again.", predicted->get_name()));
		if (predicted->get_parent()) {
			predicted->get_parent()->remove_child(predicted); // Frees its name.
		}
		predicted->queue_free();
		predicted = nullptr;
	}
	if (predicted && (predicted->get_parent() != parent || (predicted->get_name() != StringName(name) && parent->has_node(name)))) {
		predicted->queue_free();
		predicted = nullptr;
	}
	if (predicted) {
		return _adopt_predicted(p_from, spawner, predicted, name, net_id, sync_ids);
	}
	ERR_FAIL_COND_V(parent->has_node(name), ERR_INVALID_DATA);

	Node *node = nullptr;
	if (scene_id == MultiplayerSpawner::INVALID_ID) {
		// Custom spawn.
		ERR_FAIL_COND_V(p_buffer_len - ofs < 4, ERR_INVALID_DATA);
		uint32_t arg_size = decode_uint32(&p_buffer[ofs]);
		ofs += 4;
		ERR_FAIL_COND_V(arg_size > uint32_t(p_buffer_len - ofs), ERR_INVALID_DATA);
		Variant v;
		Error err = MultiplayerAPI::decode_and_decompress_variant(v, &p_buffer[ofs], arg_size, nullptr, false);
		ERR_FAIL_COND_V(err != OK, err);
		ofs += arg_size;
		node = spawner->instantiate_custom(v);
	} else {
		// Scene based spawn.
		node = spawner->instantiate_scene(scene_id);
	}
	ERR_FAIL_NULL_V(node, ERR_UNAUTHORIZED);
	node->set_name(name);

	// Add and track remote
	ObjectID oid = node->get_instance_id();
	TrackedNode &tobj = _track(oid);
	tobj.spawner = spawner_id;
	remote_spawn_counts[spawner_id]++;
	tobj.net_id = net_id;
	tobj.remote_peer = p_from;
	peers_info[p_from].recv_nodes[net_id] = oid;

	// The initial state will be applied during the sync config (i.e. before _ready).
	pending_spawn = node->get_instance_id();
	pending_spawn_remote = p_from;
	pending_buffer_size = p_buffer_len - ofs;
	pending_buffer = pending_buffer_size > 0 ? &p_buffer[ofs] : nullptr;
	pending_sync_net_ids = sync_ids;

	parent->add_child(node);
	spawner->emit_signal(SNAME("spawned"), node);

	pending_spawn = ObjectID();
	pending_spawn_remote = 0;
	pending_buffer = nullptr;
	pending_buffer_size = 0;
	if (pending_sync_net_ids.size()) {
		pending_sync_net_ids.clear();
		ERR_FAIL_V(ERR_INVALID_DATA); // Should have been consumed.
	}
	return OK;
}

int SceneReplicationInterface::_count_synchronizers(const Node *p_node, int p_authority) const {
	const TrackedNode *tnode = tracked_nodes.getptr(p_node->get_instance_id());
	int count = 0;
	if (tnode) {
		for (const ObjectID &sid : tnode->synchronizers) {
			const MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
			count += sync && sync->get_multiplayer_authority() == p_authority;
		}
	}
	return count;
}

Error SceneReplicationInterface::_adopt_predicted(int p_from, MultiplayerSpawner *p_spawner, Node *p_node, const String &p_name, uint32_t p_net_id, List<uint32_t> &p_sync_ids) {
	// The local prediction becomes the authority's node, keeping its current state.
	p_node->set_name(p_name);
	const ObjectID oid = p_node->get_instance_id();
	TrackedNode &tobj = _track(oid);
	tobj.spawner = p_spawner->get_instance_id();
	remote_spawn_counts[tobj.spawner]++;
	tobj.net_id = p_net_id;
	tobj.remote_peer = p_from;
	PeerInfo &info = peers_info[p_from];
	info.recv_nodes[p_net_id] = oid;
	for (const ObjectID &sid : tobj.synchronizers) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		if (!sync || sync->get_multiplayer_authority() != p_from) {
			continue;
		}
		ERR_FAIL_COND_V(p_sync_ids.is_empty(), ERR_BUG); // Checked by the caller.
		const uint32_t snid = p_sync_ids.front()->get();
		p_sync_ids.pop_front();
		info.recv_sync_ids[snid] = sid;
		sync->set_net_id(snid);
	}
	p_spawner->emit_signal(SNAME("predicted_spawn_confirmed"), p_node);
	return OK;
}

Error SceneReplicationInterface::on_despawn_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len) {
	ERR_FAIL_COND_V_MSG(p_buffer_len < 5, ERR_INVALID_DATA, "Invalid spawn packet received");
	int ofs = 1; // The spawn/despawn command.
	uint32_t net_id = decode_uint32(&p_buffer[ofs]);
	ofs += 4;

	// Untrack remote
	ERR_FAIL_COND_V(!peers_info.has(p_from), ERR_UNAUTHORIZED);
	PeerInfo &pinfo = peers_info[p_from];
	ERR_FAIL_COND_V(!pinfo.recv_nodes.has(net_id), ERR_UNAUTHORIZED);
	Node *node = get_id_as<Node>(pinfo.recv_nodes[net_id]);
	ERR_FAIL_NULL_V(node, ERR_BUG);

	const ObjectID oid = node->get_instance_id();
	ERR_FAIL_COND_V(!tracked_nodes.has(oid), ERR_BUG);
	MultiplayerSpawner *spawner = get_id_as<MultiplayerSpawner>(tracked_nodes[oid].spawner);
	ERR_FAIL_NULL_V(spawner, ERR_DOES_NOT_EXIST);
	ERR_FAIL_COND_V(p_from != spawner->get_multiplayer_authority(), ERR_UNAUTHORIZED);
	pinfo.recv_nodes.erase(net_id);

	if (node->get_parent() != nullptr) {
		node->get_parent()->remove_child(node);
	}
	node->queue_free();
	spawner->emit_signal(SNAME("despawned"), node);

	return OK;
}

bool SceneReplicationInterface::_verify_synchronizer(int p_peer, MultiplayerSynchronizer *p_sync, uint32_t &r_net_id) {
	r_net_id = p_sync->get_net_id();
	if (r_net_id == 0 || (r_net_id & 0x80000000)) {
		int path_id = 0;
		bool verified = multiplayer_cache->send_object_cache(p_sync, p_peer, path_id);
		ERR_FAIL_COND_V_MSG(path_id < 0, false, "This should never happen!");
		if (r_net_id == 0) {
			// First time path based ID.
			r_net_id = path_id | 0x80000000;
			p_sync->set_net_id(r_net_id | 0x80000000);
			authority_net_ids[r_net_id] = p_sync->get_instance_id();
		}
		return verified;
	}
	return true;
}

MultiplayerSynchronizer *SceneReplicationInterface::_find_synchronizer(int p_peer, uint32_t p_net_id) {
	MultiplayerSynchronizer *sync = nullptr;
	if (p_net_id & 0x80000000) {
		sync = Object::cast_to<MultiplayerSynchronizer>(multiplayer_cache->get_cached_object(p_peer, p_net_id & 0x7FFFFFFF));
	} else {
		const PeerInfo *pinfo = peers_info.getptr(p_peer);
		const ObjectID *sid = pinfo ? pinfo->recv_sync_ids.getptr(p_net_id) : nullptr;
		if (sid) {
			sync = get_id_as<MultiplayerSynchronizer>(*sid);
		}
	}
	return sync;
}

static bool _delta_precisions(SceneReplicationConfig *p_config, uint64_t p_indexes, Vector<int> &r_precisions, Vector<SceneReplicationConfig::QuantizeRange> &r_ranges) {
	const Vector<int> &watch = p_config->get_watch_precisions();
	const Vector<SceneReplicationConfig::QuantizeRange> &ranges = p_config->get_watch_ranges();
	r_precisions.clear();
	r_ranges.clear();
	bool reduced = false;
	const int count = MIN(watch.size(), 64);
	for (int i = 0; i < count; i++) {
		if ((p_indexes & (1ULL << i)) != 0) {
			r_precisions.push_back(watch[i]);
			r_ranges.push_back(ranges[i]);
			reduced |= watch[i] != SceneReplicationConfig::PRECISION_FULL;
		}
	}
	return reduced;
}

const SceneReplicationInterface::EncodedState *SceneReplicationInterface::_get_delta_state(MultiplayerSynchronizer *p_sync, uint64_t p_indexes) {
	EncodedState *esp = _get_state_cache(delta_state_cache, p_sync);
	ERR_FAIL_NULL_V(esp, nullptr);
	EncodedState &es = *esp;
	if (es.tick == network_tick && es.indexes == p_indexes) {
		return es.valid ? &es : nullptr;
	}
	es.tick = network_tick;
	es.indexes = p_indexes;
	es.valid = false;

	Vector<const Variant *> varp;
	for (int i = 0; i < 64; i++) {
		if (p_indexes & (1ULL << i)) {
			varp.push_back(&p_sync->get_watch_value(i));
		}
	}
	const Variant **vptr = varp.ptrw();
	Vector<int> precisions;
	Vector<SceneReplicationConfig::QuantizeRange> ranges;
	bool reduced = false;
	SceneReplicationConfig *cfg = p_sync->get_replication_config_ptr();
	if (cfg->is_watch_reduced_precision()) {
		reduced = _delta_precisions(cfg, p_indexes, precisions, ranges);
	}
	int size = 0;
	Error err = reduced
			? MultiplayerSynchronizer::encode_state_quantized(vptr, precisions.ptr(), varp.size(), nullptr, size, false, nullptr, ranges.ptr())
			: MultiplayerAPI::encode_and_compress_variants(vptr, varp.size(), nullptr, size);
	ERR_FAIL_COND_V_MSG(err != OK, nullptr, "Unable to encode delta state.");
	es.data.resize(size);
	if (size) {
		err = reduced
				? MultiplayerSynchronizer::encode_state_quantized(vptr, precisions.ptr(), varp.size(), es.data.ptrw(), size, false, nullptr, ranges.ptr())
				: MultiplayerAPI::encode_and_compress_variants(vptr, varp.size(), es.data.ptrw(), size);
		ERR_FAIL_COND_V_MSG(err != OK, nullptr, "Unable to encode delta state.");
	}
	es.valid = true;
	return &es;
}

bool SceneReplicationInterface::_is_delta_current(const PendingDelta &p_delta, const PeerInfo &p_info, MultiplayerSynchronizer *p_sync) {
	if (!p_sync || !p_info.sync_nodes.has(p_delta.oid) || p_sync->get_run_version() != p_delta.run || p_sync->get_replication_slot() != p_delta.slot) {
		return false;
	}
	SceneReplicationConfig *cfg = p_sync->get_replication_config_ptr();
	return cfg && cfg->get_layout_version() == p_delta.layout;
}

void SceneReplicationInterface::_send_delta(int p_peer, const LocalVector<ObjectID> &p_synchronizers, uint64_t p_usec) {
	ERR_FAIL_COND(!peers_info.has(p_peer));
	// Property getters run here and may disconnect peers, hide or free synchronizers, or send other packets.
	// Run them all before building anything, so hidden synchronizers never end up in a packet.
	pending_deltas.clear();
	for (const ObjectID &oid : p_synchronizers) {
		const PeerInfo *info = peers_info.getptr(p_peer);
		if (!info) {
			return;
		}
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(oid);
		if (!info->sync_nodes.has(oid)) {
			continue;
		}
		ERR_CONTINUE(!sync || !sync->get_replication_config_ptr() || !_has_authority(sync));
		uint32_t net_id = 0;
		if (topology_version != verified_version && !_verify_synchronizer(p_peer, sync, net_id)) {
			continue; // Restarted by a getter, this peer doesn't know the new ID yet.
		}
		const uint32_t slot = sync->get_replication_slot();
		ERR_CONTINUE(slot == UINT32_MAX);
		const uint64_t last_usec = slot < info->last_watch_usecs.size() ? info->last_watch_usecs[slot] : 0;
		const uint64_t version = topology_version;
		const uint64_t indexes = sync->get_delta_indexes(p_usec, last_usec);
		if (topology_version != version) {
			sync = get_id_as<MultiplayerSynchronizer>(oid);
			if (!sync || sync->get_replication_slot() != slot) {
				continue;
			}
		}
		if (indexes && sync->get_replication_config_ptr()) {
			pending_deltas.push_back({ oid, indexes, sync->get_run_version(), sync->get_replication_config_ptr()->get_layout_version(), slot });
		}
	}

	// Built into a separate buffer, since sending may use the shared one.
	LocalVector<uint8_t> &out = delta_packet;
	out.resize(1);
	out[0] = SceneMultiplayer::NETWORK_COMMAND_SYNC | (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT);
	for (const PendingDelta &E : pending_deltas) {
		const ObjectID oid = E.oid;
		uint64_t indexes = E.indexes;
		PeerInfo *info = peers_info.getptr(p_peer);
		if (!info) {
			return;
		}
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(oid);
		if (!_is_delta_current(E, *info, sync)) {
			continue; // Freed, hidden or restarted by a later getter.
		}
		const uint32_t slot = E.slot;
		SceneReplicationConfig *cfg = sync->get_replication_config_ptr();
		if (cfg->has_conditions()) {
			indexes &= cfg->get_watch_mask(sync->get_audience_for(p_peer));
		}
		if (indexes) {
			const EncodedState *es = _get_delta_state(sync, indexes);
			if (!es) {
				continue;
			}
			const Vector<uint8_t> data = es->data; // Sending may change the cached state.
			const int size = data.size();
			ERR_CONTINUE_MSG(size > delta_mtu, vformat("Synchronizer delta bigger than MTU will not be sent (%d > %d): %s", size, delta_mtu, sync->get_path()));
			if (size) {
				if (int(out.size()) + 4 + 8 + 4 + size > delta_mtu) {
					// Send what we got, and reset write.
					_send_raw(out.ptr(), out.size(), p_peer, true);
					out.resize(1);
					info = peers_info.getptr(p_peer);
					if (!info) {
						return;
					}
					sync = get_id_as<MultiplayerSynchronizer>(oid);
					if (!_is_delta_current(E, *info, sync)) {
						continue; // Sending may run scripts too.
					}
				}
				const int ofs = out.size();
				out.resize(ofs + 4 + 8 + 4 + size);
				uint8_t *ptr = out.ptr();
				int w = ofs;
				w += encode_uint32(sync->get_net_id(), &ptr[w]);
				w += encode_uint64(indexes, &ptr[w]);
				w += encode_uint32(size, &ptr[w]);
				memcpy(&ptr[w], data.ptr(), size);
			}
#ifdef DEBUG_ENABLED
			_profile_node_data("delta_out", oid, size);
#endif
		}
		if (slot >= info->last_watch_usecs.size()) {
			const uint32_t old_size = info->last_watch_usecs.size();
			info->last_watch_usecs.resize(slot + 1);
			for (uint32_t i = old_size; i <= slot; i++) {
				info->last_watch_usecs[i] = 0;
			}
		}
		info->last_watch_usecs[slot] = p_usec;
	}
	if (out.size() > 1) {
		// Got some left over to send.
		_send_raw(out.ptr(), out.size(), p_peer, true);
	}
}

Error SceneReplicationInterface::on_delta_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len) {
	int ofs = 1;
	while (ofs + 4 + 8 + 4 < p_buffer_len) {
		uint32_t net_id = decode_uint32(&p_buffer[ofs]);
		ofs += 4;
		uint64_t indexes = decode_uint64(&p_buffer[ofs]);
		ofs += 8;
		uint32_t size = decode_uint32(&p_buffer[ofs]);
		ofs += 4;
		ERR_FAIL_COND_V(size > uint32_t(p_buffer_len - ofs), ERR_INVALID_DATA);
		MultiplayerSynchronizer *sync = _find_synchronizer(p_from, net_id);
		Node *node = sync ? sync->get_root_node() : nullptr;
		if (!sync || sync->get_multiplayer_authority() != p_from || !node) {
			ofs += size;
			ERR_CONTINUE_MSG(true, "Ignoring delta for non-authority or invalid synchronizer.");
		}
		SceneReplicationConfig *dcfg = sync->get_replication_config_ptr();
		ERR_FAIL_COND_V(dcfg && dcfg->has_conditions() && (indexes & ~dcfg->get_watch_mask(sync->get_local_audience())), ERR_INVALID_DATA);
		List<NodePath> props = sync->get_delta_properties(indexes);
		ERR_FAIL_COND_V(props.is_empty(), ERR_INVALID_DATA);
		Vector<Variant> vars;
		vars.resize(props.size());
		int consumed = 0;
		Error err;
		Vector<int> precisions;
		Vector<SceneReplicationConfig::QuantizeRange> ranges;
		bool reduced = false;
		if (sync->get_replication_config_ptr()->is_watch_reduced_precision()) {
			reduced = _delta_precisions(sync->get_replication_config_ptr(), indexes, precisions, ranges);
		}
		if (reduced) {
			err = MultiplayerSynchronizer::decode_state_quantized(vars, precisions.ptr(), p_buffer + ofs, size, consumed, false, nullptr, ranges.ptr());
		} else {
			err = MultiplayerAPI::decode_and_decompress_variants(vars, p_buffer + ofs, size, consumed);
		}
		ERR_FAIL_COND_V(err != OK, err);
		ERR_FAIL_COND_V(uint32_t(consumed) != size, ERR_INVALID_DATA);
		if (!_is_finite_state(vars)) {
			ofs += size;
			ERR_CONTINUE_MSG(true, "Ignoring delta state with non-finite values.");
		}
		err = MultiplayerSynchronizer::set_state(props, node, vars);
		ERR_FAIL_COND_V(err != OK, err);
		ofs += size;
		sync->emit_signal(SNAME("delta_synchronized"));
#ifdef DEBUG_ENABLED
		_profile_node_data("delta_in", sync->get_instance_id(), size);
#endif
	}
	return OK;
}

SceneReplicationInterface::EncodedState *SceneReplicationInterface::_get_state_cache(LocalVector<EncodedState> &p_cache, const MultiplayerSynchronizer *p_sync) {
	const uint32_t slot = p_sync->get_replication_slot();
	ERR_FAIL_COND_V(slot == UINT32_MAX, nullptr);
	if (slot >= p_cache.size()) {
		p_cache.resize(slot + 1);
	}
	return &p_cache[slot];
}

SceneReplicationConfig::Audience SceneReplicationInterface::_send_audience(MultiplayerSynchronizer *p_sync, SceneReplicationConfig *p_config, int p_peer) {
	return p_config->has_conditions() ? p_sync->get_audience_for(p_peer) : SceneReplicationConfig::AUDIENCE_OTHERS;
}

const SceneReplicationInterface::EncodedState *SceneReplicationInterface::_get_sync_state(MultiplayerSynchronizer *p_sync, Node *p_node, SceneReplicationConfig::Audience p_audience) {
	const bool owner = p_audience == SceneReplicationConfig::AUDIENCE_OWNER;
	EncodedState *esp = _get_state_cache(owner ? sync_state_cache_owner : sync_state_cache, p_sync);
	ERR_FAIL_NULL_V(esp, nullptr);
	EncodedState &es = *esp;
	if (es.tick == network_tick) {
		return es.valid ? &es : nullptr;
	}
	es.tick = network_tick;
	es.valid = false;

	Vector<Variant> vars;
	Vector<const Variant *> varp;
	const ObjectID oid = p_sync->get_instance_id();
	const uint64_t run = p_sync->get_run_version();
	const Ref<SceneReplicationConfig> cfg = p_sync->get_replication_config_ptr();
	ERR_FAIL_COND_V(cfg.is_null(), nullptr);
	const SceneReplicationConfig::PropertySet &set = cfg->get_sync_set(p_audience);
	Error err = MultiplayerSynchronizer::get_state(set.props, p_node, vars, varp);
	if (!get_id_as<MultiplayerSynchronizer>(oid) || p_sync->get_run_version() != run) {
		return nullptr; // A getter freed or restarted it, or replaced its config. Try again in the next pass.
	}
	ERR_FAIL_COND_V_MSG(err != OK, nullptr, "Unable to retrieve sync state.");
	const int *precisions = set.reduced ? set.precisions.ptr() : nullptr;
	const SceneReplicationConfig::QuantizeRange *ranges = set.ranges.ptr();
	int size = 0;
	err = MultiplayerSynchronizer::encode_state_quantized(varp.ptrw(), precisions, varp.size(), nullptr, size, false, nullptr, ranges);
	ERR_FAIL_COND_V_MSG(err != OK, nullptr, "Unable to encode sync state.");
	/// @todo Handle single state above MTU.
	ERR_FAIL_COND_V_MSG(size > sync_mtu, nullptr, vformat("Node states bigger than MTU will not be sent (%d > %d): %s", size, sync_mtu, p_node->get_path()));
	es.data.resize(size);
	es.offsets.resize(varp.size() + 1);
	err = MultiplayerSynchronizer::encode_state_quantized(varp.ptrw(), precisions, varp.size(), es.data.ptrw(), size, false, es.offsets.ptr(), ranges);
	ERR_FAIL_COND_V_MSG(err != OK, nullptr, "Unable to encode sync state.");
	es.valid = true;
	es.history = nullptr;
	if (sync_delta_compression) {
		es.history = &(owner ? sync_history_owner : sync_history)[p_sync->get_instance_id()];
		StateSnapshot &snap = es.history->write(uint32_t(network_tick));
		snap.data.resize(size);
		if (size > 0) {
			memcpy(snap.data.ptr(), es.data.ptr(), size);
		}
		snap.offsets = es.offsets;
	}
	return &es;
}

void SceneReplicationInterface::_prepare_send_state(MultiplayerSynchronizer *p_sync, SyncSendState &r_state) {
	Node *node = p_sync->get_root_node();
	ERR_FAIL_NULL(node);
	SceneReplicationConfig *cfg = p_sync->get_replication_config_ptr();
	ERR_FAIL_NULL(cfg);
	r_state.net_id = p_sync->get_net_id();
	r_state.input_authority = p_sync->get_input_authority();
	if (r_state.input_authority) {
		r_state.last_input = p_sync->get_last_processed_input();
		r_state.input_report = p_sync->take_input_buffer_report();
	}
	r_state.priority = p_sync->get_replication_priority();
	r_state.falloff = p_sync->get_priority_distance();
	r_state.layer = -1;
	if (sync_bandwidth_limit > 0 && r_state.falloff > 0) {
		if (const Node2D *n2 = Object::cast_to<Node2D>(node)) {
			const Vector2 p = n2->get_global_position();
			r_state.position = Vector3(p.x, p.y, 0);
			r_state.layer = 0;
		}
#ifndef _3D_DISABLED
		else if (const Node3D *n3 = Object::cast_to<Node3D>(node)) {
			r_state.position = n3->get_global_position();
			r_state.layer = 1;
		}
#endif
	}
	r_state.owner = cfg->has_conditions() ? p_sync->get_owner_peer() : 0;
	for (int i = 0; i < 2; i++) {
		if (i == 1) {
			const PeerInfo *owner = r_state.owner ? peers_info.getptr(r_state.owner) : nullptr;
			if (!owner || !owner->sync_nodes.has(r_state.oid) || !get_id_as<MultiplayerSynchronizer>(r_state.oid)) {
				break;
			}
		}
		r_state.has_state[i] = _get_sync_state(p_sync, node, i ? SceneReplicationConfig::AUDIENCE_OWNER : SceneReplicationConfig::AUDIENCE_OTHERS) != nullptr;
	}
}

void SceneReplicationInterface::_prioritize_syncs(SyncSendJob &p_job) {
	PeerInfo &info = *p_job.info;
	const double cap = MAX(sync_bandwidth_limit * 0.1, (double)sync_mtu);
	if (info.sync_budget_usec != 0 && send_usec > info.sync_budget_usec) {
		info.sync_tokens = MIN(info.sync_tokens + sync_bandwidth_limit * (send_usec - info.sync_budget_usec) / 1000000.0, cap);
	}
	info.sync_budget_usec = send_usec;

	p_job.ranked.clear();
	for (const uint32_t slot : p_job.slots) {
		const SyncSendState &st = send_states[slot];
		if (slot >= info.sync_pending.size()) {
			const uint32_t old_size = info.sync_pending.size();
			info.sync_pending.resize(slot + 1);
			for (uint32_t i = old_size; i <= slot; i++) {
				info.sync_pending[i] = -1;
			}
		}
		float &pending = info.sync_pending[slot];
		if (st.due) {
			float priority = st.priority;
			if (st.falloff > 0 && st.layer >= 0 && st.layer == p_job.viewer_layer) {
				const real_t dist = st.position.distance_to(p_job.viewer_position);
				priority *= st.falloff / (st.falloff + dist);
			}
			pending = pending < 0 ? priority : pending + priority;
		}
		if (pending >= 0) {
			p_job.ranked.push_back({ pending, slot });
		}
	}
	// Heap with the highest priority on top, popped only while the budget lasts.
	SortArray<RankedSync, RankedSyncLower>().make_heap(0, p_job.ranked.size(), p_job.ranked.ptr());
}

void SceneReplicationInterface::_build_sync_packets(uint32_t p_index, void *p_unused) {
	SyncSendJob &job = send_jobs[p_index];
	PeerInfo *info = job.info;
	job.out.clear();
	job.out_sizes.clear();
#ifdef DEBUG_ENABLED
	job.profile.clear();
#endif
	const bool limited = sync_bandwidth_limit > 0;
	int64_t heap_end = 0;
	if (limited) {
		_prioritize_syncs(job);
		heap_end = job.ranked.size();
	}
	const bool use_delta = sync_delta_compression;
	const uint32_t tick = uint32_t(network_tick);
	job.packet.resize(/* header */ 13 + /* element */ 4 + 4 + 6 + sync_mtu);
	uint8_t *ptr = job.packet.ptr();
	ptr[0] = SceneMultiplayer::NETWORK_COMMAND_SYNC | (1 << SceneMultiplayer::CMD_FLAG_1_SHIFT);
	int ofs = 1;
	ofs += encode_uint16(job.sync_net_time, &ptr[ofs]);
	ofs += encode_uint32(uint32_t(send_usec / 1000), &ptr[ofs]);
	const int seq_ofs = ofs;
	SentRecord *record = nullptr;
	if (use_delta) {
		ptr[0] |= 1 << SceneMultiplayer::CMD_FLAG_2_SHIFT;
		record = &_begin_sent_record(*info);
		ofs += encode_uint16(record->seq, &ptr[ofs]);
		ofs += encode_uint32(tick, &ptr[ofs]);
	}
	const int header_size = ofs;
	auto flush = [&]() {
		const uint32_t at = job.out.size();
		job.out.resize(at + ofs);
		memcpy(job.out.ptr() + at, ptr, ofs);
		job.out_sizes.push_back(ofs);
		if (limited) {
			info->sync_tokens -= header_size;
		}
	};
	for (uint32_t next = 0;; next++) {
		uint32_t slot;
		if (limited) {
			if (heap_end == 0 || info->sync_tokens <= 0) {
				break;
			}
			SortArray<RankedSync, RankedSyncLower>().pop_heap(0, heap_end, job.ranked.ptr());
			slot = job.ranked[--heap_end].slot;
		} else {
			if (next >= job.slots.size()) {
				break;
			}
			slot = job.slots[next];
			if (!send_states[slot].due) {
				continue; // nothing to sync.
			}
		}
		const SyncSendState &st = send_states[slot];
		const SceneReplicationConfig::Audience audience = st.owner == job.peer ? SceneReplicationConfig::AUDIENCE_OWNER : SceneReplicationConfig::AUDIENCE_OTHERS;
		const bool owner = audience == SceneReplicationConfig::AUDIENCE_OWNER;
		if (!st.has_state[owner ? 1 : 0]) {
			continue;
		}
		const EncodedState *es = owner ? &sync_state_cache_owner[slot] : &sync_state_cache[slot];
		const uint8_t *payload = es->data.ptr();
		int size = es->data.size();
		bool is_delta_entry = false;
		SyncBaseline *baseline = use_delta && slot < info->baselines.size() ? &info->baselines[slot] : nullptr;
		if (baseline && baseline->audience != audience) {
			_forget_sync_baseline(*info, slot);
			baseline->audience = audience;
		}
		if (baseline && baseline->has_ack && es->history && size) {
			const StateSnapshot *base = es->history->find(baseline->acked_tick);
			const uint32_t age = tick - baseline->acked_tick;
			if (base && age > 0 && age < SYNC_HISTORY && base->offsets.size() == es->offsets.size()) {
				const int delta_size = _write_sync_delta(*es, *base, uint8_t(age), job.delta);
				if (delta_size < size) {
					payload = job.delta.ptr();
					size = delta_size;
					is_delta_entry = true;
				}
			}
		}
		const bool with_ack = st.input_authority == job.peer;
		if (ofs + 4 + 4 + 6 + size > sync_mtu) {
			// Send what we got, and reset write.
			flush();
			ofs = header_size;
			if (use_delta) {
				info->sync_send_seq++;
				record = &_begin_sent_record(*info);
				encode_uint16(record->seq, &ptr[seq_ofs]);
			}
		}
		const int entry_start = ofs;
		if (size) {
			if (use_delta) {
				const uint32_t nid = st.net_id;
				ofs += _encode_varint(((nid & 0x7FFFFFFF) << 1) | (nid >> 31), &ptr[ofs]);
				ofs += _encode_varint((uint32_t(size) << 2) | (with_ack ? 2 : 0) | (is_delta_entry ? 1 : 0), &ptr[ofs]);
			} else {
				ofs += encode_uint32(st.net_id, &ptr[ofs]);
				ofs += encode_uint32(uint32_t(size) | (with_ack ? 0x80000000 : 0), &ptr[ofs]);
			}
			if (with_ack) {
				ofs += _encode_varint(st.last_input, &ptr[ofs]);
				ptr[ofs++] = uint8_t(st.input_report);
			}
			memcpy(&ptr[ofs], payload, size);
			ofs += size;
			if (record) {
				record->entries.push_back({ slot, tick, baseline ? baseline->epoch : 0 });
			}
		}
		if (limited) {
			info->sync_tokens -= ofs - entry_start;
			_clear_sync_pending(*info, slot);
		}
#ifdef DEBUG_ENABLED
		if (send_profiling) {
			job.profile.push_back({ st.oid, size });
		}
#endif
	}
	if (ofs > header_size) {
		// Got some left over to send.
		flush();
		if (use_delta) {
			info->sync_send_seq++;
		}
	}
}

int SceneReplicationInterface::_encode_varint(uint32_t p_value, uint8_t *p_buffer) {
	int len = 0;
	while (p_value >= 0x80) {
		p_buffer[len++] = uint8_t(p_value | 0x80);
		p_value >>= 7;
	}
	p_buffer[len++] = uint8_t(p_value);
	return len;
}

int SceneReplicationInterface::_decode_varint(const uint8_t *p_buffer, int p_len, uint32_t &r_value) {
	r_value = 0;
	for (int i = 0; i < p_len && i < 5; i++) {
		r_value |= uint32_t(p_buffer[i] & 0x7F) << (7 * i);
		if (!(p_buffer[i] & 0x80)) {
			return i + 1;
		}
	}
	return 0;
}

SceneReplicationInterface::SentRecord &SceneReplicationInterface::_begin_sent_record(PeerInfo &p_info) {
	if (p_info.sent_records.size() != SYNC_SENT_RECORDS) {
		p_info.sent_records.resize(SYNC_SENT_RECORDS);
	}
	SentRecord &r = p_info.sent_records[p_info.sync_send_seq % SYNC_SENT_RECORDS];
	r.seq = p_info.sync_send_seq;
	r.valid = true;
	r.entries.clear();
	return r;
}

int SceneReplicationInterface::_write_sync_delta(const EncodedState &p_state, const StateSnapshot &p_base, uint8_t p_age, LocalVector<uint8_t> &r_out) {
	const int count = p_state.offsets.size() - 1;
	const int mask_len = (count + 7) / 8;
	r_out.resize(1 + mask_len + p_state.data.size());
	uint8_t *w = r_out.ptr();
	w[0] = p_age;
	memset(&w[1], 0, mask_len);
	int pos = 1 + mask_len;
	const uint8_t *cur = p_state.data.ptr();
	const uint8_t *base = p_base.data.ptr();
	for (int i = 0; i < count; i++) {
		const int from = p_state.offsets[i];
		const int len = p_state.offsets[i + 1] - from;
		const int base_from = p_base.offsets[i];
		const int base_len = p_base.offsets[i + 1] - base_from;
		if (len == base_len && memcmp(cur + from, base + base_from, len) == 0) {
			continue;
		}
		w[1 + i / 8] |= 1 << (i % 8);
		memcpy(&w[pos], cur + from, len);
		pos += len;
	}
	return pos;
}

void SceneReplicationInterface::_forget_watch_usec(PeerInfo &p_info, uint32_t p_slot) {
	if (p_slot < p_info.last_watch_usecs.size()) {
		p_info.last_watch_usecs[p_slot] = 0;
	}
}

void SceneReplicationInterface::_clear_sync_pending(PeerInfo &p_info, uint32_t p_slot) {
	if (p_slot < p_info.sync_pending.size()) {
		p_info.sync_pending[p_slot] = -1;
	}
}

void SceneReplicationInterface::_forget_sync_baseline(PeerInfo &p_info, uint32_t p_slot) {
	// Sized up so the epoch bump also invalidates acks for full states sent before any baseline existed.
	if (p_slot == UINT32_MAX) {
		return; // Never assigned a slot.
	}
	if (p_slot >= p_info.baselines.size()) {
		p_info.baselines.resize(p_slot + 1);
	}
	SyncBaseline &b = p_info.baselines[p_slot];
	b.has_ack = false;
	b.epoch++;
}

void SceneReplicationInterface::_record_received_sync(int p_from, uint16_t p_seq) {
	PeerInfo *info = peers_info.getptr(p_from);
	if (!info) {
		return;
	}
	if (!info->ack_started) {
		info->ack_started = true;
		info->ack_latest = p_seq;
		info->ack_bits = 0;
	} else {
		const int diff = int16_t(p_seq - info->ack_latest);
		if (diff > 0) {
			info->ack_bits = diff > 32 ? 0 : uint32_t(((uint64_t(info->ack_bits) << 1) | 1) << (diff - 1));
			info->ack_latest = p_seq;
		} else if (diff < 0 && diff >= -32) {
			info->ack_bits |= 1u << (-diff - 1);
		}
	}
	info->ack_dirty = true;
}

void SceneReplicationInterface::_send_sync_acks() {
	uint8_t buf[7];
	buf[0] = SceneMultiplayer::NETWORK_COMMAND_SYNC | (1 << SceneMultiplayer::CMD_FLAG_3_SHIFT);
	for (KeyValue<int, PeerInfo> &E : peers_info) {
		if (!E.value.ack_dirty) {
			continue;
		}
		E.value.ack_dirty = false;
		encode_uint16(E.value.ack_latest, &buf[1]);
		encode_uint32(E.value.ack_bits, &buf[3]);
		_send_raw(buf, sizeof(buf), E.key, false);
	}
}

void SceneReplicationInterface::_apply_sync_ack(PeerInfo &p_info, uint16_t p_seq) {
	if (p_info.sent_records.size() != SYNC_SENT_RECORDS) {
		return;
	}
	SentRecord &r = p_info.sent_records[p_seq % SYNC_SENT_RECORDS];
	if (!r.valid || r.seq != p_seq) {
		return;
	}
	r.valid = false;
	for (const SentEntry &e : r.entries) {
		if (e.slot >= p_info.baselines.size()) {
			p_info.baselines.resize(MAX(sync_slot_count, e.slot + 1));
		}
		SyncBaseline *b = &p_info.baselines[e.slot];
		if (b->epoch != e.epoch) {
			continue;
		}
		if (!b->has_ack || int32_t(e.tick - b->acked_tick) > 0) {
			b->acked_tick = e.tick;
			b->has_ack = true;
		}
	}
}

Error SceneReplicationInterface::_on_sync_ack(int p_from, const uint8_t *p_buffer, int p_buffer_len) {
	ERR_FAIL_COND_V_MSG(p_buffer_len != 7, ERR_INVALID_DATA, "Invalid sync ack received");
	PeerInfo *info = peers_info.getptr(p_from);
	ERR_FAIL_NULL_V(info, ERR_INVALID_PARAMETER);
	const uint16_t latest = decode_uint16(&p_buffer[1]);
	const uint32_t bits = decode_uint32(&p_buffer[3]);
	_apply_sync_ack(*info, latest);
	for (int i = 0; i < 32; i++) {
		if (bits & (1u << i)) {
			_apply_sync_ack(*info, uint16_t(latest - 1 - i));
		}
	}
	return OK;
}

Error SceneReplicationInterface::on_sync_receive(int p_from, const uint8_t *p_buffer, int p_buffer_len) {
	ERR_FAIL_COND_V(p_buffer_len < 1, ERR_INVALID_DATA);
	if (p_buffer[0] & (1 << SceneMultiplayer::CMD_FLAG_3_SHIFT)) {
		if (p_buffer[0] & (1 << SceneMultiplayer::CMD_FLAG_2_SHIFT)) {
			return _on_sync_input(p_from, p_buffer, p_buffer_len);
		}
		return _on_sync_ack(p_from, p_buffer, p_buffer_len);
	}
	ERR_FAIL_COND_V_MSG(p_buffer_len < 11, ERR_INVALID_DATA, "Invalid sync packet received");
	bool is_delta = (p_buffer[0] & (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT)) != 0;
	if (is_delta) {
		return on_delta_receive(p_from, p_buffer, p_buffer_len);
	}
	const bool has_time = (p_buffer[0] & (1 << SceneMultiplayer::CMD_FLAG_1_SHIFT)) != 0;
	uint16_t time = decode_uint16(&p_buffer[1]);
	int ofs = 3;
	uint32_t sender_ms = 0;
	if (has_time) {
		sender_ms = decode_uint32(&p_buffer[ofs]);
		ofs += 4;
	}
	const bool has_seq = (p_buffer[0] & (1 << SceneMultiplayer::CMD_FLAG_2_SHIFT)) != 0;
	uint16_t seq = 0;
	uint32_t tick = 0;
	if (has_seq) {
		ERR_FAIL_COND_V(ofs + 6 > p_buffer_len, ERR_INVALID_DATA);
		seq = decode_uint16(&p_buffer[ofs]);
		ofs += 2;
		tick = decode_uint32(&p_buffer[ofs]);
		ofs += 4;
	}
	// Only ack packets whose every entry was decoded and stored, so the sender never uses a baseline we lack.
	bool ackable = true;
	const uint64_t local_usec = multiplayer->get_sync_clock_usec();
	while (has_seq ? ofs < p_buffer_len : ofs + 8 < p_buffer_len) {
		uint32_t net_id;
		uint32_t size;
		bool is_delta_entry = false;
		bool has_ack = false;
		if (has_seq) {
			int len = _decode_varint(&p_buffer[ofs], p_buffer_len - ofs, net_id);
			ERR_FAIL_COND_V(len == 0, ERR_INVALID_DATA);
			net_id = (net_id >> 1) | (net_id << 31);
			ofs += len;
			uint32_t size_field;
			len = _decode_varint(&p_buffer[ofs], p_buffer_len - ofs, size_field);
			ERR_FAIL_COND_V(len == 0, ERR_INVALID_DATA);
			ofs += len;
			is_delta_entry = (size_field & 1) != 0;
			has_ack = (size_field & 2) != 0;
			size = size_field >> 2;
		} else {
			net_id = decode_uint32(&p_buffer[ofs]);
			ofs += 4;
			size = decode_uint32(&p_buffer[ofs]);
			ofs += 4;
			has_ack = (size & 0x80000000) != 0;
			size &= 0x7FFFFFFF;
		}
		uint32_t input_ack = 0;
		int8_t buffer_report = 0;
		if (has_ack) {
			const int len = _decode_varint(&p_buffer[ofs], p_buffer_len - ofs, input_ack);
			ERR_FAIL_COND_V(len == 0, ERR_INVALID_DATA);
			ofs += len;
			ERR_FAIL_COND_V(ofs >= p_buffer_len, ERR_INVALID_DATA);
			buffer_report = int8_t(p_buffer[ofs++]);
		}
		ERR_FAIL_COND_V(size > uint32_t(p_buffer_len - ofs), ERR_INVALID_DATA);
		ERR_FAIL_COND_V(is_delta_entry && (!has_seq || size < 1), ERR_INVALID_DATA);
		MultiplayerSynchronizer *sync = _find_synchronizer(p_from, net_id);
		if (!sync) {
			// Not received yet.
			ofs += size;
			ackable = false;
			continue;
		}
		Node *node = sync->get_root_node();
		if (sync->get_multiplayer_authority() != p_from || !node) {
			// Not valid for me.
			ofs += size;
			ackable = false;
			ERR_CONTINUE_MSG(true, "Ignoring sync data from non-authority or for missing node.");
		}
		const Ref<SceneReplicationConfig> cfg = sync->get_replication_config_ptr(); // Setters may replace it.
		if (cfg.is_null()) {
			ofs += size;
			ackable = false;
			continue;
		}
		const bool too_old = !has_seq && !sync->update_inbound_sync_time(time);
		if (too_old) {
			ofs += size;
			continue;
		}
		const SceneReplicationConfig::PropertySet &set = cfg->get_sync_set(sync->get_local_audience());
		const List<NodePath> &props = set.props;
		const int *precisions = set.reduced ? set.precisions.ptr() : nullptr;
		const SceneReplicationConfig::QuantizeRange *ranges = set.ranges.ptr();
		const uint8_t *state = &p_buffer[ofs];
		int state_len = size;
		if (is_delta_entry) {
			const StateHistory *history = recv_history.getptr(sync->get_instance_id());
			const StateSnapshot *base = history ? history->find(tick - state[0]) : nullptr;
			if (!base || base->offsets.size() != uint32_t(props.size() + 1)) {
				ofs += size;
				ackable = false;
				continue;
			}
			const int mask_len = (props.size() + 7) / 8;
			ERR_FAIL_COND_V(int(size) < 1 + mask_len, ERR_INVALID_DATA);
			const uint8_t *mask = &state[1];
			int pos = 1 + mask_len;
			rebuild_scratch.clear();
			Vector<Variant> one;
			one.resize(1);
			for (int i = 0; i < props.size(); i++) {
				const uint8_t *from;
				int len;
				if (mask[i / 8] & (1 << (i % 8))) {
					ERR_FAIL_COND_V(pos >= int(size), ERR_INVALID_DATA);
					Error derr = MultiplayerSynchronizer::decode_state_quantized(one, precisions ? &precisions[i] : nullptr, &state[pos], size - pos, len, false, nullptr, &ranges[i]);
					ERR_FAIL_COND_V(derr != OK, derr);
					from = &state[pos];
					pos += len;
				} else {
					from = base->data.ptr() + base->offsets[i];
					len = base->offsets[i + 1] - base->offsets[i];
				}
				const int at = rebuild_scratch.size();
				rebuild_scratch.resize(at + len);
				memcpy(rebuild_scratch.ptr() + at, from, len);
			}
			ERR_FAIL_COND_V(pos != int(size), ERR_INVALID_DATA);
			state = rebuild_scratch.ptr();
			state_len = rebuild_scratch.size();
		}
		Vector<Variant> vars;
		vars.resize(props.size());
		LocalVector<int> offsets;
		offsets.resize(props.size() + 1);
		int consumed = 0;
		Error err = MultiplayerSynchronizer::decode_state_quantized(vars, precisions, state, state_len, consumed, false, offsets.ptr(), ranges);
		ERR_FAIL_COND_V(err, err);
		ERR_FAIL_COND_V(consumed != state_len, ERR_INVALID_DATA);
		if (!_is_finite_state(vars)) {
			ofs += size;
			ackable = false;
			ERR_CONTINUE_MSG(true, "Ignoring sync state with non-finite values.");
		}
		if (has_seq) {
			if (state_len > 65535) {
				// Too large to keep as a baseline, apply without acking.
				ackable = false;
			} else {
				StateHistory &history = recv_history[sync->get_instance_id()];
				const StateSnapshot &prev = history.slots[tick % SYNC_HISTORY];
				if (prev.valid && int32_t(prev.tick - tick) > 0) {
					// Keep the newer baseline in this slot.
					ackable = false;
				} else {
					StateSnapshot &snap = history.write(tick);
					snap.data.resize(state_len);
					memcpy(snap.data.ptr(), state, state_len);
					snap.offsets = offsets;
				}
			}
			if (!sync->update_inbound_sync_time(time)) {
				// Stored as a baseline, but too old to apply.
				ofs += size;
				continue;
			}
		}
		const bool predicted = sync->is_input_authority();
		if (predicted) {
			sync->set_input_net_id(net_id);
			if (has_ack) {
				sync->receive_input_buffer_report(buffer_report);
			}
			const ObjectID sync_id = sync->get_instance_id();
			const ObjectID node_id = node->get_instance_id();
			err = sync->reconcile(props, node, vars, input_ack, local_usec);
			if (!ObjectDB::get_instance(sync_id) || !ObjectDB::get_instance(node_id)) {
				ofs += size;
				continue; // Freed by a replay_input handler.
			}
			if (err == OK && sync->is_correcting()) {
				correcting_syncs.insert(sync->get_instance_id());
			}
		} else {
			err = sync->apply_sync_state(props, node, vars, has_time, sender_ms, local_usec);
		}
		ERR_FAIL_COND_V(err, err);
		if (!predicted && has_time && sync->get_interpolation_delay() > 0 && set.interpolated) {
			interpolating_syncs.insert(sync->get_instance_id());
		}
		ofs += size;
		sync->emit_signal(SNAME("synchronized"));
#ifdef DEBUG_ENABLED
		_profile_node_data("sync_in", sync->get_instance_id(), size);
#endif
	}
	if (has_seq && ackable) {
		_record_received_sync(p_from, seq);
	}
	return OK;
}

void SceneReplicationInterface::set_max_sync_packet_size(int p_size) {
	ERR_FAIL_COND_MSG(p_size < 128, "Sync maximum packet size must be at least 128 bytes.");
	sync_mtu = p_size;
}

int SceneReplicationInterface::get_max_sync_packet_size() const {
	return sync_mtu;
}

void SceneReplicationInterface::set_sync_bandwidth_limit(int p_bytes_per_second) {
	sync_bandwidth_limit = MAX(p_bytes_per_second, 0);
	for (KeyValue<int, PeerInfo> &E : peers_info) {
		E.value.sync_pending.clear();
		E.value.sync_budget_usec = 0;
	}
}

int SceneReplicationInterface::get_sync_bandwidth_limit() const {
	return sync_bandwidth_limit;
}

void SceneReplicationInterface::set_sync_delta_compression(bool p_enabled) {
	if (sending_syncs) {
		// Sync states being sent point into the caches, so apply after this tick.
		pending_delta_compression = p_enabled ? 1 : 0;
		return;
	}
	sync_delta_compression = p_enabled;
	sync_state_cache.clear();
	sync_state_cache_owner.clear();
	sync_history.clear();
	sync_history_owner.clear();
	for (KeyValue<int, PeerInfo> &E : peers_info) {
		E.value.baselines.clear();
	}
}

bool SceneReplicationInterface::is_sync_delta_compression_enabled() const {
	return pending_delta_compression >= 0 ? pending_delta_compression == 1 : sync_delta_compression;
}

void SceneReplicationInterface::set_max_delta_packet_size(int p_size) {
	ERR_FAIL_COND_MSG(p_size < 128, "Sync maximum packet size must be at least 128 bytes.");
	delta_mtu = p_size;
}

int SceneReplicationInterface::get_max_delta_packet_size() const {
	return delta_mtu;
}

void SceneReplicationInterface::set_lag_compensation_window(double p_seconds) {
	ERR_FAIL_COND_MSG(p_seconds < 0 || !Math::is_finite(p_seconds), "Lag compensation window must be a finite value >= 0.");
	lag_compensation_window = p_seconds;
	if (p_seconds == 0) {
		restore();
		for (const ObjectID &sid : sync_nodes) {
			MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
			if (sync) {
				sync->clear_lag_history();
			}
		}
	}
}

double SceneReplicationInterface::get_lag_compensation_window() const {
	return lag_compensation_window;
}

int SceneReplicationInterface::rewind(double p_time, const HashSet<ObjectID> &p_exclude) {
	int count = 0;
	for (const ObjectID &sid : sync_nodes) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		if (!sync || !_has_authority(sync) || p_exclude.has(sid)) {
			continue;
		}
		Node *root = sync->get_root_node();
		if (root && p_exclude.has(root->get_instance_id())) {
			continue;
		}
		const bool was = sync->is_rewound();
		if (sync->rewind(p_time)) {
			count++;
			if (!was) {
				rewound_syncs.push_back(sid);
			}
		}
	}
	return count;
}

bool SceneReplicationInterface::has_rewound() const {
	if (!rewound_syncs.is_empty()) {
		return true;
	}
	// MultiplayerSynchronizer.rewind() can also be called directly.
	for (const ObjectID &sid : sync_nodes) {
		const MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		if (sync && sync->is_rewound()) {
			return true;
		}
	}
	return false;
}

void SceneReplicationInterface::restore() {
	for (uint32_t i = rewound_syncs.size(); i > 0; i--) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(rewound_syncs[i - 1]);
		if (sync) {
			sync->restore();
		}
	}
	rewound_syncs.clear();
}

void SceneReplicationInterface::shift_interpolation(double p_ms) {
	for (const ObjectID &sid : interpolating_syncs) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(sid);
		if (sync) {
			sync->shift_interpolation(p_ms);
		}
	}
}

void SceneReplicationInterface::notify_input_submitted(MultiplayerSynchronizer *p_sync) {
	input_senders.insert(p_sync->get_instance_id());
}

void SceneReplicationInterface::_send_inputs(uint64_t p_usec) {
	static constexpr int MAX_SENT = 8;
	static constexpr int MAX_BYTES = 1024;
	for (HashSet<ObjectID>::Iterator I = input_senders.begin(); I;) {
		MultiplayerSynchronizer *sync = get_id_as<MultiplayerSynchronizer>(*I);
		const ObjectID sid = *I;
		++I;
		if (!sync || !sync->is_input_authority() || !sync->has_inputs_to_send()) {
			input_senders.erase(sid);
			continue;
		}
		if (sync->get_input_net_id() == 0 || !sync->take_inputs_due(p_usec)) {
			continue;
		}
		const LocalVector<MultiplayerSynchronizer::InputEntry> &inputs = sync->get_pending_inputs();
		int first = inputs.size();
		int bytes = 0;
		while (first > 0 && int(inputs.size()) - first < MAX_SENT) {
			int len = 0;
			Error err = MultiplayerAPI::encode_and_compress_variant(inputs[first - 1].input, nullptr, len, false);
			if (err != OK || len == 0 || bytes + len + 5 > MAX_BYTES) {
				break;
			}
			bytes += len + 5;
			first--;
		}
		const int count = inputs.size() - first;
		if (count == 0) {
			input_senders.erase(sid); // Retrying would fail again.
		}
		ERR_CONTINUE_MSG(count == 0, vformat("Input for %s could not be encoded or is larger than %d bytes.", sync->get_path(), MAX_BYTES));
		MAKE_ROOM(1 + 5 + 5 + 1 + bytes);
		uint8_t *ptr = packet_cache.ptrw();
		ptr[0] = SceneMultiplayer::NETWORK_COMMAND_SYNC | (1 << SceneMultiplayer::CMD_FLAG_3_SHIFT) | (1 << SceneMultiplayer::CMD_FLAG_2_SHIFT);
		int ofs = 1;
		ofs += _encode_varint(sync->get_input_net_id(), &ptr[ofs]);
		ofs += _encode_varint(inputs[inputs.size() - 1].seq, &ptr[ofs]);
		ptr[ofs++] = uint8_t(count);
		for (uint32_t i = first; i < inputs.size(); i++) {
			if (i > uint32_t(first) && inputs[i].input == inputs[i - 1].input) {
				// Same as the previous input.
				ptr[ofs++] = 0;
				continue;
			}
			int len = 0;
			MultiplayerAPI::encode_and_compress_variant(inputs[i].input, nullptr, len, false);
			ofs += _encode_varint(len, &ptr[ofs]);
			MultiplayerAPI::encode_and_compress_variant(inputs[i].input, &ptr[ofs], len, false);
			ofs += len;
		}
		_send_raw(packet_cache.ptr(), ofs, sync->get_multiplayer_authority(), false);
	}
}

Error SceneReplicationInterface::_on_sync_input(int p_from, const uint8_t *p_buffer, int p_buffer_len) {
	int ofs = 1;
	uint32_t net_id = 0;
	uint32_t newest = 0;
	int len = _decode_varint(&p_buffer[ofs], p_buffer_len - ofs, net_id);
	ERR_FAIL_COND_V(len == 0, ERR_INVALID_DATA);
	ofs += len;
	len = _decode_varint(&p_buffer[ofs], p_buffer_len - ofs, newest);
	ERR_FAIL_COND_V(len == 0, ERR_INVALID_DATA);
	ofs += len;
	ERR_FAIL_COND_V(ofs >= p_buffer_len, ERR_INVALID_DATA);
	const uint32_t count = p_buffer[ofs++];
	ERR_FAIL_COND_V(count == 0 || count > newest, ERR_INVALID_DATA);

	const ObjectID *sid = authority_net_ids.getptr(net_id);
	MultiplayerSynchronizer *sync = sid ? get_id_as<MultiplayerSynchronizer>(*sid) : nullptr;
	if (!sync || sync->get_input_authority() != p_from || !_has_authority(sync)) {
		return OK;
	}
	Variant input;
	for (uint32_t i = 0; i < count; i++) {
		uint32_t size = 0;
		len = _decode_varint(&p_buffer[ofs], p_buffer_len - ofs, size);
		ERR_FAIL_COND_V(len == 0, ERR_INVALID_DATA);
		ofs += len;
		if (size == 0) {
			ERR_FAIL_COND_V(i == 0, ERR_INVALID_DATA);
			sync->queue_input(newest - count + 1 + i, input);
			continue;
		}
		ERR_FAIL_COND_V(size > uint32_t(p_buffer_len - ofs), ERR_INVALID_DATA);
		int consumed = 0;
		Error err = MultiplayerAPI::decode_and_decompress_variant(input, &p_buffer[ofs], size, &consumed, false);
		ERR_FAIL_COND_V(err != OK || uint32_t(consumed) != size, ERR_INVALID_DATA);
		ERR_FAIL_COND_V_MSG(!_is_finite_value(input), ERR_INVALID_DATA, "Ignoring input with non-finite values.");
		ofs += size;
		sync->queue_input(newest - count + 1 + i, input);
	}
	ERR_FAIL_COND_V(ofs != p_buffer_len, ERR_INVALID_DATA);
	return OK;
}
