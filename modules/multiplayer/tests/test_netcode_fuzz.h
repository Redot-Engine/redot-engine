/**************************************************************************/
/*  test_netcode_fuzz.h                                                   */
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

#include "test_netcode_loopback.h"

#include "core/os/memory.h"

namespace TestNetcodeFuzz {

using namespace TestNetcodeLoopback;

struct FuzzRng {
	uint64_t state;
	explicit FuzzRng(uint64_t p_seed) :
			state(p_seed * 0x9E3779B97F4A7C15ULL + 1) {}
	uint32_t next() {
		state ^= state << 13;
		state ^= state >> 7;
		state ^= state << 17;
		return uint32_t(state >> 16);
	}
	uint32_t below(uint32_t p_n) { return p_n ? next() % p_n : 0; }
	bool chance(uint32_t p_percent) { return below(100) < p_percent; }
};

static void _mutate(FuzzRng &p_rng, Vector<uint8_t> &r_data, const Vector<uint8_t> &p_other) {
	static const uint8_t interesting8[] = { 0, 1, 2, 0x3F, 0x40, 0x7F, 0x80, 0x81, 0xFE, 0xFF };
	static const uint32_t interesting32[] = { 0, 1, 2, 0x7F, 0x80, 0xFF, 0xFFFF, 0x10000, 0x7FFFFFFF, 0x80000000, 0xFFFFFFFE, 0xFFFFFFFF };
	const int rounds = 1 + p_rng.below(4);
	for (int r = 0; r < rounds; r++) {
		const int size = r_data.size();
		switch (p_rng.below(10)) {
			case 0:
				if (size) {
					const int at = p_rng.below(size);
					r_data.write[at] ^= uint8_t(1 << p_rng.below(8));
				}
				break;
			case 1:
				if (size) {
					r_data.write[p_rng.below(size)] = interesting8[p_rng.below(sizeof(interesting8))];
				}
				break;
			case 2:
				if (size >= 4) {
					encode_uint32(interesting32[p_rng.below(sizeof(interesting32) / sizeof(uint32_t))], &r_data.write[p_rng.below(size - 3)]);
				}
				break;
			case 3:
				if (size > 1) {
					r_data.resize(1 + p_rng.below(size - 1));
				}
				break;
			case 4: {
				const int extra = 1 + p_rng.below(64);
				for (int i = 0; i < extra; i++) {
					r_data.push_back(uint8_t(p_rng.next()));
				}
			} break;
			case 5:
				if (size) {
					const int at = p_rng.below(size);
					const int extra = 1 + p_rng.below(16);
					for (int i = 0; i < extra; i++) {
						r_data.insert(at, uint8_t(p_rng.next()));
					}
				}
				break;
			case 6:
				if (size) {
					r_data.write[0] = uint8_t(p_rng.next());
				}
				break;
			case 7:
				if (size > 1) {
					r_data.write[p_rng.below(size)] = 0xFF;
					r_data.write[p_rng.below(size)] = 0xFF;
				}
				break;
			case 8:
				if (p_other.size() && size) {
					const int cut = p_rng.below(size);
					const int from = p_rng.below(p_other.size());
					r_data.resize(cut);
					for (int i = from; i < p_other.size(); i++) {
						r_data.push_back(p_other[i]);
					}
				}
				break;
			default:
				break; // Exact duplicate.
		}
	}
	if (r_data.is_empty()) {
		r_data.push_back(uint8_t(p_rng.next()));
	}
}

static Ref<SceneReplicationConfig> _make_fuzz_config() {
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	const NodePath pos(".:position");
	const NodePath rot(".:rotation");
	const NodePath scale(".:scale");
	const NodePath visible(".:visible");
	for (const NodePath &p : { pos, rot, scale, visible }) {
		cfg->add_property(p);
		cfg->property_set_spawn(p, true);
	}
	cfg->property_set_replication_mode(pos, SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_precision(pos, SceneReplicationConfig::PRECISION_RANGED);
	cfg->property_set_quantization_range(pos, Vector2(-512, 512));
	cfg->property_set_quantization_bits(pos, 12);
	cfg->property_set_interpolation(pos, SceneReplicationConfig::INTERPOLATION_LINEAR);
	cfg->property_set_replication_mode(rot, SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_precision(rot, SceneReplicationConfig::PRECISION_HALF);
	cfg->property_set_interpolation(rot, SceneReplicationConfig::INTERPOLATION_ANGLE);
	cfg->property_set_replication_mode(scale, SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
	cfg->property_set_condition(scale, SceneReplicationConfig::CONDITION_OWNER_ONLY);
	cfg->property_set_replication_mode(visible, SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
	cfg->property_set_condition(visible, SceneReplicationConfig::CONDITION_SKIP_OWNER);
	return cfg;
}

static int fuzz_input_owner = 0;

static Node *_fuzz_spawn(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	node->set_position(Vector3(p_data.get_type() == Variant::FLOAT || p_data.get_type() == Variant::INT ? real_t(p_data) : 0, 0, 0));
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(_make_fuzz_config());
	sync->set_relevancy_radius(200);
	sync->set_interpolation_delay(0.05);
	node->add_child(sync);
	return node;
}

struct FuzzWorld {
	LoopbackWorld world;
	Ref<SceneReplicationConfig> cfg;
	Node3D *players[3] = {};
	Node *containers[3] = {};
	MultiplayerSpawner *spawners[3] = {};
	Node *rpc_targets[3] = {};
	LocalVector<LoopbackMultiplayerPeer::Tapped> taps[3];
	Vector<Node *> spawned;
	int tick = 0;

	FuzzWorld() :
			world(2, true) {
		world.poll();
		cfg = _make_fuzz_config();
		fuzz_input_owner = world.endpoints[1].peer->id;
		Dictionary rpc_cfg;
		rpc_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_ANY_PEER;
		Dictionary unreliable_cfg = rpc_cfg.duplicate();
		unreliable_cfg["transfer_mode"] = MultiplayerPeer::TRANSFER_MODE_UNRELIABLE;
		for (int i = 0; i < 3; i++) {
			players[i] = world.add_synced(i, "Player", cfg);
			MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(players[i]->get_node(NodePath("Sync")));
			sync->set_input_authority(fuzz_input_owner);
			sync->set_interpolation_delay(0.05);
			Node3D *visual = memnew(Node3D);
			visual->set_name("Visual");
			players[i]->add_child(visual);
			sync->set_correction_node(NodePath("../Visual"));
			sync->set_correction_smoothing(0.05);
			containers[i] = memnew(Node);
			containers[i]->set_name("Spawned");
			world.endpoints[i].root->add_child(containers[i]);
			spawners[i] = memnew(MultiplayerSpawner);
			spawners[i]->set_name("Spawner");
			spawners[i]->set_spawn_function(callable_mp_static(&_fuzz_spawn));
			spawners[i]->set_spawn_limit(256);
			containers[i]->add_child(spawners[i]);
			spawners[i]->set_spawn_path(NodePath(".."));
			rpc_targets[i] = memnew(Node);
			rpc_targets[i]->set_name("Target");
			rpc_targets[i]->rpc_config("set_meta", rpc_cfg);
			rpc_targets[i]->rpc_config("remove_meta", unreliable_cfg);
			world.endpoints[i].root->add_child(rpc_targets[i]);
			world.endpoints[i].peer->tap = &taps[i];
		}
		SceneMultiplayer *server = world.endpoints[0].mp.ptr();
		server->set_lag_compensation_window(1.0);
		server->set_sync_bandwidth_limit(200000);
		for (int i = 1; i < 3; i++) {
			server->set_peer_view_node(world.endpoints[i].peer->id, players[0]);
		}
		world.poll();
	}

	~FuzzWorld() {
		for (int i = 0; i < 3; i++) {
			world.endpoints[i].peer->tap = nullptr;
		}
	}

	void step(FuzzRng &p_rng) {
		tick++;
		Node3D *p = players[0];
		p->set_position(Vector3(Math::sin(tick * 0.1) * 100, tick % 7, 0));
		p->set_rotation(Vector3(0, tick * 0.05, 0));
		if (tick % 11 == 0) {
			p->set_scale(Vector3(1 + (tick % 3), 1, 1));
			p->set_visible(!p->is_visible());
		}
		MultiplayerSynchronizer *client_sync = Object::cast_to<MultiplayerSynchronizer>(players[1]->get_node(NodePath("Sync")));
		if (client_sync->is_input_authority()) {
			client_sync->submit_input(Vector2(p_rng.below(3), p_rng.below(3)));
		}
		MultiplayerSynchronizer *server_sync = Object::cast_to<MultiplayerSynchronizer>(players[0]->get_node(NodePath("Sync")));
		server_sync->pop_input();
		if (p_rng.chance(10) && spawned.size() < 40) {
			Node *n = spawners[0]->spawn(real_t(p_rng.below(300)) - 150);
			if (n) {
				spawned.push_back(n);
			}
		}
		if (p_rng.chance(8) && spawned.size()) {
			const int at = p_rng.below(spawned.size());
			if (ObjectDB::get_instance(spawned[at]->get_instance_id())) {
				memdelete(spawned[at]);
			}
			spawned.remove_at(at);
		}
		if (p_rng.chance(10)) {
			rpc_targets[1]->rpc_id(1, "set_meta", "k", int(p_rng.below(100)));
		}
		if (p_rng.chance(10)) {
			rpc_targets[0]->rpc("set_meta", "s", int(p_rng.below(100)));
		}
		if (p_rng.chance(5)) {
			const int key = spawners[1]->spawn_predicted(real_t(p_rng.below(50)));
			if (key && p_rng.chance(70)) {
				spawners[0]->spawn_predicted_for(fuzz_input_owner, key, real_t(p_rng.below(50)));
			}
		}
		if (p_rng.chance(5)) {
			world.endpoints[0].mp->rewind(world.endpoints[0].mp->get_network_time() - 0.1);
			world.endpoints[0].mp->restore();
		}
		for (int i = 0; i < 3; i++) {
			Object::cast_to<MultiplayerSynchronizer>(players[i]->get_node(NodePath("Sync")))->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
		}
		world.poll(1);
	}

	// The honest client still receives the server's state.
	bool healthy(FuzzRng &p_rng) {
		for (int i = 0; i < 6; i++) {
			step(p_rng);
		}
		const Vector3 marker(123, 45, 0);
		players[0]->set_position(marker);
		for (int i = 0; i < 6; i++) {
			// Interpolation keeps one snapshot per sender millisecond.
			OS::get_singleton()->delay_usec(1500);
			world.poll(1);
		}
		MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(players[2]->get_node(NodePath("Sync")));
		sync->process_interpolation(OS::get_singleton()->get_ticks_usec() + 10000000);
		if (players[2]->get_position().distance_to(marker) >= 1.0) {
			MESSAGE(vformat("Health: client2 at %s, client1 at %s, server at %s.", players[2]->get_position(), players[1]->get_position(), players[0]->get_position()));
		}
		return players[2]->get_position().distance_to(marker) < 1.0;
	}
};

struct FuzzStats {
	int injected = 0;
	uint64_t slowest_usec = 0;
};

static void _fuzz_direction(FuzzWorld &p_fw, FuzzRng &p_rng, int p_target, int p_iterations, FuzzStats &r_stats) {
	LocalVector<LoopbackMultiplayerPeer::Tapped> corpus;
	for (const LoopbackMultiplayerPeer::Tapped &t : p_fw.taps[p_target]) {
		corpus.push_back(t);
	}
	REQUIRE_MESSAGE(corpus.size() > 0, "No traffic was captured to seed the fuzzer.");
	LoopbackMultiplayerPeer *peer = p_fw.world.endpoints[p_target].peer.ptr();
	SceneMultiplayer *mp = p_fw.world.endpoints[p_target].mp.ptr();
	const int ids[] = { 1, p_fw.world.endpoints[1].peer->id, p_fw.world.endpoints[2].peer->id, 0, -1, 0x7FFFFFFF };
	for (int i = 0; i < p_iterations; i++) {
		const LoopbackMultiplayerPeer::Tapped &seed = corpus[p_rng.below(corpus.size())];
		const LoopbackMultiplayerPeer::Tapped &other = corpus[p_rng.below(corpus.size())];
		Vector<uint8_t> data = seed.data;
		if (p_rng.chance(5)) {
			data.resize(1 + p_rng.below(256));
			for (int b = 0; b < data.size(); b++) {
				data.write[b] = uint8_t(p_rng.next());
			}
		} else {
			_mutate(p_rng, data, other.data);
		}
		const int from = p_rng.chance(90) ? seed.from : ids[p_rng.below(sizeof(ids) / sizeof(int))];
		const MultiplayerPeer::TransferMode mode = p_rng.chance(80) ? seed.mode : MultiplayerPeer::TransferMode(p_rng.below(3));
		peer->deliver(from, data.ptr(), data.size(), mode, p_rng.chance(90) ? seed.channel : int(p_rng.below(4)));
		const uint64_t t0 = OS::get_singleton()->get_ticks_usec();
		mp->poll();
		r_stats.slowest_usec = MAX(r_stats.slowest_usec, OS::get_singleton()->get_ticks_usec() - t0);
		r_stats.injected++;
		if (i % 64 == 63) {
			p_fw.step(p_rng);
			const uint32_t limit = 4096;
			for (const LoopbackMultiplayerPeer::Tapped &t : p_fw.taps[p_target]) {
				if (corpus.size() < limit) {
					corpus.push_back(t);
				}
			}
			p_fw.taps[p_target].clear();
		}
	}
}

static void _run_packet_fuzz(int p_iterations, uint64_t p_seed) {
	FuzzRng rng(p_seed);
	FuzzWorld fw;
	for (int i = 0; i < 40; i++) {
		fw.step(rng);
	}
	REQUIRE(fw.healthy(rng));
	const uint64_t mem_before = Memory::get_mem_usage();
	FuzzStats stats;
	ERR_PRINT_OFF;
	for (int round = 0; round < 8; round++) {
		// Hostile client: the server must keep serving the honest client.
		_fuzz_direction(fw, rng, 0, p_iterations / 16, stats);
		ERR_PRINT_ON;
		CHECK_MESSAGE(fw.healthy(rng), vformat("Server stopped serving the honest client after round %d (seed %d).", round, p_seed));
		ERR_PRINT_OFF;
		// Hostile server: the client must survive.
		_fuzz_direction(fw, rng, 1, p_iterations / 16, stats);
		fw.step(rng);
	}
	ERR_PRINT_ON;
	const uint64_t mem_growth = Memory::get_mem_usage() - MIN(mem_before, Memory::get_mem_usage());
	MESSAGE(vformat("Injected %d packets, slowest poll %d us, memory growth %d KiB.", stats.injected, stats.slowest_usec, mem_growth / 1024));
	CHECK_MESSAGE(stats.slowest_usec < 250000, "A single injected packet took over 250 ms to process.");
	CHECK_MESSAGE(mem_growth < 64 * 1024 * 1024, "Fuzzing grew memory by more than 64 MiB.");
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree] Mutated packets do not crash or stall either side") {
	_run_packet_fuzz(16000, 1);
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree][Benchmark] Deep packet fuzz" * doctest::skip()) {
	for (uint64_t seed = 1; seed <= 16; seed++) {
		_run_packet_fuzz(200000, seed);
	}
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree] Numeric settings reject NaN, infinities and extremes") {
	const double values[] = { Math::NaN, Math::INF, -Math::INF, -1.0, 0.0, 1e-300, 1e30, 1e300 };
	FuzzRng rng(7);
	FuzzWorld fw;
	for (int i = 0; i < 10; i++) {
		fw.step(rng);
	}
	SceneMultiplayer *mp = fw.world.endpoints[0].mp.ptr();
	SceneMultiplayer *client = fw.world.endpoints[1].mp.ptr();
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(fw.players[0]->get_node(NodePath("Sync")));
	MultiplayerSynchronizer *client_sync = Object::cast_to<MultiplayerSynchronizer>(fw.players[1]->get_node(NodePath("Sync")));
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	PackedByteArray data;
	data.resize(9);
	encode_uint32(MultiplayerReplayPeer::FORMAT_MAGIC, data.ptrw());
	data.write[4] = MultiplayerReplayPeer::FORMAT_VERSION;
	encode_uint32(1001, &data.write[5]);
	const uint8_t entry[] = { 0x80, 0x89, 0x7A, 1, 0, 0, 0, 0, 2, 1, SceneMultiplayer::NETWORK_COMMAND_RAW };
	for (uint8_t b : entry) {
		data.push_back(b);
	}
	REQUIRE(replay->load(data) == OK);
	replay->poll();
	for (double v : values) {
		ERR_PRINT_OFF;
		for (SceneMultiplayer *m : { mp, client }) {
			m->set_simulated_latency(v);
			m->set_simulated_jitter(v);
			m->set_simulated_packet_loss(v);
			m->set_ping_interval(v);
			m->set_auth_timeout(v);
			m->set_lag_compensation_window(v);
			m->rewind(v);
			m->restore();
		}
		for (MultiplayerSynchronizer *s : { sync, client_sync }) {
			s->set_correction_smoothing(v);
			s->set_correction_snap_distance(v);
			s->set_interpolation_delay(v);
			s->set_relevancy_radius(v);
			s->set_replication_priority(v);
			s->set_priority_distance(v);
			s->set_replication_interval(v);
			s->set_delta_interval(v);
			s->rewind(v);
			s->restore();
		}
		fw.spawners[1]->set_prediction_timeout(v);
		replay->set_speed(v);
		replay->seek(v);
		replay->poll();
		for (int i = 0; i < 8; i++) {
			fw.step(rng);
		}
		ERR_PRINT_ON;
		CHECK(Math::is_finite(mp->get_simulated_latency()));
		CHECK(Math::is_finite(mp->get_simulated_jitter()));
		CHECK(Math::is_finite(mp->get_simulated_packet_loss()));
		CHECK(Math::is_finite(mp->get_ping_interval()));
		CHECK(Math::is_finite(mp->get_lag_compensation_window()));
		CHECK(Math::is_finite(sync->get_correction_smoothing()));
		CHECK(Math::is_finite(sync->get_correction_snap_distance()));
		CHECK(Math::is_finite(sync->get_interpolation_delay()));
		CHECK(Math::is_finite(sync->get_relevancy_radius()));
		CHECK(Math::is_finite(sync->get_replication_priority()));
		CHECK(Math::is_finite(sync->get_priority_distance()));
		CHECK(Math::is_finite(sync->get_replication_interval()));
		CHECK(Math::is_finite(sync->get_delta_interval()));
		CHECK(Math::is_finite(fw.spawners[1]->get_prediction_timeout()));
		CHECK(Math::is_finite(replay->get_speed()));
		CHECK(Math::is_finite(replay->get_position()));
		CHECK(fw.players[0]->get_position().is_finite());
		CHECK(fw.players[1]->get_position().is_finite());
	}
	ERR_PRINT_OFF;
	for (SceneMultiplayer *m : { mp, client }) {
		m->set_simulated_latency(0);
		m->set_simulated_jitter(0);
		m->set_simulated_packet_loss(0);
		m->set_ping_interval(0.1);
	}
	for (MultiplayerSynchronizer *s : { sync, client_sync }) {
		s->set_interpolation_delay(0.05);
		s->set_replication_interval(0);
		s->set_delta_interval(0);
		s->set_relevancy_radius(0);
		s->set_priority_distance(0);
	}
	ERR_PRINT_ON;
	CHECK(fw.healthy(rng));
}

static void _append_varint(PackedByteArray &r_data, uint64_t p_value) {
	do {
		const uint8_t b = p_value & 0x7F;
		p_value >>= 7;
		r_data.push_back(p_value ? (b | 0x80) : b);
	} while (p_value);
}

static PackedByteArray _make_replay(int p_recorder, const LocalVector<LoopbackMultiplayerPeer::Tapped> &p_packets, FuzzRng &p_rng, bool p_mutate_packets) {
	PackedByteArray out;
	out.resize(9);
	encode_uint32(MultiplayerReplayPeer::FORMAT_MAGIC, out.ptrw());
	out.write[4] = MultiplayerReplayPeer::FORMAT_VERSION;
	encode_uint32(uint32_t(p_recorder), &out.write[5]);
	for (const LoopbackMultiplayerPeer::Tapped &t : p_packets) {
		Vector<uint8_t> body = t.data;
		if (p_mutate_packets && p_rng.chance(20)) {
			_mutate(p_rng, body, t.data);
		}
		_append_varint(out, p_rng.below(20000));
		const int at = out.size();
		out.resize(at + 6);
		encode_uint32(uint32_t(t.from), &out.write[at]);
		out.write[at + 4] = uint8_t(t.channel);
		out.write[at + 5] = uint8_t(t.mode);
		_append_varint(out, body.size());
		for (uint8_t b : body) {
			out.push_back(b);
		}
	}
	return out;
}

static void _build_replay_scene(Node *p_root, const Ref<SceneReplicationConfig> &p_cfg, int p_owner) {
	Node3D *player = memnew(Node3D);
	player->set_name("Player");
	p_root->add_child(player);
	Node3D *visual = memnew(Node3D);
	visual->set_name("Visual");
	player->add_child(visual);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(p_cfg);
	sync->set_input_authority(p_owner);
	sync->set_interpolation_delay(0.05);
	sync->set_correction_node(NodePath("../Visual"));
	sync->set_correction_smoothing(0.05);
	player->add_child(sync);
	Node *container = memnew(Node);
	container->set_name("Spawned");
	p_root->add_child(container);
	MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);
	spawner->set_name("Spawner");
	spawner->set_spawn_function(callable_mp_static(&_fuzz_spawn));
	spawner->set_spawn_limit(256);
	container->add_child(spawner);
	spawner->set_spawn_path(NodePath(".."));
	Node *target = memnew(Node);
	target->set_name("Target");
	Dictionary rpc_cfg;
	rpc_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_ANY_PEER;
	target->rpc_config("set_meta", rpc_cfg);
	p_root->add_child(target);
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree] Relay removal notices cannot remove the server or ourselves") {
	LoopbackWorld world(2, true);
	world.poll();
	SceneMultiplayer *client = world.endpoints[1].mp.ptr();
	const int self_id = world.endpoints[1].peer->id;
	const int other_id = world.endpoints[2].peer->id;
	REQUIRE(client->get_peer_ids().size() == 2);
	for (int bad : { 1, self_id, 0, -1 }) {
		uint8_t buf[SceneMultiplayer::SYS_CMD_SIZE] = { SceneMultiplayer::NETWORK_COMMAND_SYS, SceneMultiplayer::SYS_COMMAND_DEL_PEER };
		encode_uint32(uint32_t(bad), &buf[2]);
		world.endpoints[1].peer->deliver(1, buf, sizeof(buf), MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
		ERR_PRINT_OFF;
		client->poll();
		ERR_PRINT_ON;
	}
	CHECK(client->get_peer_ids().has(1));
	CHECK(client->get_peer_ids().has(other_id));
	uint8_t buf[SceneMultiplayer::SYS_CMD_SIZE] = { SceneMultiplayer::NETWORK_COMMAND_SYS, SceneMultiplayer::SYS_COMMAND_DEL_PEER };
	encode_uint32(uint32_t(other_id), &buf[2]);
	world.endpoints[1].peer->deliver(1, buf, sizeof(buf), MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
	client->poll();
	CHECK_FALSE(client->get_peer_ids().has(other_id));
	CHECK(client->get_peer_ids().has(1));
}

static LocalVector<ObjectID> queued_nodes;

static void _collect_queued(Object *p_obj) {
	Node *node = Object::cast_to<Node>(p_obj);
	if (node && node->is_queued_for_deletion() && !node->is_inside_tree() && !node->get_parent()) {
		queued_nodes.push_back(node->get_instance_id());
	}
}

// Tests never run a frame, so free what a frame would.
static void _flush_queued_nodes() {
	queued_nodes.clear();
	ObjectDB::debug_objects(_collect_queued);
	LocalVector<ObjectID> ids = queued_nodes;
	queued_nodes.clear();
	for (const ObjectID &id : ids) {
		Node *node = ObjectDB::get_instance<Node>(id);
		if (node) {
			memdelete(node);
		}
	}
}

static void _run_replay_fuzz(int p_iterations, uint64_t p_seed) {
	FuzzRng rng(p_seed);
	LocalVector<LoopbackMultiplayerPeer::Tapped> stream;
	int recorder = 0;
	Ref<SceneReplicationConfig> cfg;
	{
		FuzzWorld fw;
		fw.taps[1].clear();
		for (int i = 0; i < 120; i++) {
			fw.step(rng);
		}
		stream = fw.taps[1];
		recorder = fw.world.endpoints[1].peer->id;
		cfg = fw.cfg;
	}
	REQUIRE(stream.size() > 0);
	int loaded = 0;
	uint64_t slowest = 0;
	const uint64_t mem_before = Memory::get_mem_usage();
	for (int i = 0; i < p_iterations; i++) {
		PackedByteArray data = _make_replay(recorder, stream, rng, i % 2 == 0);
		if (i % 2 == 1) {
			const int edits = 1 + rng.below(8);
			for (int e = 0; e < edits; e++) {
				switch (rng.below(4)) {
					case 0:
						data.write[rng.below(data.size())] ^= uint8_t(1 << rng.below(8));
						break;
					case 1:
						data.write[rng.below(data.size())] = 0xFF;
						break;
					case 2:
						data.resize(1 + rng.below(data.size()));
						break;
					default:
						data.write[rng.below(MIN(data.size(), 9))] = uint8_t(rng.next());
						break;
				}
			}
		}
		Node *root = memnew(Node);
		root->set_name("FuzzReplay");
		SceneTree::get_singleton()->get_root()->add_child(root);
		Ref<SceneMultiplayer> mp;
		mp.instantiate();
		Ref<MultiplayerReplayPeer> replay;
		replay.instantiate();
		ERR_PRINT_OFF;
		const uint64_t t0 = OS::get_singleton()->get_ticks_usec();
		if (replay->load(data) == OK) {
			loaded++;
			mp->set_multiplayer_peer(replay);
			SceneTree::get_singleton()->set_multiplayer(mp, root->get_path());
			_build_replay_scene(root, cfg, recorder);
			mp->poll();
			const double length = replay->get_length();
			const double targets[] = { length * 0.5, length, length * 0.25, 0.0, length };
			for (double t : targets) {
				replay->seek(t);
				mp->poll();
				mp->poll();
			}
			replay->set_speed(4);
			mp->poll();
		}
		slowest = MAX(slowest, OS::get_singleton()->get_ticks_usec() - t0);
		const NodePath path = root->get_path();
		memdelete(root);
		SceneTree::get_singleton()->set_multiplayer(Ref<MultiplayerAPI>(), path);
		mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
		ERR_PRINT_ON;
		_flush_queued_nodes();
	}
	const uint64_t mem_growth = Memory::get_mem_usage() - MIN(mem_before, Memory::get_mem_usage());
	MESSAGE(vformat("Replays: %d of %d loaded, slowest %d us, memory growth %d KiB.", loaded, p_iterations, slowest, mem_growth / 1024));
	CHECK(loaded > 0);
	CHECK_MESSAGE(slowest < 2000000, "A single replay took over 2 s to load and play.");
	CHECK_MESSAGE(mem_growth < 64 * 1024 * 1024, "Replay fuzzing grew memory by more than 64 MiB.");
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree] Corrupted replays are rejected or play safely") {
	_run_replay_fuzz(300, 3);
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree][Benchmark] Deep replay fuzz" * doctest::skip()) {
	for (uint64_t seed = 1; seed <= 8; seed++) {
		_run_replay_fuzz(3000, seed);
	}
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree] Limits: predictions, inputs, property counts and state sizes") {
	FuzzRng rng(11);
	FuzzWorld fw;
	for (int i = 0; i < 10; i++) {
		fw.step(rng);
	}
	SUBCASE("Thousands of predicted spawns that are never confirmed") {
		MultiplayerSpawner *spawner = fw.spawners[1];
		spawner->set_spawn_limit(0);
		spawner->set_prediction_timeout(0.01);
		const int count = 2000;
		for (int i = 0; i < count; i++) {
			CHECK(spawner->spawn_predicted(real_t(i)) > 0);
		}
		CHECK(fw.containers[1]->get_child_count() >= count);
		OS::get_singleton()->delay_usec(20000);
		const uint64_t t0 = OS::get_singleton()->get_ticks_usec();
		spawner->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
		const uint64_t took = OS::get_singleton()->get_ticks_usec() - t0;
		CHECK(spawner->get_predicted_node(1) == nullptr);
		int queued = 0;
		for (int i = 0; i < fw.containers[1]->get_child_count(); i++) {
			queued += fw.containers[1]->get_child(i)->is_queued_for_deletion() ? 1 : 0;
		}
		CHECK(queued >= count);
		CHECK_MESSAGE(took < 200000, vformat("Expiring %d predictions took %d us.", count, took));
	}
	SUBCASE("Inputs submitted far faster than the server consumes them") {
		MultiplayerSynchronizer *client_sync = Object::cast_to<MultiplayerSynchronizer>(fw.players[1]->get_node(NodePath("Sync")));
		MultiplayerSynchronizer *server_sync = Object::cast_to<MultiplayerSynchronizer>(fw.players[0]->get_node(NodePath("Sync")));
		for (int i = 0; i < 10000; i++) {
			client_sync->submit_input(Vector2(i % 3, 1));
			if (i % 50 == 0) {
				fw.world.poll(1);
			}
		}
		fw.world.poll(3);
		CHECK(client_sync->get_unacknowledged_input_count() <= MultiplayerSynchronizer::MAX_PENDING_INPUTS);
		CHECK(server_sync->get_pending_input_count() <= MultiplayerSynchronizer::MAX_QUEUED_INPUTS);
		int popped = 0;
		while (server_sync->pop_input().get_type() != Variant::NIL && popped < 100000) {
			popped++;
		}
		CHECK(popped <= MultiplayerSynchronizer::MAX_QUEUED_INPUTS);
		CHECK(fw.healthy(rng));
	}
	SUBCASE("A config with more watched properties than the change mask holds") {
		Ref<SceneReplicationConfig> cfg;
		cfg.instantiate();
		for (int i = 0; i < 100; i++) {
			const NodePath path(vformat(".:metadata/p%d", i));
			cfg->add_property(path);
			cfg->property_set_replication_mode(path, i % 3 == 0 ? SceneReplicationConfig::REPLICATION_MODE_ALWAYS : SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
			cfg->property_set_condition(path, SceneReplicationConfig::ReplicationCondition(i % 3));
		}
		Node3D *nodes[3];
		for (int e = 0; e < 3; e++) {
			nodes[e] = memnew(Node3D);
			nodes[e]->set_name("Wide");
			for (int i = 0; i < 100; i++) {
				nodes[e]->set_meta(vformat("p%d", i), 0);
			}
			fw.world.endpoints[e].root->add_child(nodes[e]);
			MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
			sync->set_name("Sync");
			sync->set_replication_config(cfg);
			sync->set_input_authority(fuzz_input_owner);
			nodes[e]->add_child(sync);
		}
		fw.world.poll();
		for (int round = 1; round <= 3; round++) {
			for (int i = 0; i < 100; i++) {
				nodes[0]->set_meta(vformat("p%d", i), round * 1000 + i);
			}
			for (int t = 0; t < 4; t++) {
				OS::get_singleton()->delay_usec(1500);
				fw.world.poll(1);
			}
		}
		// The first 64 watched properties and every always-synced property arrive, conditions permitting.
		int watched = 0;
		for (int i = 0; i < 100; i++) {
			const bool always = i % 3 == 0;
			const bool owner_only = i % 3 == 1;
			const bool skip_owner = i % 3 == 2;
			const int expected = 3000 + i;
			if (!always) {
				watched++;
			}
			if (!always && watched > 64) {
				continue;
			}
			CHECK_MESSAGE(int(nodes[1]->get_meta(vformat("p%d", i))) == (skip_owner ? 0 : expected), vformat("Owner, property %d", i));
			CHECK_MESSAGE(int(nodes[2]->get_meta(vformat("p%d", i))) == (owner_only ? 0 : expected), vformat("Other, property %d", i));
		}
		CHECK(fw.healthy(rng));
	}
	SUBCASE("State around the packet size limit") {
		Ref<SceneReplicationConfig> cfg;
		cfg.instantiate();
		const NodePath path(".:metadata/blob");
		cfg->add_property(path);
		cfg->property_set_replication_mode(path, SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
		Node3D *nodes[3];
		for (int e = 0; e < 3; e++) {
			nodes[e] = memnew(Node3D);
			nodes[e]->set_name("Big");
			nodes[e]->set_meta("blob", PackedByteArray());
			fw.world.endpoints[e].root->add_child(nodes[e]);
			MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
			sync->set_name("Sync");
			sync->set_replication_config(cfg);
			nodes[e]->add_child(sync);
		}
		fw.world.poll();
		const int mtu = fw.world.endpoints[0].mp->get_max_sync_packet_size();
		const int sizes[] = { 0, 1, mtu - 64, mtu - 16, mtu, mtu + 1, 65536, 1 << 20 };
		for (int size : sizes) {
			PackedByteArray blob;
			blob.resize(size);
			for (int i = 0; i < size; i++) {
				blob.write[i] = uint8_t(i * 7);
			}
			nodes[0]->set_meta("blob", blob);
			ERR_PRINT_OFF;
			for (int t = 0; t < 4; t++) {
				OS::get_singleton()->delay_usec(1500);
				fw.world.poll(1);
			}
			ERR_PRINT_ON;
			const PackedByteArray got = nodes[2]->get_meta("blob");
			if (size <= mtu - 64) {
				CHECK_MESSAGE(got == blob, vformat("A %d byte state must arrive.", size));
			}
		}
		CHECK(fw.healthy(rng));
	}
}

TEST_CASE("[Multiplayer][Netcode][Fuzz][SceneTree][Benchmark] Limits: 300 peers with every feature on" * doctest::skip()) {
	LoopbackWorld world(300, true);
	world.poll();
	Ref<SceneReplicationConfig> cfg = _make_fuzz_config();
	SceneMultiplayer *server = world.endpoints[0].mp.ptr();
	server->set_sync_bandwidth_limit(100000);
	server->set_lag_compensation_window(1.0);
	Vector<Node3D *> nodes;
	for (int n = 0; n < 300; n++) {
		for (uint32_t e = 0; e < world.endpoints.size(); e++) {
			Node3D *node = world.add_synced(e, vformat("N%d", n), cfg);
			MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(node->get_node(NodePath("Sync")));
			sync->set_input_authority(world.endpoints[1 + n % 300].peer->id);
			sync->set_relevancy_radius(100);
			if (e == 0) {
				nodes.push_back(node);
			}
		}
	}
	for (int p = 1; p <= 300; p++) {
		server->set_peer_view_node(world.endpoints[p].peer->id, nodes[p - 1]);
	}
	uint64_t total = 0;
	for (int t = 0; t < 30; t++) {
		for (int n = 0; n < nodes.size(); n++) {
			nodes[n]->set_position(Vector3(Math::sin(t * 0.1 + double(n)) * 400, 0, Math::cos(double(n)) * 400));
			Object::cast_to<MultiplayerSynchronizer>(nodes[n]->get_node(NodePath("Sync")))->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
		}
		const uint64_t t0 = OS::get_singleton()->get_ticks_usec();
		server->poll();
		total += OS::get_singleton()->get_ticks_usec() - t0;
		for (uint32_t e = 1; e < world.endpoints.size(); e++) {
			world.endpoints[e].mp->poll();
		}
	}
	MESSAGE(vformat("300 peers x 300 nodes: server poll %d us per tick.", total / 30));
}

} // namespace TestNetcodeFuzz
