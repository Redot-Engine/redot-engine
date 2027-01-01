/**************************************************************************/
/*  scene_multiplayer.h                                                   */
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
 * @file scene_multiplayer.h
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "scene_cache_interface.h"
#include "scene_replication_interface.h"
#include "scene_rpc_interface.h"

#include "core/math/random_pcg.h"
#include "scene/main/multiplayer_api.h"

class OfflineMultiplayerPeer : public MultiplayerPeer {
	GDCLASS(OfflineMultiplayerPeer, MultiplayerPeer);

public:
	virtual int get_available_packet_count() const override { return 0; }
	virtual Error get_packet(const uint8_t **r_buffer, int &r_buffer_size) override {
		*r_buffer = nullptr;
		r_buffer_size = 0;
		return OK;
	}
	virtual Error put_packet(const uint8_t *p_buffer, int p_buffer_size) override { return OK; }
	virtual int get_max_packet_size() const override { return 0; }

	virtual void set_target_peer(int p_peer_id) override {}
	virtual int get_packet_peer() const override { return 0; }
	virtual TransferMode get_packet_mode() const override { return TRANSFER_MODE_RELIABLE; }
	virtual int get_packet_channel() const override { return 0; }
	virtual void disconnect_peer(int p_peer, bool p_force = false) override {}
	virtual bool is_server() const override { return true; }
	virtual void poll() override {}
	virtual void close() override {}
	virtual int get_unique_id() const override { return TARGET_PEER_SERVER; }
	virtual ConnectionStatus get_connection_status() const override { return CONNECTION_CONNECTED; }
};

class SceneMultiplayer : public MultiplayerAPI {
	GDCLASS(SceneMultiplayer, MultiplayerAPI);

public:
	enum NetworkCommands {
		NETWORK_COMMAND_REMOTE_CALL = 0,
		NETWORK_COMMAND_SIMPLIFY_PATH,
		NETWORK_COMMAND_CONFIRM_PATH,
		NETWORK_COMMAND_RAW,
		NETWORK_COMMAND_SPAWN,
		NETWORK_COMMAND_DESPAWN,
		NETWORK_COMMAND_SYNC,
		NETWORK_COMMAND_SYS,
	};

	enum SysCommands {
		SYS_COMMAND_AUTH,
		SYS_COMMAND_ADD_PEER,
		SYS_COMMAND_DEL_PEER,
		SYS_COMMAND_RELAY,
		SYS_COMMAND_PING,
		SYS_COMMAND_PONG,
		SYS_COMMAND_VERSION,
	};

	static constexpr uint32_t PROTOCOL_VERSION = 1;

	enum {
		SYS_CMD_SIZE = 6, ///< Command + sys command + peer_id (+ optional payload).
	};

	/// For each command, the 4 MSB can contain custom flags, as defined by subsystems.
	enum {
		CMD_FLAG_0_SHIFT = 4,
		CMD_FLAG_1_SHIFT = 5,
		CMD_FLAG_2_SHIFT = 6,
		CMD_FLAG_3_SHIFT = 7,
	};

	/// This is the mask that will be used to extract the command.
	enum {
		CMD_MASK = 7, ///< 0x7 -> 0b00000111
	};

private:
	struct PendingPacket {
		Vector<uint8_t> data;
		int channel = 0;
		MultiplayerPeer::TransferMode mode = MultiplayerPeer::TRANSFER_MODE_RELIABLE;
	};

	struct PendingPeer {
		bool local = false;
		bool remote = false;
		bool auth = false;
		bool version = false;
		uint64_t time = 0;
		uint32_t packets = 0;
		int early_bytes = 0;
		LocalVector<PendingPacket> early; ///< Sent by a peer that admitted us before its version arrived.
	};

	struct RelayBudget {
		double tokens = 0;
		uint64_t last_usec = 0;
	};

	static constexpr uint32_t MAX_AUTH_PACKETS = 256;
	static constexpr int MAX_EARLY_BYTES = 64 * 1024;
	static constexpr uint64_t VERSION_TIMEOUT_MSEC = 3000;
	static constexpr int RELAY_PACKET_OVERHEAD = 32;

	Ref<MultiplayerPeer> multiplayer_peer;
	MultiplayerPeer::ConnectionStatus last_connection_status = MultiplayerPeer::CONNECTION_DISCONNECTED;
	HashMap<int, PendingPeer> pending_peers; ///< `true` if locally finalized.
	HashSet<int> version_unsent; ///< Peers whose transport could not take our protocol version yet.
	Callable auth_callback;
	uint64_t auth_timeout = 3000;
	int max_auth_pending = 64;
	HashSet<int> connected_peers;

	struct PeerClock {
		double rtt_usec = 0;
		double rtt_var_usec = 0;
		bool has_rtt = false;
	};
	HashMap<int, PeerClock> peer_clocks;

	enum TrafficType {
		TRAFFIC_SYSTEM,
		TRAFFIC_RELAY,
		TRAFFIC_RPC,
		TRAFFIC_SYNC,
		TRAFFIC_SPAWN,
		TRAFFIC_PATH,
		TRAFFIC_RAW,
		TRAFFIC_MAX,
	};
	struct PeerStats {
		uint64_t bytes[2][TRAFFIC_MAX] = {};
		uint64_t packets[2] = {};
		uint64_t window_bytes[2] = {};
		uint64_t window_packets[2] = {};
		double bytes_rate[2] = {};
		double packets_rate[2] = {};
		LocalVector<uint64_t> pings;
		LocalVector<uint64_t> expired_pings; ///< Counted as lost, but a late pong still measures the round trip.
		double loss = 0;
		bool has_loss = false;
	};
	static constexpr uint32_t MAX_OUTSTANDING_PINGS = 64;
	HashMap<int, PeerStats> peer_stats;
	uint64_t stats_window_usec = 0;

	bool recording = false;
	int recording_id = 0;
	uint64_t recording_start_usec = 0;
	uint64_t recording_last_usec = 0;
	LocalVector<uint8_t> recording_data;
	void _record_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode);
	void _restart_replay();
	static TrafficType _get_traffic_type(const uint8_t *p_packet, int p_len);
	_FORCE_INLINE_ void _count_traffic(int p_peer, int p_dir, const uint8_t *p_packet, int p_len);
	void _update_stats(uint64_t p_usec);
	void _ping_outcome(PeerStats &r_stats, bool p_lost);
	void _send_ping(int p_to, const uint8_t *p_packet, int p_len, uint64_t p_usec);
	HashMap<int, ObjectID> peer_view_nodes;
	uint64_t ping_interval_usec = 1000000;
	uint64_t last_ping_usec = 0;
	double clock_offset_usec = 0;
	double clock_best_rtt_usec = 0;
	bool clock_synced = false;

	void _send_pings(uint64_t p_usec);
	void _on_pong(int p_from, uint64_t p_sent_usec, uint64_t p_remote_usec);

	int remote_sender_id = 0;
	int remote_sender_override = 0;

	Vector<uint8_t> packet_cache;

	NodePath root_path;
	bool allow_object_decoding = false;
	bool server_relay = true;
	int relay_bandwidth_limit = 0;
	HashMap<int, RelayBudget> relay_budgets;

	struct SimulatedPacket {
		uint64_t release_usec = 0;
		int sender = 0;
		int channel = 0;
		MultiplayerPeer::TransferMode mode = MultiplayerPeer::TRANSFER_MODE_RELIABLE;
		Vector<uint8_t> data;
	};
	double simulated_latency = 0;
	double simulated_jitter = 0;
	float simulated_packet_loss = 0;
	LocalVector<SimulatedPacket> simulated_packets;
	uint32_t simulated_head = 0;
	HashMap<uint64_t, uint64_t> simulated_ordered_release;
	RandomPCG simulated_rng;

	bool _is_simulating() const { return simulated_latency > 0 || simulated_jitter > 0 || simulated_packet_loss > 0; }
	void _simulate_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode);
	bool _handle_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode);
	Ref<StreamPeerBuffer> relay_buffer;

	bool _consume_relay_budget(int p_from, int64_t p_bytes);

	Ref<SceneCacheInterface> cache;
	Ref<SceneReplicationInterface> replicator;
	Ref<SceneRPCInterface> rpc;

#ifdef DEBUG_ENABLED
	_FORCE_INLINE_ void _profile_bandwidth(const char *p_what, int p_value);
	uint64_t last_peer_profile_msec = 0;
	uint64_t peer_profile_session = 0;
	void _profile_peers();
#endif
	Error _send(int p_to, const uint8_t *p_packet, int p_packet_len);

protected:
	static void _bind_methods();

	void _process_packet(int p_from, const uint8_t *p_packet, int p_packet_len);
	void _process_raw(int p_from, const uint8_t *p_packet, int p_packet_len);
	void _process_sys(int p_from, const uint8_t *p_packet, int p_packet_len, MultiplayerPeer::TransferMode p_mode, int p_channel);

	void _add_peer(int p_id);
	void _admit_peer(int p_id);
	bool _admit_pending(int p_id);
	bool _handle_pending_packet(int p_sender, const uint8_t *p_packet, int p_len, int p_channel, MultiplayerPeer::TransferMode p_mode);
	Error _send_version(int p_to);
	void _del_peer(int p_id);
	void _update_status();

public:
	virtual void set_multiplayer_peer(const Ref<MultiplayerPeer> &p_peer) override;
	virtual Ref<MultiplayerPeer> get_multiplayer_peer() override;
	bool is_local_authority(const Node *p_node) const { return multiplayer_peer.is_valid() && p_node->get_multiplayer_authority() == multiplayer_peer->get_unique_id(); }

	virtual Error poll() override;
	virtual int get_unique_id() override;
	virtual Vector<int> get_peer_ids() override;
	virtual int get_remote_sender_id() override { return remote_sender_override ? remote_sender_override : remote_sender_id; }

	virtual Error rpcp(Object *p_obj, int p_peer_id, const StringName &p_method, const Variant **p_arg, int p_argcount) override;

	virtual Error object_configuration_add(Object *p_obj, Variant p_config) override;
	virtual Error object_configuration_remove(Object *p_obj, Variant p_config) override;

	void clear();

	/// Usually from object_configuration_add/remove
	void set_root_path(const NodePath &p_path);
	NodePath get_root_path() const;

	void disconnect_peer(int p_id);

	Error send_auth(int p_to, Vector<uint8_t> p_bytes);
	Error complete_auth(int p_peer);
	void set_auth_callback(Callable p_callback);
	Callable get_auth_callback() const;
	void set_auth_timeout(double p_timeout);
	double get_auth_timeout() const;
	void set_max_auth_pending(int p_count);
	int get_max_auth_pending() const { return max_auth_pending; }
	Vector<int> get_authenticating_peer_ids();

	Error send_command(int p_to, const uint8_t *p_packet, int p_packet_len); ///< Used internally to relay packets when needed.
	Error send_bytes(Vector<uint8_t> p_data, int p_to = MultiplayerPeer::TARGET_PEER_BROADCAST, MultiplayerPeer::TransferMode p_mode = MultiplayerPeer::TRANSFER_MODE_RELIABLE, int p_channel = 0);
	String get_rpc_md5(const Object *p_obj);

	const HashSet<int> get_connected_peers() const { return connected_peers; }

	void set_remote_sender_override(int p_id) { remote_sender_override = p_id; }
	void set_refuse_new_connections(bool p_refuse);
	bool is_refusing_new_connections() const;

	void set_allow_object_decoding(bool p_enable);
	bool is_object_decoding_allowed() const;

	void set_server_relay_enabled(bool p_enabled);
	bool is_server_relay_enabled() const;
	void set_relay_bandwidth_limit(int p_bytes_per_second);
	int get_relay_bandwidth_limit() const;

	void set_simulated_latency(double p_seconds);
	double get_simulated_latency() const { return simulated_latency; }
	void set_simulated_jitter(double p_seconds);
	double get_simulated_jitter() const { return simulated_jitter; }
	void set_simulated_packet_loss(float p_ratio);
	float get_simulated_packet_loss() const { return simulated_packet_loss; }

	void set_max_sync_packet_size(int p_size);
	int get_max_sync_packet_size() const;
	void set_sync_bandwidth_limit(int p_bytes_per_second);
	int get_sync_bandwidth_limit() const;
	void set_sync_delta_compression(bool p_enabled);
	bool is_sync_delta_compression_enabled() const;
	void set_lag_compensation_window(double p_seconds);
	double get_lag_compensation_window() const;
	int rewind(double p_time, const Array &p_exclude = Array());
	Variant rewind_call(double p_time, const Callable &p_callable, const Array &p_exclude = Array());
	void restore();
	void notify_input_submitted(MultiplayerSynchronizer *p_sync);

	void set_max_delta_packet_size(int p_size);
	int get_max_delta_packet_size() const;

	void set_peer_view_node(int p_peer, Node *p_node);
	Node *get_peer_view_node(int p_peer) const;

	void set_ping_interval(double p_interval);
	double get_ping_interval() const;
	double get_peer_rtt(int p_peer) const;
	double get_peer_rtt_jitter(int p_peer) const;
	Dictionary get_peer_stats(int p_peer) const;

	Error start_recording();
	PackedByteArray stop_recording();
	bool is_recording() const { return recording; }
	bool is_replaying() const;
	uint64_t get_sync_clock_usec() const;
	double get_network_time() const;
	bool is_network_time_synced() const;

	SceneMultiplayer();
	~SceneMultiplayer();
};
