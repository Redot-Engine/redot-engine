/**************************************************************************/
/*  scene_multiplayer.cpp                                                 */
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
 * @file scene_multiplayer.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "scene_multiplayer.h"

#include "multiplayer_replay_peer.h"

#include "core/debugger/engine_debugger.h"
#include "core/io/marshalls.h"

#ifdef DEBUG_ENABLED
#include "multiplayer_debugger.h"

#include "core/os/os.h"
#endif

#ifdef DEBUG_ENABLED
_FORCE_INLINE_ void SceneMultiplayer::_profile_bandwidth(const char *p_what, int p_value) {
	if (EngineDebugger::is_profiling(SNAME("multiplayer:bandwidth"))) {
		Array values = {
			String(p_what),
			OS::get_singleton()->get_ticks_msec(),
			p_value
		};
		EngineDebugger::profiler_add_frame_data(SNAME("multiplayer:bandwidth"), values);
	}
}

void SceneMultiplayer::_profile_peers() {
	if (!EngineDebugger::is_profiling(SNAME("multiplayer:peers"))) {
		return;
	}
	const uint64_t now = OS::get_singleton()->get_ticks_msec();
	if (peer_profile_session != MultiplayerDebugger::peers_profiler_session) {
		// The first sample after profiling starts would cover time spent not profiling.
		peer_profile_session = MultiplayerDebugger::peers_profiler_session;
		last_peer_profile_msec = now;
		for (const ObjectID &oid : replicator->get_sync_nodes()) {
			MultiplayerSynchronizer *sync = ObjectDB::get_instance<MultiplayerSynchronizer>(oid);
			if (sync) {
				sync->take_prediction_stats();
			}
		}
		return;
	}
	if (now - last_peer_profile_msec < 250) {
		return;
	}
	const uint64_t interval = now - last_peer_profile_msec;
	last_peer_profile_msec = now;
	Dictionary peers;
	for (const KeyValue<int, PeerStats> &E : peer_stats) {
		peers[E.key] = get_peer_stats(E.key);
	}
	Dictionary snapshot;
	snapshot["id"] = get_unique_id();
	snapshot["root"] = String(root_path);
	snapshot["replaying"] = is_replaying();
	snapshot["recording"] = recording;
	snapshot["interval_msec"] = interval;
	snapshot["peers"] = peers;
	Array predictions;
	for (const ObjectID &oid : replicator->get_sync_nodes()) {
		MultiplayerSynchronizer *sync = ObjectDB::get_instance<MultiplayerSynchronizer>(oid);
		if (!sync || !sync->is_input_authority()) {
			continue;
		}
		Dictionary stats = sync->take_prediction_stats();
		if (int(stats["reconciles"]) > 0) {
			stats["path"] = String(sync->get_path());
			predictions.push_back(stats);
		}
	}
	snapshot["predictions"] = predictions;
	EngineDebugger::profiler_add_frame_data(SNAME("multiplayer:peers"), Array{ uint64_t(get_instance_id()), snapshot });
}
#endif

void SceneMultiplayer::_update_status() {
	MultiplayerPeer::ConnectionStatus status = multiplayer_peer.is_valid() ? multiplayer_peer->get_connection_status() : MultiplayerPeer::CONNECTION_DISCONNECTED;
	if (last_connection_status != status) {
		if (status == MultiplayerPeer::CONNECTION_DISCONNECTED) {
			if (last_connection_status == MultiplayerPeer::CONNECTION_CONNECTING) {
				emit_signal(SNAME("connection_failed"));
			} else {
				emit_signal(SNAME("server_disconnected"));
			}
			clear();
		}
		last_connection_status = status;
	}
}

Error SceneMultiplayer::poll() {
	_update_status();
	if (last_connection_status == MultiplayerPeer::CONNECTION_DISCONNECTED) {
		return OK;
	}

	MultiplayerReplayPeer *replay = Object::cast_to<MultiplayerReplayPeer>(multiplayer_peer.ptr());
	{
		const Ref<MultiplayerPeer> polled = multiplayer_peer; // Signal handlers may replace it.
		if (replay && replay->consume_restart()) {
			_restart_replay();
			if (multiplayer_peer != polled) {
				return OK;
			}
		}
		polled->poll();
	}
	replay = Object::cast_to<MultiplayerReplayPeer>(multiplayer_peer.ptr());
	auto apply_replay_seek = [&]() {
		const double shift = replay ? replay->consume_seek_shift() : 0;
		if (shift != 0) {
			replicator->shift_interpolation(shift);
		}
	};
	apply_replay_seek();

	_update_status();
	if (last_connection_status != MultiplayerPeer::CONNECTION_CONNECTED) {
		// We might be still connecting, or polling might have resulted in a disconnection.
		return OK;
	}

	while (multiplayer_peer->get_available_packet_count()) {
		int sender = multiplayer_peer->get_packet_peer();
		const uint8_t *packet;
		int len;

		int channel = multiplayer_peer->get_packet_channel();
		MultiplayerPeer::TransferMode mode = multiplayer_peer->get_packet_mode();

		Error err = multiplayer_peer->get_packet(&packet, len);
		ERR_FAIL_COND_V_MSG(err != OK, err, vformat("Error getting packet! %d", err));

#ifdef DEBUG_ENABLED
		_profile_bandwidth("in", len);
#endif

		// Replays were recorded after simulation, so they are delivered as recorded.
		if (!replay && (_is_simulating() || simulated_head < simulated_packets.size()) && connected_peers.has(sender)) {
			_simulate_packet(sender, packet, len, channel, mode);
			continue;
		}
		if (!_handle_packet(sender, packet, len, channel, mode)) {
			return OK;
		}
		replay = Object::cast_to<MultiplayerReplayPeer>(multiplayer_peer.ptr());
		apply_replay_seek(); // A signal handler may have moved the position.
	}
	replay = Object::cast_to<MultiplayerReplayPeer>(multiplayer_peer.ptr());
	if (replay) {
		replay->end_delivery();
	}
	if (simulated_head < simulated_packets.size()) {
		const uint64_t now = OS::get_singleton()->get_ticks_usec();
		LocalVector<SimulatedPacket> due;
		while (simulated_head < simulated_packets.size() && simulated_packets[simulated_head].release_usec <= now) {
			due.push_back(std::move(simulated_packets[simulated_head]));
			simulated_head++;
		}
		if (simulated_head == simulated_packets.size()) {
			simulated_packets.clear();
			simulated_head = 0;
		} else if (simulated_head > 64 && simulated_head * 2 > simulated_packets.size()) {
			for (uint32_t i = simulated_head; i < simulated_packets.size(); i++) {
				simulated_packets[i - simulated_head] = std::move(simulated_packets[i]);
			}
			simulated_packets.resize(simulated_packets.size() - simulated_head);
			simulated_head = 0;
		}
		for (const SimulatedPacket &sp : due) {
			if (!connected_peers.has(sp.sender)) {
				continue;
			}
			if (!_handle_packet(sp.sender, sp.data.ptr(), sp.data.size(), sp.channel, sp.mode)) {
				return OK;
			}
		}
	}
	if (version_unsent.size()) {
		// Some peers report connections before they can send, so retry the version.
		LocalVector<int> sent;
		for (const int P : version_unsent) {
			if ((!pending_peers.has(P) && !connected_peers.has(P)) || _send_version(P) == OK) {
				sent.push_back(P);
			}
		}
		for (const int P : sent) {
			version_unsent.erase(P);
		}
	}
	if (pending_peers.size()) {
		LocalVector<int> expired;
		const uint64_t time = OS::get_singleton()->get_ticks_msec();
		for (const KeyValue<int, PendingPeer> &pending : pending_peers) {
			const uint64_t timeout = pending.value.auth || auth_timeout ? auth_timeout : VERSION_TIMEOUT_MSEC;
			if (timeout && pending.value.time + timeout <= time) {
				expired.push_back(pending.key);
			}
		}
		// Disconnecting can erase from pending_peers synchronously, so do it outside the loop.
		for (const int P : expired) {
			const PendingPeer *pending = pending_peers.getptr(P);
			if (!pending) {
				continue;
			}
			const bool auth = pending->auth;
			if (!pending->version) {
				WARN_PRINT(vformat("Disconnecting peer %d: it sent no multiplayer protocol version. It is likely running an incompatible engine build.", P));
			}
			pending_peers.erase(P);
			multiplayer_peer->disconnect_peer(P);
			if (auth) {
				emit_signal(SNAME("peer_authentication_failed"), P);
			}
		}
	}
	_update_status();
	if (last_connection_status != MultiplayerPeer::CONNECTION_CONNECTED) { // Signals might have triggered disconnection.
		return OK;
	}

	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	_update_stats(now);
	if (ping_interval_usec && !is_replaying()) {
		if (last_ping_usec == 0 || now - last_ping_usec >= ping_interval_usec) {
			last_ping_usec = now;
			_send_pings(now);
		}
	}

	replicator->on_network_process();
#ifdef DEBUG_ENABLED
	_profile_peers();
#endif
	return OK;
}

bool SceneMultiplayer::_handle_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode) {
	if (pending_peers.has(p_sender)) {
		return _handle_pending_packet(p_sender, p_packet, p_len, p_channel, p_mode);
	}

	if (!connected_peers.has(p_sender)) {
		// Received before the peer disconnected, but delivered after.
		return true;
	}
	_count_traffic(p_sender, 0, p_packet, p_len);
	if (recording) {
		_record_packet(p_sender, p_packet, p_len, p_channel, p_mode);
	}

	if (p_len && (p_packet[0] & CMD_MASK) == NETWORK_COMMAND_SYS) {
		// Sys messages are processed separately since they might call _process_packet themselves.
		if (p_len > 1 && p_packet[1] == SYS_COMMAND_AUTH) {
			// If we are here, we already admitted the peer locally, and this is just a confirmation packet.
			ERR_FAIL_COND_V(p_len != 2, true);
			return true;
		}
		if (p_len > 1 && p_packet[1] == SYS_COMMAND_VERSION) {
			return true;
		}

		_process_sys(p_sender, p_packet, p_len, p_mode, p_channel);
	} else {
		remote_sender_id = p_sender;
		_process_packet(p_sender, p_packet, p_len);
		remote_sender_id = 0;
	}

	_update_status();
	// Processing a packet might have resulted in a disconnection.
	return last_connection_status == MultiplayerPeer::CONNECTION_CONNECTED;
}

bool SceneMultiplayer::_handle_pending_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode) {
	PendingPeer &pending = pending_peers[p_sender];
	const bool sys = p_len >= 2 && (p_packet[0] & CMD_MASK) == NETWORK_COMMAND_SYS;
	const bool handshake = sys && (p_packet[1] == SYS_COMMAND_VERSION || p_packet[1] == SYS_COMMAND_AUTH);
	if (!handshake && p_mode != MultiplayerPeer::TRANSFER_MODE_RELIABLE) {
		// Unreliable traffic can overtake a resent handshake packet, and may be dropped anyway.
		return true;
	}
	if (++pending.packets > MAX_AUTH_PACKETS) {
		print_verbose(vformat("Disconnecting peer %d: too many packets before admission.", p_sender));
		multiplayer_peer->disconnect_peer(p_sender);
		return true;
	}
	if (!handshake && (!pending.version || pending.local)) {
		// The remote admitted us before its last handshake packet arrived (e.g. it was lost and resent).
		if (pending.early_bytes + p_len > MAX_EARLY_BYTES) {
			print_verbose(vformat("Disconnecting peer %d: too much traffic before admission.", p_sender));
			multiplayer_peer->disconnect_peer(p_sender);
			return true;
		}
		pending.early.push_back(PendingPacket());
		PendingPacket &early = pending.early[pending.early.size() - 1];
		early.data.resize(p_len);
		if (p_len) {
			memcpy(early.data.ptrw(), p_packet, p_len);
		}
		early.channel = p_channel;
		early.mode = p_mode;
		pending.early_bytes += p_len;
		return true;
	}
	if (!pending.version) {
		if (p_packet[1] == SYS_COMMAND_VERSION) {
			const uint32_t version = p_len == SYS_CMD_SIZE ? decode_uint32(&p_packet[2]) : 0;
			if (version != PROTOCOL_VERSION) {
				ERR_PRINT(vformat("Disconnecting peer %d: it uses multiplayer protocol version %d, this build uses %d. All peers must run compatible engine builds.", p_sender, version, PROTOCOL_VERSION));
				multiplayer_peer->disconnect_peer(p_sender);
				return true;
			}
			pending.version = true;
			if (!pending.auth || (pending.local && pending.remote)) {
				return _admit_pending(p_sender);
			}
			return true;
		}
		ERR_PRINT(vformat("Disconnecting peer %d: it sent no multiplayer protocol version. It is likely running an incompatible engine build.", p_sender));
		multiplayer_peer->disconnect_peer(p_sender);
		return true;
	}
	if (!sys || p_packet[1] != SYS_COMMAND_AUTH) {
		print_verbose(vformat("Disconnecting peer %d: invalid authentication packets.", p_sender));
		multiplayer_peer->disconnect_peer(p_sender);
		return true;
	}
	{
		// Auth message.
		PackedByteArray pba;
		pba.resize(p_len - 2);
		if (pba.size()) {
			memcpy(pba.ptrw(), &p_packet[2], p_len - 2);
			// User callback
			const Variant sv = p_sender;
			const Variant pbav = pba;
			const Variant *argv[2] = { &sv, &pbav };
			Variant ret;
			Callable::CallError ce;
			auth_callback.callp(argv, 2, ret, ce);
			ERR_FAIL_COND_V_MSG(ce.error != Callable::CallError::CALL_OK, true, "Failed to call authentication callback");
		} else {
			// Remote complete notification.
			PendingPeer *pp = pending_peers.getptr(p_sender);
			if (pp) {
				pp->remote = true;
				if (pp->local) {
					return _admit_pending(p_sender);
				}
			}
		}
		return true; // Auth in progress.
	}
}

bool SceneMultiplayer::_admit_pending(int p_id) {
	LocalVector<PendingPacket> early = std::move(pending_peers[p_id].early);
	pending_peers.erase(p_id);
	_admit_peer(p_id);
	for (const PendingPacket &packet : early) {
		if (!connected_peers.has(p_id)) {
			break;
		}
		if (!_handle_packet(p_id, packet.data.ptr(), packet.data.size(), packet.channel, packet.mode)) {
			return false;
		}
	}
	_update_status();
	return last_connection_status == MultiplayerPeer::CONNECTION_CONNECTED;
}

Error SceneMultiplayer::_send_version(int p_to) {
	uint8_t buf[SYS_CMD_SIZE];
	buf[0] = NETWORK_COMMAND_SYS;
	buf[1] = SYS_COMMAND_VERSION;
	encode_uint32(PROTOCOL_VERSION, &buf[2]);
	multiplayer_peer->set_transfer_channel(0);
	multiplayer_peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	return _send(p_to, buf, sizeof(buf));
}

void SceneMultiplayer::_simulate_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode) {
	const bool reliable = p_mode == MultiplayerPeer::TRANSFER_MODE_RELIABLE;
	if (!reliable && simulated_packet_loss > 0 && simulated_rng.randf() < simulated_packet_loss) {
		return;
	}
	SimulatedPacket sp;
	sp.release_usec = OS::get_singleton()->get_ticks_usec() + uint64_t((simulated_latency + simulated_jitter * simulated_rng.randf()) * 1000000.0);
	if (p_mode != MultiplayerPeer::TRANSFER_MODE_UNRELIABLE) {
		// Ordered modes are delivered in order per sender and channel.
		const uint64_t key = (uint64_t(uint32_t(p_sender)) << 32) | (uint64_t(p_channel) << 1) | (reliable ? 1 : 0);
		uint64_t *last = simulated_ordered_release.getptr(key);
		if (last) {
			sp.release_usec = MAX(sp.release_usec, *last);
			*last = sp.release_usec;
		} else {
			simulated_ordered_release.insert(key, sp.release_usec);
		}
	}
	sp.sender = p_sender;
	sp.channel = p_channel;
	sp.mode = p_mode;
	sp.data.resize(p_len);
	if (p_len) {
		memcpy(sp.data.ptrw(), p_packet, p_len);
	}
	uint32_t pos = simulated_packets.size();
	while (pos > simulated_head && simulated_packets[pos - 1].release_usec > sp.release_usec) {
		pos--;
	}
	simulated_packets.insert(pos, std::move(sp));
}

void SceneMultiplayer::set_simulated_latency(double p_seconds) {
	ERR_FAIL_COND_MSG(Math::is_nan(p_seconds), "Simulated latency must be a number.");
	simulated_latency = CLAMP(p_seconds, 0.0, 60.0);
}

void SceneMultiplayer::set_simulated_jitter(double p_seconds) {
	ERR_FAIL_COND_MSG(Math::is_nan(p_seconds), "Simulated jitter must be a number.");
	simulated_jitter = CLAMP(p_seconds, 0.0, 60.0);
}

void SceneMultiplayer::set_simulated_packet_loss(float p_ratio) {
	ERR_FAIL_COND_MSG(Math::is_nan(p_ratio), "Simulated packet loss must be a number.");
	simulated_packet_loss = CLAMP(p_ratio, 0.0f, 1.0f);
}

void SceneMultiplayer::clear() {
	last_connection_status = MultiplayerPeer::CONNECTION_DISCONNECTED;
	pending_peers.clear();
	version_unsent.clear();
	connected_peers.clear();
	peer_clocks.clear();
	peer_stats.clear();
	stats_window_usec = 0;
	peer_view_nodes.clear();
	last_ping_usec = 0;
	clock_synced = false;
	clock_offset_usec = 0;
	clock_best_rtt_usec = 0;
	packet_cache.clear();
	replicator->on_reset();
	cache->clear();
	relay_buffer->clear();
	relay_budgets.clear();
	simulated_packets.clear();
	simulated_head = 0;
	simulated_ordered_release.clear();
	if (recording_id) {
		// The replay format holds a single connection, stop_recording() still returns it.
		recording = false;
	}
}

void SceneMultiplayer::set_root_path(const NodePath &p_path) {
	ERR_FAIL_COND_MSG(!p_path.is_absolute() && !p_path.is_empty(), "SceneMultiplayer root path must be absolute.");
	root_path = p_path;
}

NodePath SceneMultiplayer::get_root_path() const {
	return root_path;
}

void SceneMultiplayer::set_multiplayer_peer(const Ref<MultiplayerPeer> &p_peer) {
	if (p_peer == multiplayer_peer) {
		return; // Nothing to do
	}

	ERR_FAIL_COND_MSG(p_peer.is_valid() && p_peer->get_connection_status() == MultiplayerPeer::CONNECTION_DISCONNECTED,
			"Supplied MultiplayerPeer must be connecting or connected.");

	if (multiplayer_peer.is_valid()) {
		multiplayer_peer->disconnect("peer_connected", callable_mp(this, &SceneMultiplayer::_add_peer));
		multiplayer_peer->disconnect("peer_disconnected", callable_mp(this, &SceneMultiplayer::_del_peer));
		clear();
	}

	multiplayer_peer = p_peer;

	if (multiplayer_peer.is_valid()) {
		multiplayer_peer->connect("peer_connected", callable_mp(this, &SceneMultiplayer::_add_peer));
		multiplayer_peer->connect("peer_disconnected", callable_mp(this, &SceneMultiplayer::_del_peer));
	}
	_update_status();
}

Ref<MultiplayerPeer> SceneMultiplayer::get_multiplayer_peer() {
	return multiplayer_peer;
}

void SceneMultiplayer::_process_packet(int p_from, const uint8_t *p_packet, int p_packet_len) {
	ERR_FAIL_COND_MSG(root_path.is_empty(), "Multiplayer root was not initialized. If you are using custom multiplayer, remember to set the root path via SceneMultiplayer.set_root_path before using it.");
	ERR_FAIL_COND_MSG(p_packet_len < 1, "Invalid packet received. Size too small.");

	// Extract the `packet_type` from the LSB three bits:
	uint8_t packet_type = p_packet[0] & CMD_MASK;

	switch (packet_type) {
		case NETWORK_COMMAND_SIMPLIFY_PATH: {
			cache->process_simplify_path(p_from, p_packet, p_packet_len);
		} break;

		case NETWORK_COMMAND_CONFIRM_PATH: {
			cache->process_confirm_path(p_from, p_packet, p_packet_len);
		} break;

		case NETWORK_COMMAND_REMOTE_CALL: {
			rpc->process_rpc(p_from, p_packet, p_packet_len);
		} break;

		case NETWORK_COMMAND_RAW: {
			_process_raw(p_from, p_packet, p_packet_len);
		} break;
		case NETWORK_COMMAND_SPAWN: {
			replicator->on_spawn_receive(p_from, p_packet, p_packet_len);
		} break;
		case NETWORK_COMMAND_DESPAWN: {
			replicator->on_despawn_receive(p_from, p_packet, p_packet_len);
		} break;
		case NETWORK_COMMAND_SYNC: {
			replicator->on_sync_receive(p_from, p_packet, p_packet_len);
		} break;
		default: {
			ERR_FAIL_MSG("Invalid network command from " + itos(p_from));
		} break;
	}
}

SceneMultiplayer::TrafficType SceneMultiplayer::_get_traffic_type(const uint8_t *p_packet, int p_len) {
	if (p_len < 1) {
		return TRAFFIC_SYSTEM;
	}
	switch (p_packet[0] & CMD_MASK) {
		case NETWORK_COMMAND_REMOTE_CALL:
			return TRAFFIC_RPC;
		case NETWORK_COMMAND_SIMPLIFY_PATH:
		case NETWORK_COMMAND_CONFIRM_PATH:
			return TRAFFIC_PATH;
		case NETWORK_COMMAND_RAW:
			return TRAFFIC_RAW;
		case NETWORK_COMMAND_SPAWN:
		case NETWORK_COMMAND_DESPAWN:
			return TRAFFIC_SPAWN;
		case NETWORK_COMMAND_SYNC:
			return TRAFFIC_SYNC;
		default:
			return p_len > 1 && p_packet[1] == SYS_COMMAND_RELAY ? TRAFFIC_RELAY : TRAFFIC_SYSTEM;
	}
}

_FORCE_INLINE_ void SceneMultiplayer::_count_traffic(int p_peer, int p_dir, const uint8_t *p_packet, int p_len) {
	PeerStats *ps = peer_stats.getptr(p_peer);
	if (!ps) {
		return;
	}
	ps->bytes[p_dir][_get_traffic_type(p_packet, p_len)] += p_len;
	ps->packets[p_dir]++;
	ps->window_bytes[p_dir] += p_len;
	ps->window_packets[p_dir]++;
}

void SceneMultiplayer::_update_stats(uint64_t p_usec) {
	if (stats_window_usec == 0) {
		stats_window_usec = p_usec;
		return;
	}
	const uint64_t elapsed = p_usec - stats_window_usec;
	if (elapsed < 1000000) {
		return;
	}
	const double seconds = double(elapsed) / 1000000.0;
	for (KeyValue<int, PeerStats> &E : peer_stats) {
		PeerStats &ps = E.value;
		for (int d = 0; d < 2; d++) {
			ps.bytes_rate[d] = double(ps.window_bytes[d]) / seconds;
			ps.packets_rate[d] = double(ps.window_packets[d]) / seconds;
			ps.window_bytes[d] = 0;
			ps.window_packets[d] = 0;
		}
	}
	stats_window_usec = p_usec;
}

void SceneMultiplayer::_ping_outcome(PeerStats &r_stats, bool p_lost) {
	const double outcome = p_lost ? 1.0 : 0.0;
	r_stats.loss = r_stats.has_loss ? r_stats.loss + (outcome - r_stats.loss) / 16.0 : outcome;
	r_stats.has_loss = true;
}

Error SceneMultiplayer::_send(int p_to, const uint8_t *p_packet, int p_packet_len) {
#ifdef DEBUG_ENABLED
	_profile_bandwidth("out", p_packet_len);
#endif
	multiplayer_peer->set_target_peer(p_to);
	const Error err = multiplayer_peer->put_packet(p_packet, p_packet_len);
	if (err == OK) {
		_count_traffic(p_to, 1, p_packet, p_packet_len);
	}
	return err;
}

Error SceneMultiplayer::send_command(int p_to, const uint8_t *p_packet, int p_packet_len) {
	if (server_relay && get_unique_id() != 1 && p_to != 1 && multiplayer_peer->is_server_relay_supported()) {
		// Send relay packet.
		relay_buffer->seek(0);
		relay_buffer->put_u8(NETWORK_COMMAND_SYS);
		relay_buffer->put_u8(SYS_COMMAND_RELAY);
		relay_buffer->put_32(p_to); // Set the destination.
		relay_buffer->put_data(p_packet, p_packet_len);
		const Vector<uint8_t> data = relay_buffer->get_data_array();
		return _send(1, data.ptr(), relay_buffer->get_position());
	}
	if (p_to > 0) {
		ERR_FAIL_COND_V(!connected_peers.has(p_to), ERR_BUG);
		return _send(p_to, p_packet, p_packet_len);
	} else {
		for (const int &pid : connected_peers) {
			if (p_to && pid == -p_to) {
				continue;
			}
			_send(pid, p_packet, p_packet_len);
		}
		return OK;
	}
}

void SceneMultiplayer::_process_sys(int p_from, const uint8_t *p_packet, int p_packet_len, MultiplayerPeer::TransferMode p_mode, int p_channel) {
	ERR_FAIL_COND_MSG(p_packet_len < SYS_CMD_SIZE, "Invalid packet received. Size too small.");
	uint8_t sys_cmd_type = p_packet[1];
	int32_t peer = int32_t(decode_uint32(&p_packet[2]));
	switch (sys_cmd_type) {
		case SYS_COMMAND_ADD_PEER: {
			ERR_FAIL_COND(!server_relay || !multiplayer_peer->is_server_relay_supported() || get_unique_id() == 1 || p_from != 1);
			ERR_FAIL_COND_MSG(peer < 2 || peer == get_unique_id() || connected_peers.has(peer), vformat("Invalid relayed peer ID: %d.", peer));
			_admit_peer(peer); // Relayed peers are automatically accepted.
		} break;
		case SYS_COMMAND_DEL_PEER: {
			ERR_FAIL_COND(!server_relay || !multiplayer_peer->is_server_relay_supported() || get_unique_id() == 1 || p_from != 1);
			// Only other relayed clients can be removed this way, never the server or ourselves.
			ERR_FAIL_COND_MSG(peer < 2 || peer == get_unique_id(), vformat("Invalid relayed peer ID: %d.", peer));
			_del_peer(peer);
		} break;
		case SYS_COMMAND_RELAY: {
			ERR_FAIL_COND(!server_relay || !multiplayer_peer->is_server_relay_supported());
			ERR_FAIL_COND_MSG(peer == INT32_MIN, "Invalid relay target.");
			ERR_FAIL_COND(p_packet_len < SYS_CMD_SIZE + 1);
			const uint8_t *packet = p_packet + SYS_CMD_SIZE;
			int len = p_packet_len - SYS_CMD_SIZE;
			bool should_process = false;
			if (get_unique_id() == 1) { // I am the server.
				int fanout = 1;
				if (peer <= 0) {
					fanout = connected_peers.size() - 1 - ((peer < 0 && -peer != p_from && connected_peers.has(-peer)) ? 1 : 0);
				}
				if (!_consume_relay_budget(p_from, int64_t(len + SYS_CMD_SIZE + RELAY_PACKET_OVERHEAD) * MAX(fanout, 1))) {
					WARN_PRINT_ONCE("Relay bandwidth limit exceeded, dropping relayed packets.");
					return;
				}
				// The requested target might have disconnected while the packet was in transit.
				if (unlikely(peer > 0 && !connected_peers.has(peer))) {
					return;
				}
				const MultiplayerPeer::TransferMode prev_mode = multiplayer_peer->get_transfer_mode();
				const int prev_channel = multiplayer_peer->get_transfer_channel();
				// Send relay packet.
				relay_buffer->seek(0);
				relay_buffer->put_u8(NETWORK_COMMAND_SYS);
				relay_buffer->put_u8(SYS_COMMAND_RELAY);
				relay_buffer->put_32(p_from); // Set the source.
				relay_buffer->put_data(packet, len);
				const Vector<uint8_t> data = relay_buffer->get_data_array();
				multiplayer_peer->set_transfer_mode(p_mode);
				multiplayer_peer->set_transfer_channel(p_channel);
				if (peer > 0) {
					// Single destination.
					_send(peer, data.ptr(), relay_buffer->get_position());
					multiplayer_peer->set_transfer_mode(prev_mode);
					multiplayer_peer->set_transfer_channel(prev_channel);
				} else {
					// Multiple destinations.
					for (const int &P : connected_peers) {
						// Not to sender, nor excluded.
						if (P == p_from || P == -peer) {
							continue;
						}
						_send(P, data.ptr(), relay_buffer->get_position());
					}
					multiplayer_peer->set_transfer_mode(prev_mode);
					multiplayer_peer->set_transfer_channel(prev_channel);
					if (peer != -1) {
						// The server is one of the targets, process the packet with sender as source.
						should_process = true;
						peer = p_from;
					}
				}
			} else {
				ERR_FAIL_COND(p_from != 1); // Bug.
				ERR_FAIL_COND_MSG(!connected_peers.has(peer), vformat("Relayed packet from unknown peer %d.", peer));
				should_process = true;
			}
			if (should_process) {
				remote_sender_id = peer;
				_process_packet(peer, packet, len);
				remote_sender_id = 0;
			}
		} break;
		case SYS_COMMAND_PING: {
			ERR_FAIL_COND(p_packet_len < SYS_CMD_SIZE + 8);
			uint8_t buf[SYS_CMD_SIZE + 16];
			buf[0] = NETWORK_COMMAND_SYS;
			buf[1] = SYS_COMMAND_PONG;
			encode_uint32(0, &buf[2]);
			memcpy(&buf[SYS_CMD_SIZE], &p_packet[SYS_CMD_SIZE], 8);
			encode_uint64(OS::get_singleton()->get_ticks_usec(), &buf[SYS_CMD_SIZE + 8]);
			multiplayer_peer->set_transfer_channel(0);
			multiplayer_peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_UNRELIABLE);
			_send(p_from, buf, sizeof(buf));
		} break;
		case SYS_COMMAND_PONG: {
			ERR_FAIL_COND(p_packet_len < SYS_CMD_SIZE + 16);
			_on_pong(p_from, decode_uint64(&p_packet[SYS_CMD_SIZE]), decode_uint64(&p_packet[SYS_CMD_SIZE + 8]));
		} break;
		default: {
			ERR_FAIL();
		}
	}
}

void SceneMultiplayer::_send_pings(uint64_t p_usec) {
	for (KeyValue<int, PeerStats> &E : peer_stats) {
		PeerStats &ps = E.value;
		const PeerClock *pc = peer_clocks.getptr(E.key);
		const uint64_t timeout = 250000 + (pc && pc->has_rtt ? uint64_t(4.0 * pc->rtt_usec) : 0);
		uint32_t expired = 0;
		while (expired < ps.pings.size() && (p_usec - ps.pings[expired] > timeout || ps.pings.size() - expired >= MAX_OUTSTANDING_PINGS)) {
			_ping_outcome(ps, true);
			if (ps.expired_pings.size() >= MAX_OUTSTANDING_PINGS) {
				ps.expired_pings.remove_at(0);
			}
			ps.expired_pings.push_back(ps.pings[expired]);
			expired++;
		}
		if (expired) {
			for (uint32_t i = expired; i < ps.pings.size(); i++) {
				ps.pings[i - expired] = ps.pings[i];
			}
			ps.pings.resize(ps.pings.size() - expired);
		}
	}
	uint8_t buf[SYS_CMD_SIZE + 8];
	buf[0] = NETWORK_COMMAND_SYS;
	buf[1] = SYS_COMMAND_PING;
	encode_uint32(0, &buf[2]);
	encode_uint64(p_usec, &buf[SYS_CMD_SIZE]);
	multiplayer_peer->set_transfer_channel(0);
	multiplayer_peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_UNRELIABLE);
	if (get_unique_id() == 1) {
		for (const int &P : connected_peers) {
			_send_ping(P, buf, sizeof(buf), p_usec);
		}
	} else if (connected_peers.has(1)) {
		_send_ping(1, buf, sizeof(buf), p_usec);
	}
}

void SceneMultiplayer::_send_ping(int p_to, const uint8_t *p_packet, int p_len, uint64_t p_usec) {
	if (_send(p_to, p_packet, p_len) != OK) {
		return;
	}
	PeerStats *ps = peer_stats.getptr(p_to);
	if (ps) {
		ps->pings.push_back(p_usec);
	}
}

void SceneMultiplayer::_on_pong(int p_from, uint64_t p_sent_usec, uint64_t p_remote_usec) {
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	ERR_FAIL_COND(p_sent_usec > now || now - p_sent_usec > 60000000);
	PeerStats *ps = peer_stats.getptr(p_from);
	if (!ps) {
		return;
	}
	// Only answers to our own pings count, so a peer can't forge its round trip time.
	const int64_t idx = ps->pings.find(p_sent_usec);
	if (idx >= 0) {
		ps->pings.remove_at(idx);
		_ping_outcome(*ps, false);
	} else {
		const int64_t late = ps->expired_pings.find(p_sent_usec);
		if (late < 0) {
			return;
		}
		ps->expired_pings.remove_at(late);
	}
	const double rtt = double(now - p_sent_usec);
	PeerClock &pc = peer_clocks[p_from];
	if (!pc.has_rtt) {
		pc.rtt_usec = rtt;
		pc.rtt_var_usec = rtt / 2;
		pc.has_rtt = true;
	} else {
		pc.rtt_var_usec += (Math::abs(rtt - pc.rtt_usec) - pc.rtt_var_usec) * 0.25;
		pc.rtt_usec += (rtt - pc.rtt_usec) * 0.125;
	}

	if (p_from != 1 || get_unique_id() == 1) {
		return;
	}
	const double sample = double(p_remote_usec) + rtt / 2 - double(now);
	if (!clock_synced) {
		clock_offset_usec = sample;
		clock_best_rtt_usec = rtt;
		clock_synced = true;
		return;
	}
	clock_best_rtt_usec = MIN(clock_best_rtt_usec * 1.05, MAX(clock_best_rtt_usec, rtt));
	if (rtt <= clock_best_rtt_usec * 1.25 + 1000) {
		clock_best_rtt_usec = MIN(clock_best_rtt_usec, rtt);
		clock_offset_usec += (sample - clock_offset_usec) * 0.25;
	}
}

void SceneMultiplayer::set_peer_view_node(int p_peer, Node *p_node) {
	if (p_node) {
		peer_view_nodes[p_peer] = p_node->get_instance_id();
	} else {
		peer_view_nodes.erase(p_peer);
	}
	replicator->mark_relevancy_dirty();
}

Node *SceneMultiplayer::get_peer_view_node(int p_peer) const {
	const ObjectID *id = peer_view_nodes.getptr(p_peer);
	return id ? ObjectDB::get_instance<Node>(*id) : nullptr;
}

void SceneMultiplayer::set_ping_interval(double p_interval) {
	ERR_FAIL_COND_MSG(!(p_interval >= 0) || !Math::is_finite(p_interval), "Ping interval must be a finite value greater or equal to 0 (where 0 disables pings).");
	ping_interval_usec = uint64_t(MIN(p_interval, 3600.0) * 1000000.0);
}

double SceneMultiplayer::get_ping_interval() const {
	return double(ping_interval_usec) / 1000000.0;
}

double SceneMultiplayer::get_peer_rtt(int p_peer) const {
	const PeerClock *pc = peer_clocks.getptr(p_peer);
	return pc && pc->has_rtt ? pc->rtt_usec / 1000000.0 : -1.0;
}

double SceneMultiplayer::get_peer_rtt_jitter(int p_peer) const {
	const PeerClock *pc = peer_clocks.getptr(p_peer);
	return pc && pc->has_rtt ? pc->rtt_var_usec / 1000000.0 : -1.0;
}

static void _append_varint(LocalVector<uint8_t> &r_data, uint64_t p_value) {
	do {
		uint8_t b = p_value & 0x7F;
		p_value >>= 7;
		r_data.push_back(p_value ? (b | 0x80) : b);
	} while (p_value);
}

void SceneMultiplayer::_record_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode) {
	if (p_len < 1) {
		return;
	}
	if ((p_packet[0] & CMD_MASK) == NETWORK_COMMAND_SYS && p_len > 1 && (p_packet[1] == SYS_COMMAND_PING || p_packet[1] == SYS_COMMAND_PONG || p_packet[1] == SYS_COMMAND_AUTH)) {
		return;
	}
	if (recording_id == 0) {
		if (multiplayer_peer->is_server()) {
			recording = false;
			ERR_FAIL_MSG("Only clients can record replays. Record on a client, for example a headless spectator.");
		}
		recording_id = multiplayer_peer->get_unique_id();
	}
	if (p_sender != MultiplayerPeer::TARGET_PEER_SERVER) {
		// Replays only have the server as a peer, so packets of other peers would be lost.
		recording = false;
		recording_id = 0;
		recording_data.clear();
		ERR_FAIL_MSG("Replays can't be recorded in a mesh, packets must come from the server.");
	}
	const uint64_t now = OS::get_singleton()->get_ticks_usec() - recording_start_usec;
	_append_varint(recording_data, now - recording_last_usec);
	recording_last_usec = now;
	const uint32_t at = recording_data.size();
	recording_data.resize(at + 6);
	encode_uint32(uint32_t(p_sender), &recording_data[at]);
	recording_data[at + 4] = uint8_t(p_channel);
	recording_data[at + 5] = uint8_t(p_mode);
	_append_varint(recording_data, uint64_t(p_len));
	const uint32_t body = recording_data.size();
	recording_data.resize(body + p_len);
	memcpy(&recording_data[body], p_packet, p_len);
}

Error SceneMultiplayer::start_recording() {
	ERR_FAIL_COND_V_MSG(recording, ERR_ALREADY_IN_USE, "Already recording.");
	ERR_FAIL_COND_V_MSG(is_replaying(), ERR_UNAVAILABLE, "Cannot record while playing a replay.");
	ERR_FAIL_COND_V_MSG(!connected_peers.is_empty() || !pending_peers.is_empty(), ERR_ALREADY_IN_USE, "Start recording before connecting, so the replay contains the initial state.");
	recording = true;
	recording_id = 0;
	recording_start_usec = OS::get_singleton()->get_ticks_usec();
	recording_last_usec = 0;
	recording_data.clear();
	return OK;
}

PackedByteArray SceneMultiplayer::stop_recording() {
	PackedByteArray out;
	ERR_FAIL_COND_V_MSG(!recording && recording_data.is_empty(), out, "Not recording.");
	recording = false;
	if (recording_id == 0) {
		recording_data.clear();
		ERR_FAIL_V_MSG(out, "Nothing was recorded.");
	}
	out.resize(9 + recording_data.size());
	uint8_t *w = out.ptrw();
	encode_uint32(MultiplayerReplayPeer::FORMAT_MAGIC, w);
	w[4] = MultiplayerReplayPeer::FORMAT_VERSION;
	encode_uint32(uint32_t(recording_id), &w[5]);
	memcpy(&w[9], recording_data.ptr(), recording_data.size());
	recording_data.clear();
	recording_id = 0;
	return out;
}

void SceneMultiplayer::_restart_replay() {
	const Ref<MultiplayerPeer> restarted = multiplayer_peer;
	// Leave the tree now, so the nodes can be spawned again in this poll.
	replicator->detach_remote_nodes();
	LocalVector<int> peers;
	for (const int &P : connected_peers) {
		peers.push_back(P);
	}
	for (int P : peers) {
		_del_peer(P);
	}
	if (multiplayer_peer != restarted) {
		return; // Replaced by a signal handler, which already reset everything.
	}
	clear();
	_update_status();
}

bool SceneMultiplayer::is_replaying() const {
	return Object::cast_to<MultiplayerReplayPeer>(multiplayer_peer.ptr()) != nullptr;
}

uint64_t SceneMultiplayer::get_sync_clock_usec() const {
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	const MultiplayerReplayPeer *replay = Object::cast_to<MultiplayerReplayPeer>(multiplayer_peer.ptr());
	return replay ? replay->get_clock_usec(now) : now;
}

Dictionary SceneMultiplayer::get_peer_stats(int p_peer) const {
	Dictionary ret;
	const PeerStats *ps = peer_stats.getptr(p_peer);
	if (!ps) {
		return ret;
	}
	static const char *type_names[TRAFFIC_MAX] = { "system", "relay", "rpc", "sync", "spawn", "path", "raw" };
	uint64_t totals[2] = {};
	Dictionary by_type[2];
	for (int d = 0; d < 2; d++) {
		for (int t = 0; t < TRAFFIC_MAX; t++) {
			totals[d] += ps->bytes[d][t];
			by_type[d][type_names[t]] = ps->bytes[d][t];
		}
	}
	ret["rtt"] = get_peer_rtt(p_peer);
	ret["rtt_jitter"] = get_peer_rtt_jitter(p_peer);
	ret["packet_loss"] = ps->has_loss ? ps->loss : -1.0;
	ret["bytes_received"] = totals[0];
	ret["bytes_sent"] = totals[1];
	ret["packets_received"] = ps->packets[0];
	ret["packets_sent"] = ps->packets[1];
	ret["bytes_received_per_second"] = ps->bytes_rate[0];
	ret["bytes_sent_per_second"] = ps->bytes_rate[1];
	ret["packets_received_per_second"] = ps->packets_rate[0];
	ret["packets_sent_per_second"] = ps->packets_rate[1];
	ret["bytes_received_by_type"] = by_type[0];
	ret["bytes_sent_by_type"] = by_type[1];
	return ret;
}

double SceneMultiplayer::get_network_time() const {
	const double local = double(OS::get_singleton()->get_ticks_usec());
	if (multiplayer_peer.is_valid() && multiplayer_peer->get_unique_id() != 1 && clock_synced) {
		return (local + clock_offset_usec) / 1000000.0;
	}
	return local / 1000000.0;
}

bool SceneMultiplayer::is_network_time_synced() const {
	return clock_synced || (multiplayer_peer.is_valid() && multiplayer_peer->get_unique_id() == 1);
}

void SceneMultiplayer::_add_peer(int p_id) {
	if (is_replaying()) {
		_admit_peer(p_id);
		return;
	}
	const bool auth = auth_callback.is_valid();
	if (auth && int(pending_peers.size()) >= max_auth_pending) {
		print_verbose(vformat("Disconnecting peer %d: too many peers authenticating.", p_id));
		multiplayer_peer->disconnect_peer(p_id);
		return;
	}
	PendingPeer &pending = pending_peers[p_id];
	pending = PendingPeer();
	pending.auth = auth;
	pending.time = OS::get_singleton()->get_ticks_msec();
	if (_send_version(p_id) != OK) {
		version_unsent.insert(p_id);
	}
	if (auth) {
		emit_signal(SNAME("peer_authenticating"), p_id);
	}
}

void SceneMultiplayer::_admit_peer(int p_id) {
	peer_stats.insert(p_id, PeerStats());
	if (server_relay && get_unique_id() == 1 && multiplayer_peer->is_server_relay_supported()) {
		// Notify others of connection, and send connected peers to newly connected one.
		uint8_t buf[SYS_CMD_SIZE];
		buf[0] = NETWORK_COMMAND_SYS;
		buf[1] = SYS_COMMAND_ADD_PEER;
		multiplayer_peer->set_transfer_channel(0);
		multiplayer_peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
		for (const int &P : connected_peers) {
			// Send new peer to already connected.
			encode_uint32(p_id, &buf[2]);
			_send(P, buf, sizeof(buf));
			// Send already connected to new peer.
			encode_uint32(P, &buf[2]);
			_send(p_id, buf, sizeof(buf));
		}
	}

	connected_peers.insert(p_id);
	cache->on_peer_change(p_id, true);
	replicator->on_peer_change(p_id, true);
	if (p_id == 1) {
		emit_signal(SNAME("connected_to_server"));
	}
	emit_signal(SNAME("peer_connected"), p_id);
}

void SceneMultiplayer::_del_peer(int p_id) {
	version_unsent.erase(p_id);
	if (pending_peers.has(p_id)) {
		const bool auth = pending_peers[p_id].auth;
		pending_peers.erase(p_id);
		if (auth) {
			emit_signal(SNAME("peer_authentication_failed"), p_id);
		}
		return;
	} else if (!connected_peers.has(p_id)) {
		return;
	}

	if (server_relay && get_unique_id() == 1 && multiplayer_peer->is_server_relay_supported()) {
		// Notify others of disconnection.
		uint8_t buf[SYS_CMD_SIZE];
		buf[0] = NETWORK_COMMAND_SYS;
		buf[1] = SYS_COMMAND_DEL_PEER;
		multiplayer_peer->set_transfer_channel(0);
		multiplayer_peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
		encode_uint32(p_id, &buf[2]);
		for (const int &P : connected_peers) {
			if (P == p_id) {
				continue;
			}
			_send(P, buf, sizeof(buf));
		}
	}

	replicator->on_peer_change(p_id, false);
	cache->on_peer_change(p_id, false);
	connected_peers.erase(p_id);
	relay_budgets.erase(p_id);
	uint32_t kept = simulated_head;
	for (uint32_t i = simulated_head; i < simulated_packets.size(); i++) {
		if (simulated_packets[i].sender != p_id) {
			if (kept != i) {
				simulated_packets[kept] = std::move(simulated_packets[i]);
			}
			kept++;
		}
	}
	simulated_packets.resize(kept);
	for (HashMap<uint64_t, uint64_t>::Iterator I = simulated_ordered_release.begin(); I;) {
		const uint64_t key = I->key;
		++I;
		if (int(key >> 32) == p_id) {
			simulated_ordered_release.erase(key);
		}
	}
	peer_clocks.erase(p_id);
	peer_stats.erase(p_id);
	peer_view_nodes.erase(p_id);
	if (p_id == MultiplayerPeer::TARGET_PEER_SERVER && recording_id) {
		recording = false;
	}
	emit_signal(SNAME("peer_disconnected"), p_id);
}

void SceneMultiplayer::disconnect_peer(int p_id) {
	ERR_FAIL_COND(multiplayer_peer.is_null() || multiplayer_peer->get_connection_status() != MultiplayerPeer::CONNECTION_CONNECTED);
	// Block signals to avoid emitting peer_disconnected.
	bool blocking = is_blocking_signals();
	set_block_signals(true);
	_del_peer(p_id);
	set_block_signals(blocking);
	multiplayer_peer->disconnect_peer(p_id);
}

Error SceneMultiplayer::send_bytes(Vector<uint8_t> p_data, int p_to, MultiplayerPeer::TransferMode p_mode, int p_channel) {
	ERR_FAIL_COND_V_MSG(p_data.is_empty(), ERR_INVALID_DATA, "Trying to send an empty raw packet.");
	ERR_FAIL_COND_V_MSG(multiplayer_peer.is_null(), ERR_UNCONFIGURED, "Trying to send a raw packet while no multiplayer peer is active.");
	ERR_FAIL_COND_V_MSG(multiplayer_peer->get_connection_status() != MultiplayerPeer::CONNECTION_CONNECTED, ERR_UNCONFIGURED, "Trying to send a raw packet via a multiplayer peer which is not connected.");

	if (packet_cache.size() < p_data.size() + 1) {
		packet_cache.resize(p_data.size() + 1);
	}

	const uint8_t *r = p_data.ptr();
	packet_cache.write[0] = NETWORK_COMMAND_RAW;
	memcpy(&packet_cache.write[1], &r[0], p_data.size());

	multiplayer_peer->set_transfer_channel(p_channel);
	multiplayer_peer->set_transfer_mode(p_mode);
	return send_command(p_to, packet_cache.ptr(), p_data.size() + 1);
}

Error SceneMultiplayer::send_auth(int p_to, Vector<uint8_t> p_data) {
	ERR_FAIL_COND_V(multiplayer_peer.is_null() || multiplayer_peer->get_connection_status() != MultiplayerPeer::CONNECTION_CONNECTED, ERR_UNCONFIGURED);
	ERR_FAIL_COND_V(!pending_peers.has(p_to), ERR_INVALID_PARAMETER);
	ERR_FAIL_COND_V(p_data.is_empty(), ERR_INVALID_PARAMETER);
	ERR_FAIL_COND_V_MSG(pending_peers[p_to].local, ERR_FILE_CANT_WRITE, "The authentication session was previously marked as completed, no more authentication data can be sent.");
	ERR_FAIL_COND_V_MSG(pending_peers[p_to].remote, ERR_FILE_CANT_WRITE, "The remote peer notified that the authentication session was completed, no more authentication data can be sent.");

	if (packet_cache.size() < p_data.size() + 2) {
		packet_cache.resize(p_data.size() + 2);
	}

	packet_cache.write[0] = NETWORK_COMMAND_SYS;
	packet_cache.write[1] = SYS_COMMAND_AUTH;
	memcpy(&packet_cache.write[2], p_data.ptr(), p_data.size());

	multiplayer_peer->set_transfer_channel(0);
	multiplayer_peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	return _send(p_to, packet_cache.ptr(), p_data.size() + 2);
}

Error SceneMultiplayer::complete_auth(int p_peer) {
	ERR_FAIL_COND_V(multiplayer_peer.is_null() || multiplayer_peer->get_connection_status() != MultiplayerPeer::CONNECTION_CONNECTED, ERR_UNCONFIGURED);
	ERR_FAIL_COND_V(!pending_peers.has(p_peer), ERR_INVALID_PARAMETER);
	ERR_FAIL_COND_V_MSG(pending_peers[p_peer].local, ERR_FILE_CANT_WRITE, "The authentication session was already marked as completed.");
	pending_peers[p_peer].local = true;

	// Notify the remote peer that the authentication has completed.
	uint8_t buf[2] = { NETWORK_COMMAND_SYS, SYS_COMMAND_AUTH };
	multiplayer_peer->set_transfer_channel(0);
	multiplayer_peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	Error err = _send(p_peer, buf, 2);

	// The remote peer already reported the authentication as completed, so admit the peer.
	// May generate new packets, so it must happen after sending confirmation.
	if (pending_peers[p_peer].remote && pending_peers[p_peer].version) {
		_admit_pending(p_peer);
	}
	return err;
}

void SceneMultiplayer::set_auth_callback(Callable p_callback) {
	auth_callback = p_callback;
}

Callable SceneMultiplayer::get_auth_callback() const {
	return auth_callback;
}

void SceneMultiplayer::set_auth_timeout(double p_timeout) {
	ERR_FAIL_COND_MSG(!(p_timeout >= 0) || !Math::is_finite(p_timeout), "Timeout must be a finite value greater or equal to 0 (where 0 means no timeout)");
	auth_timeout = uint64_t(MIN(p_timeout, 86400.0) * 1000);
}

void SceneMultiplayer::set_max_auth_pending(int p_count) {
	ERR_FAIL_COND_MSG(p_count < 1, "Maximum authenticating peers must be at least 1.");
	max_auth_pending = p_count;
}

double SceneMultiplayer::get_auth_timeout() const {
	return double(auth_timeout) / 1000.0;
}

void SceneMultiplayer::_process_raw(int p_from, const uint8_t *p_packet, int p_packet_len) {
	ERR_FAIL_COND_MSG(p_packet_len < 2, "Invalid packet received. Size too small.");

	Vector<uint8_t> out;
	int len = p_packet_len - 1;
	out.resize(len);
	{
		uint8_t *w = out.ptrw();
		memcpy(&w[0], &p_packet[1], len);
	}
	emit_signal(SNAME("peer_packet"), p_from, out);
}

int SceneMultiplayer::get_unique_id() {
	ERR_FAIL_COND_V_MSG(multiplayer_peer.is_null(), 0, "No multiplayer peer is assigned. Unable to get unique ID.");
	if (multiplayer_peer->get_connection_status() == MultiplayerPeer::CONNECTION_DISCONNECTED) {
		return 0;
	}
	return multiplayer_peer->get_unique_id();
}

void SceneMultiplayer::set_refuse_new_connections(bool p_refuse) {
	ERR_FAIL_COND_MSG(multiplayer_peer.is_null(), "No multiplayer peer is assigned. Unable to set 'refuse_new_connections'.");
	multiplayer_peer->set_refuse_new_connections(p_refuse);
}

bool SceneMultiplayer::is_refusing_new_connections() const {
	ERR_FAIL_COND_V_MSG(multiplayer_peer.is_null(), false, "No multiplayer peer is assigned. Unable to get 'refuse_new_connections'.");
	return multiplayer_peer->is_refusing_new_connections();
}

Vector<int> SceneMultiplayer::get_peer_ids() {
	ERR_FAIL_COND_V_MSG(multiplayer_peer.is_null(), Vector<int>(), "No multiplayer peer is assigned. Assume no peers are connected.");

	Vector<int> ret;
	for (const int &E : connected_peers) {
		ret.push_back(E);
	}

	return ret;
}

Vector<int> SceneMultiplayer::get_authenticating_peer_ids() {
	Vector<int> out;
	for (const KeyValue<int, PendingPeer> &E : pending_peers) {
		if (E.value.auth) {
			out.push_back(E.key);
		}
	}
	return out;
}

void SceneMultiplayer::set_allow_object_decoding(bool p_enable) {
	allow_object_decoding = p_enable;
}

bool SceneMultiplayer::is_object_decoding_allowed() const {
	return allow_object_decoding;
}

String SceneMultiplayer::get_rpc_md5(const Object *p_obj) {
	return rpc->get_rpc_md5(p_obj);
}

Error SceneMultiplayer::rpcp(Object *p_obj, int p_peer_id, const StringName &p_method, const Variant **p_arg, int p_argcount) {
	return rpc->rpcp(p_obj, p_peer_id, p_method, p_arg, p_argcount);
}

Error SceneMultiplayer::object_configuration_add(Object *p_obj, Variant p_config) {
	if (p_obj == nullptr && p_config.get_type() == Variant::NODE_PATH) {
		set_root_path(p_config);
		return OK;
	}
	MultiplayerSpawner *spawner = Object::cast_to<MultiplayerSpawner>(p_config.get_validated_object());
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(p_config.get_validated_object());
	if (spawner) {
		return replicator->on_spawn(p_obj, p_config);
	} else if (sync) {
		return replicator->on_replication_start(p_obj, p_config);
	}
	return ERR_INVALID_PARAMETER;
}

Error SceneMultiplayer::object_configuration_remove(Object *p_obj, Variant p_config) {
	if (p_obj == nullptr && p_config.get_type() == Variant::NODE_PATH) {
		ERR_FAIL_COND_V(root_path != p_config.operator NodePath(), ERR_INVALID_PARAMETER);
		set_root_path(NodePath());
		return OK;
	}
	MultiplayerSpawner *spawner = Object::cast_to<MultiplayerSpawner>(p_config.get_validated_object());
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(p_config.get_validated_object());
	if (spawner) {
		return replicator->on_despawn(p_obj, p_config);
	}
	if (sync) {
		return replicator->on_replication_stop(p_obj, p_config);
	}
	return ERR_INVALID_PARAMETER;
}

void SceneMultiplayer::set_server_relay_enabled(bool p_enabled) {
	server_relay = p_enabled;
}

bool SceneMultiplayer::is_server_relay_enabled() const {
	return server_relay;
}

void SceneMultiplayer::set_relay_bandwidth_limit(int p_bytes_per_second) {
	ERR_FAIL_COND(p_bytes_per_second < 0);
	relay_bandwidth_limit = p_bytes_per_second;
	relay_budgets.clear();
}

int SceneMultiplayer::get_relay_bandwidth_limit() const {
	return relay_bandwidth_limit;
}

bool SceneMultiplayer::_consume_relay_budget(int p_from, int64_t p_bytes) {
	if (relay_bandwidth_limit <= 0) {
		return true;
	}
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	RelayBudget *budget = relay_budgets.getptr(p_from);
	if (!budget) {
		budget = &relay_budgets.insert(p_from, RelayBudget{ double(relay_bandwidth_limit), now })->value;
	}
	budget->tokens = MIN(double(relay_bandwidth_limit), budget->tokens + double(relay_bandwidth_limit) * double(now - budget->last_usec) / 1000000.0);
	budget->last_usec = now;
	if (budget->tokens <= 0) {
		return false;
	}
	budget->tokens -= p_bytes;
	return true;
}

void SceneMultiplayer::set_max_sync_packet_size(int p_size) {
	replicator->set_max_sync_packet_size(p_size);
}

int SceneMultiplayer::get_max_sync_packet_size() const {
	return replicator->get_max_sync_packet_size();
}

void SceneMultiplayer::set_sync_bandwidth_limit(int p_bytes_per_second) {
	replicator->set_sync_bandwidth_limit(p_bytes_per_second);
}

int SceneMultiplayer::get_sync_bandwidth_limit() const {
	return replicator->get_sync_bandwidth_limit();
}

void SceneMultiplayer::set_sync_delta_compression(bool p_enabled) {
	replicator->set_sync_delta_compression(p_enabled);
}

bool SceneMultiplayer::is_sync_delta_compression_enabled() const {
	return replicator->is_sync_delta_compression_enabled();
}

void SceneMultiplayer::set_lag_compensation_window(double p_seconds) {
	replicator->set_lag_compensation_window(p_seconds);
}

double SceneMultiplayer::get_lag_compensation_window() const {
	return replicator->get_lag_compensation_window();
}

int SceneMultiplayer::rewind(double p_time, const Array &p_exclude) {
	HashSet<ObjectID> exclude;
	for (const Variant &v : p_exclude) {
		const Object *obj = v.get_validated_object();
		if (obj) {
			exclude.insert(obj->get_instance_id());
		}
	}
	return replicator->rewind(p_time, exclude);
}

void SceneMultiplayer::restore() {
	replicator->restore();
}

Variant SceneMultiplayer::rewind_call(double p_time, const Callable &p_callable, const Array &p_exclude) {
	ERR_FAIL_COND_V_MSG(!p_callable.is_valid(), Variant(), "rewind_call() needs a valid callable.");
	ERR_FAIL_COND_V_MSG(replicator->has_rewound(), Variant(), "rewind_call() can't be used while synchronizers are rewound. Call restore() first.");
	rewind(p_time, p_exclude);
	Variant ret;
	Callable::CallError ce;
	p_callable.callp(nullptr, 0, ret, ce);
	restore();
	ERR_FAIL_COND_V_MSG(ce.error != Callable::CallError::CALL_OK, Variant(), "Error calling the rewind_call() callable: " + Variant::get_callable_error_text(p_callable, nullptr, 0, ce) + ".");
	return ret;
}

void SceneMultiplayer::notify_input_submitted(MultiplayerSynchronizer *p_sync) {
	replicator->notify_input_submitted(p_sync);
}

void SceneMultiplayer::set_max_delta_packet_size(int p_size) {
	replicator->set_max_delta_packet_size(p_size);
}

int SceneMultiplayer::get_max_delta_packet_size() const {
	return replicator->get_max_delta_packet_size();
}

void SceneMultiplayer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("set_root_path", "path"), &SceneMultiplayer::set_root_path);
	ClassDB::bind_method(D_METHOD("get_root_path"), &SceneMultiplayer::get_root_path);
	ClassDB::bind_method(D_METHOD("clear"), &SceneMultiplayer::clear);

	ClassDB::bind_method(D_METHOD("disconnect_peer", "id"), &SceneMultiplayer::disconnect_peer);

	ClassDB::bind_method(D_METHOD("get_authenticating_peers"), &SceneMultiplayer::get_authenticating_peer_ids);
	ClassDB::bind_method(D_METHOD("send_auth", "id", "data"), &SceneMultiplayer::send_auth);
	ClassDB::bind_method(D_METHOD("complete_auth", "id"), &SceneMultiplayer::complete_auth);

	ClassDB::bind_method(D_METHOD("set_auth_callback", "callback"), &SceneMultiplayer::set_auth_callback);
	ClassDB::bind_method(D_METHOD("get_auth_callback"), &SceneMultiplayer::get_auth_callback);
	ClassDB::bind_method(D_METHOD("set_auth_timeout", "timeout"), &SceneMultiplayer::set_auth_timeout);
	ClassDB::bind_method(D_METHOD("get_auth_timeout"), &SceneMultiplayer::get_auth_timeout);
	ClassDB::bind_method(D_METHOD("set_max_auth_pending", "count"), &SceneMultiplayer::set_max_auth_pending);
	ClassDB::bind_method(D_METHOD("get_max_auth_pending"), &SceneMultiplayer::get_max_auth_pending);

	ClassDB::bind_method(D_METHOD("set_refuse_new_connections", "refuse"), &SceneMultiplayer::set_refuse_new_connections);
	ClassDB::bind_method(D_METHOD("is_refusing_new_connections"), &SceneMultiplayer::is_refusing_new_connections);
	ClassDB::bind_method(D_METHOD("set_allow_object_decoding", "enable"), &SceneMultiplayer::set_allow_object_decoding);
	ClassDB::bind_method(D_METHOD("is_object_decoding_allowed"), &SceneMultiplayer::is_object_decoding_allowed);
	ClassDB::bind_method(D_METHOD("set_server_relay_enabled", "enabled"), &SceneMultiplayer::set_server_relay_enabled);
	ClassDB::bind_method(D_METHOD("is_server_relay_enabled"), &SceneMultiplayer::is_server_relay_enabled);
	ClassDB::bind_method(D_METHOD("set_relay_bandwidth_limit", "bytes_per_second"), &SceneMultiplayer::set_relay_bandwidth_limit);
	ClassDB::bind_method(D_METHOD("get_relay_bandwidth_limit"), &SceneMultiplayer::get_relay_bandwidth_limit);
	ClassDB::bind_method(D_METHOD("set_simulated_latency", "seconds"), &SceneMultiplayer::set_simulated_latency);
	ClassDB::bind_method(D_METHOD("get_simulated_latency"), &SceneMultiplayer::get_simulated_latency);
	ClassDB::bind_method(D_METHOD("set_simulated_jitter", "seconds"), &SceneMultiplayer::set_simulated_jitter);
	ClassDB::bind_method(D_METHOD("get_simulated_jitter"), &SceneMultiplayer::get_simulated_jitter);
	ClassDB::bind_method(D_METHOD("set_simulated_packet_loss", "ratio"), &SceneMultiplayer::set_simulated_packet_loss);
	ClassDB::bind_method(D_METHOD("get_simulated_packet_loss"), &SceneMultiplayer::get_simulated_packet_loss);
	ClassDB::bind_method(D_METHOD("send_bytes", "bytes", "id", "mode", "channel"), &SceneMultiplayer::send_bytes, DEFVAL(MultiplayerPeer::TARGET_PEER_BROADCAST), DEFVAL(MultiplayerPeer::TRANSFER_MODE_RELIABLE), DEFVAL(0));

	ClassDB::bind_method(D_METHOD("get_max_sync_packet_size"), &SceneMultiplayer::get_max_sync_packet_size);
	ClassDB::bind_method(D_METHOD("set_max_sync_packet_size", "size"), &SceneMultiplayer::set_max_sync_packet_size);
	ClassDB::bind_method(D_METHOD("get_sync_bandwidth_limit"), &SceneMultiplayer::get_sync_bandwidth_limit);
	ClassDB::bind_method(D_METHOD("set_sync_bandwidth_limit", "bytes_per_second"), &SceneMultiplayer::set_sync_bandwidth_limit);
	ClassDB::bind_method(D_METHOD("set_sync_delta_compression", "enabled"), &SceneMultiplayer::set_sync_delta_compression);
	ClassDB::bind_method(D_METHOD("is_sync_delta_compression_enabled"), &SceneMultiplayer::is_sync_delta_compression_enabled);
	ClassDB::bind_method(D_METHOD("set_lag_compensation_window", "seconds"), &SceneMultiplayer::set_lag_compensation_window);
	ClassDB::bind_method(D_METHOD("get_lag_compensation_window"), &SceneMultiplayer::get_lag_compensation_window);
	ClassDB::bind_method(D_METHOD("rewind", "time", "exclude"), &SceneMultiplayer::rewind, DEFVAL(Array()));
	ClassDB::bind_method(D_METHOD("restore"), &SceneMultiplayer::restore);
	ClassDB::bind_method(D_METHOD("rewind_call", "time", "callable", "exclude"), &SceneMultiplayer::rewind_call, DEFVAL(Array()));
	ClassDB::bind_method(D_METHOD("get_max_delta_packet_size"), &SceneMultiplayer::get_max_delta_packet_size);
	ClassDB::bind_method(D_METHOD("set_max_delta_packet_size", "size"), &SceneMultiplayer::set_max_delta_packet_size);

	ClassDB::bind_method(D_METHOD("set_peer_view_node", "peer", "node"), &SceneMultiplayer::set_peer_view_node);
	ClassDB::bind_method(D_METHOD("get_peer_view_node", "peer"), &SceneMultiplayer::get_peer_view_node);
	ClassDB::bind_method(D_METHOD("set_ping_interval", "interval"), &SceneMultiplayer::set_ping_interval);
	ClassDB::bind_method(D_METHOD("get_ping_interval"), &SceneMultiplayer::get_ping_interval);
	ClassDB::bind_method(D_METHOD("get_peer_rtt", "peer"), &SceneMultiplayer::get_peer_rtt);
	ClassDB::bind_method(D_METHOD("get_peer_rtt_jitter", "peer"), &SceneMultiplayer::get_peer_rtt_jitter);
	ClassDB::bind_method(D_METHOD("get_peer_stats", "peer"), &SceneMultiplayer::get_peer_stats);
	ClassDB::bind_method(D_METHOD("start_recording"), &SceneMultiplayer::start_recording);
	ClassDB::bind_method(D_METHOD("stop_recording"), &SceneMultiplayer::stop_recording);
	ClassDB::bind_method(D_METHOD("is_recording"), &SceneMultiplayer::is_recording);
	ClassDB::bind_method(D_METHOD("is_replaying"), &SceneMultiplayer::is_replaying);
	ClassDB::bind_method(D_METHOD("get_network_time"), &SceneMultiplayer::get_network_time);
	ClassDB::bind_method(D_METHOD("is_network_time_synced"), &SceneMultiplayer::is_network_time_synced);

	ADD_PROPERTY(PropertyInfo(Variant::NODE_PATH, "root_path"), "set_root_path", "get_root_path");
	ADD_PROPERTY(PropertyInfo(Variant::CALLABLE, "auth_callback"), "set_auth_callback", "get_auth_callback");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_auth_pending", PROPERTY_HINT_RANGE, "1,1024,1,or_greater"), "set_max_auth_pending", "get_max_auth_pending");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "auth_timeout", PROPERTY_HINT_RANGE, "0,30,0.1,or_greater,suffix:s"), "set_auth_timeout", "get_auth_timeout");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "allow_object_decoding"), "set_allow_object_decoding", "is_object_decoding_allowed");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "refuse_new_connections"), "set_refuse_new_connections", "is_refusing_new_connections");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "server_relay"), "set_server_relay_enabled", "is_server_relay_enabled");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "relay_bandwidth_limit", PROPERTY_HINT_RANGE, "0,100000000,1,or_greater,suffix:B/s"), "set_relay_bandwidth_limit", "get_relay_bandwidth_limit");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_sync_packet_size"), "set_max_sync_packet_size", "get_max_sync_packet_size");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "sync_bandwidth_limit", PROPERTY_HINT_RANGE, "0,10000000,1,or_greater,suffix:B/s"), "set_sync_bandwidth_limit", "get_sync_bandwidth_limit");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "sync_delta_compression"), "set_sync_delta_compression", "is_sync_delta_compression_enabled");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "lag_compensation_window", PROPERTY_HINT_RANGE, "0,2,0.01,or_greater,suffix:s"), "set_lag_compensation_window", "get_lag_compensation_window");
	ADD_PROPERTY(PropertyInfo(Variant::INT, "max_delta_packet_size"), "set_max_delta_packet_size", "get_max_delta_packet_size");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "ping_interval", PROPERTY_HINT_RANGE, "0,10,0.01,or_greater,suffix:s"), "set_ping_interval", "get_ping_interval");
	ADD_GROUP("Network Simulation", "simulated_");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "simulated_latency", PROPERTY_HINT_RANGE, "0,2,0.001,or_greater,suffix:s"), "set_simulated_latency", "get_simulated_latency");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "simulated_jitter", PROPERTY_HINT_RANGE, "0,1,0.001,or_greater,suffix:s"), "set_simulated_jitter", "get_simulated_jitter");
	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "simulated_packet_loss", PROPERTY_HINT_RANGE, "0,1,0.001"), "set_simulated_packet_loss", "get_simulated_packet_loss");

	ADD_PROPERTY_DEFAULT("refuse_new_connections", false);

	ADD_SIGNAL(MethodInfo("peer_authenticating", PropertyInfo(Variant::INT, "id")));
	ADD_SIGNAL(MethodInfo("peer_authentication_failed", PropertyInfo(Variant::INT, "id")));
	ADD_SIGNAL(MethodInfo("peer_packet", PropertyInfo(Variant::INT, "id"), PropertyInfo(Variant::PACKED_BYTE_ARRAY, "packet")));
}

SceneMultiplayer::SceneMultiplayer() {
	simulated_rng.randomize();
	relay_buffer.instantiate();
	cache.instantiate(this);
	replicator.instantiate(this, cache.ptr());
	rpc.instantiate(this, cache.ptr(), replicator.ptr());
	set_multiplayer_peer(Ref<OfflineMultiplayerPeer>(memnew(OfflineMultiplayerPeer)));
}

SceneMultiplayer::~SceneMultiplayer() {
	clear();
	// Ensure unref in reverse order for safety (we shouldn't use those pointers in the deconstructors anyway).
	rpc.unref();
	replicator.unref();
	cache.unref();
}
