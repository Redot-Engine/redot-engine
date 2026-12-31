/**************************************************************************/
/*  test_netcode_loopback.h                                               */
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

#include "tests/test_macros.h"

#include "../multiplayer_replay_peer.h"
#include "../multiplayer_spawner.h"
#include "../multiplayer_synchronizer.h"
#include "../scene_multiplayer.h"
#include "../scene_replication_config.h"

#include "core/config/engine.h"
#include "core/io/marshalls.h"
#include "core/math/random_pcg.h"
#include "core/os/os.h"
#include "core/variant/struct.h"
#include "core/variant/struct_info.h"
#include "scene/3d/node_3d.h"
#ifndef PHYSICS_3D_DISABLED
#include "scene/3d/physics/character_body_3d.h"
#include "scene/3d/physics/collision_shape_3d.h"
#include "scene/resources/3d/sphere_shape_3d.h"
#endif
#include "scene/main/multiplayer_peer.h"
#include "scene/main/scene_tree.h"
#include "scene/main/window.h"
#include "tests/test_tools.h"

#ifndef PHYSICS_2D_DISABLED
#include "scene/2d/physics/character_body_2d.h"
#include "scene/2d/physics/collision_shape_2d.h"
#include "scene/2d/physics/rigid_body_2d.h"
#include "scene/2d/physics/static_body_2d.h"
#include "scene/resources/2d/circle_shape_2d.h"
#include "servers/physics_2d/physics_server_2d.h"
#endif

#include "modules/modules_enabled.gen.h"

#ifdef MODULE_GDSCRIPT_ENABLED
#include "modules/gdscript/gdscript.h"
#endif

#ifndef _3D_DISABLED

namespace TestNetcodeLoopback {

class LoopbackMultiplayerPeer : public MultiplayerPeer {
	GDCLASS(LoopbackMultiplayerPeer, MultiplayerPeer);

	struct Packet {
		int from = 0;
		int channel = 0;
		TransferMode mode = TRANSFER_MODE_RELIABLE;
		Vector<uint8_t> data;
	};

	int target = 0;
	List<Packet> incoming;
	Vector<uint8_t> current;

protected:
	static void _bind_methods() {}

public:
	int id = 1;
	HashMap<int, LoopbackMultiplayerPeer *> links;
	uint64_t bytes_sent = 0;
	uint64_t packets_sent = 0;
	bool drop_unreliable = false;
	bool refuse_send = false;
	bool relay = false;
	Vector<uint8_t> last_sent;
	int capture_command = -1;
	Vector<uint8_t> captured;
	struct Tapped {
		int from = 0;
		int channel = 0;
		TransferMode mode = TRANSFER_MODE_RELIABLE;
		Vector<uint8_t> data;
	};
	LocalVector<Tapped> *tap = nullptr;
	LocalVector<Node *> free_on_delta; ///< Freed while sending the next on-change packet.
	Callable on_delta_sent; ///< Called once with the target peer, after the next on-change packet.
	int deltas_sent = 0;

	static void link(LoopbackMultiplayerPeer *p_a, LoopbackMultiplayerPeer *p_b) {
		p_a->links[p_b->id] = p_b;
		p_b->links[p_a->id] = p_a;
		p_a->emit_signal(SNAME("peer_connected"), p_b->id);
		p_b->emit_signal(SNAME("peer_connected"), p_a->id);
	}

	void deliver(int p_from, const uint8_t *p_buffer, int p_size, TransferMode p_mode, int p_channel) {
		ERR_FAIL_COND(p_size < 0);
		Packet p;
		p.from = p_from;
		p.mode = p_mode;
		p.channel = p_channel;
		p.data.resize(p_size);
		memcpy(p.data.ptrw(), p_buffer, p_size);
		if (tap) {
			tap->push_back({ p_from, p_channel, p_mode, p.data });
		}
		incoming.push_back(p);
	}

	virtual int get_available_packet_count() const override { return incoming.size(); }
	virtual Error get_packet(const uint8_t **r_buffer, int &r_buffer_size) override {
		ERR_FAIL_COND_V(incoming.is_empty(), ERR_UNAVAILABLE);
		current = incoming.front()->get().data;
		incoming.pop_front();
		*r_buffer = current.ptr();
		r_buffer_size = current.size();
		return OK;
	}
	virtual Error put_packet(const uint8_t *p_buffer, int p_buffer_size) override {
		ERR_FAIL_COND_V(p_buffer_size < 0, ERR_INVALID_PARAMETER);
		if (refuse_send) {
			return ERR_UNAVAILABLE;
		}
		const TransferMode mode = get_transfer_mode();
		last_sent.resize(p_buffer_size);
		memcpy(last_sent.ptrw(), p_buffer, p_buffer_size);
		if (p_buffer_size > 0 && (p_buffer[0] & SceneMultiplayer::CMD_MASK) == capture_command) {
			captured = last_sent;
		}
		if (p_buffer_size > 0 && p_buffer[0] == (SceneMultiplayer::NETWORK_COMMAND_SYNC | (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT))) {
			deltas_sent++;
			for (Node *n : free_on_delta) {
				memdelete(n);
			}
			free_on_delta.clear();
		}
		for (KeyValue<int, LoopbackMultiplayerPeer *> &E : links) {
			if (target > 0 && E.key != target) {
				continue;
			}
			if (target < 0 && E.key == -target) {
				continue;
			}
			bytes_sent += p_buffer_size;
			packets_sent++;
			if (drop_unreliable && mode != TRANSFER_MODE_RELIABLE) {
				continue;
			}
			E.value->deliver(id, p_buffer, p_buffer_size, mode, get_transfer_channel());
		}
		if (on_delta_sent.is_valid() && p_buffer_size > 0 && p_buffer[0] == (SceneMultiplayer::NETWORK_COMMAND_SYNC | (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT))) {
			const Callable callback = on_delta_sent;
			on_delta_sent = Callable();
			callback.call(target);
		}
		return OK;
	}
	virtual int get_max_packet_size() const override { return 1 << 24; }
	virtual void set_target_peer(int p_peer_id) override { target = p_peer_id; }
	virtual int get_packet_peer() const override { return incoming.is_empty() ? 0 : incoming.front()->get().from; }
	virtual TransferMode get_packet_mode() const override { return incoming.is_empty() ? TRANSFER_MODE_RELIABLE : incoming.front()->get().mode; }
	virtual int get_packet_channel() const override { return incoming.is_empty() ? 0 : incoming.front()->get().channel; }
	virtual void disconnect_peer(int p_peer, bool p_force = false) override {
		LoopbackMultiplayerPeer **other = links.getptr(p_peer);
		if (!other) {
			return;
		}
		LoopbackMultiplayerPeer *o = *other;
		links.erase(p_peer);
		o->links.erase(id);
		o->emit_signal(SNAME("peer_disconnected"), id);
		emit_signal(SNAME("peer_disconnected"), p_peer);
	}
	virtual bool is_server() const override { return id == 1; }
	virtual bool is_server_relay_supported() const override { return relay; }
	virtual void poll() override {}
	virtual void close() override {
		while (links.size()) {
			disconnect_peer(links.begin()->key);
		}
		incoming.clear();
	}
	virtual int get_unique_id() const override { return id; }
	virtual ConnectionStatus get_connection_status() const override { return CONNECTION_CONNECTED; }
};

struct LoopbackWorld {
	struct Endpoint {
		Ref<SceneMultiplayer> mp;
		Ref<LoopbackMultiplayerPeer> peer;
		Node *root = nullptr;
	};
	LocalVector<Endpoint> endpoints;

	explicit LoopbackWorld(int p_clients, bool p_relay = false) {
		GDREGISTER_CLASS(LoopbackMultiplayerPeer);
		for (int i = 0; i <= p_clients; i++) {
			Endpoint e;
			e.root = memnew(Node);
			e.root->set_name(vformat("Net%d", i));
			SceneTree::get_singleton()->get_root()->add_child(e.root);
			e.mp.instantiate();
			e.peer.instantiate();
			e.peer->id = i == 0 ? 1 : 1000 + i;
			e.peer->relay = p_relay;
			e.mp->set_multiplayer_peer(e.peer);
			SceneTree::get_singleton()->set_multiplayer(e.mp, e.root->get_path());
			endpoints.push_back(e);
		}
		for (uint32_t i = 1; i < endpoints.size(); i++) {
			LoopbackMultiplayerPeer::link(endpoints[0].peer.ptr(), endpoints[i].peer.ptr());
		}
	}

	~LoopbackWorld() {
		for (Endpoint &e : endpoints) {
			e.peer->close();
		}
		for (Endpoint &e : endpoints) {
			const NodePath path = e.root->get_path();
			memdelete(e.root);
			SceneTree::get_singleton()->set_multiplayer(Ref<MultiplayerAPI>(), path);
			e.mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
		}
	}

	Node3D *add_synced(int p_endpoint, const String &p_name, const Ref<SceneReplicationConfig> &p_config) {
		Node3D *n = memnew(Node3D);
		n->set_name(p_name);
		endpoints[p_endpoint].root->add_child(n);
		MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
		sync->set_name("Sync");
		sync->set_replication_config(p_config);
		n->add_child(sync);
		return n;
	}

	void poll(int p_rounds = 3) {
		for (int r = 0; r < p_rounds; r++) {
			for (Endpoint &e : endpoints) {
				e.mp->poll();
			}
		}
	}
};

static Ref<SceneReplicationConfig> _make_config(SceneReplicationConfig::ReplicationMode p_mode) {
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	NodePath pos(".:position");
	NodePath rot(".:rotation");
	cfg->add_property(pos);
	cfg->add_property(rot);
	cfg->property_set_replication_mode(pos, p_mode);
	cfg->property_set_replication_mode(rot, p_mode);
	return cfg;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Loopback sync reaches every client") {
	LoopbackWorld world(3);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	Vector<Node3D *> nodes;
	for (uint32_t i = 0; i < world.endpoints.size(); i++) {
		nodes.push_back(world.add_synced(i, "Player", cfg));
	}
	world.poll();
	nodes[0]->set_position(Vector3(1.5, -2, 3.25));
	nodes[0]->set_rotation(Vector3(0.1, 0.2, 0.3));
	world.poll();
	for (int i = 1; i < nodes.size(); i++) {
		CHECK(nodes[i]->get_position() == Vector3(1.5, -2, 3.25));
		CHECK(nodes[i]->get_rotation().is_equal_approx(Vector3(0.1, 0.2, 0.3)));
	}
	nodes[0]->set_position(Vector3(9, 8, 7));
	world.poll();
	for (int i = 1; i < nodes.size(); i++) {
		CHECK(nodes[i]->get_position() == Vector3(9, 8, 7));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Loopback delta reaches every client") {
	LoopbackWorld world(3);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
	Vector<Node3D *> nodes;
	for (uint32_t i = 0; i < world.endpoints.size(); i++) {
		nodes.push_back(world.add_synced(i, "Player", cfg));
	}
	world.poll();
	nodes[0]->set_position(Vector3(4, 5, 6));
	world.poll();
	for (int i = 1; i < nodes.size(); i++) {
		CHECK(nodes[i]->get_position() == Vector3(4, 5, 6));
	}
	const uint64_t before = world.endpoints[0].peer->bytes_sent;
	world.poll();
	CHECK_MESSAGE(world.endpoints[0].peer->bytes_sent == before, "Unchanged state must not be resent in on-change mode.");
	nodes[0]->set_rotation(Vector3(0, 1, 0));
	world.poll();
	for (int i = 1; i < nodes.size(); i++) {
		CHECK(nodes[i]->get_rotation().is_equal_approx(Vector3(0, 1, 0)));
		CHECK(nodes[i]->get_position() == Vector3(4, 5, 6));
	}
}

static Variant _nested_arrays(int p_depth) {
	Variant v = Array();
	for (int i = 0; i < p_depth; i++) {
		Array a;
		a.push_back(v);
		v = a;
	}
	return v;
}

TEST_CASE("[Multiplayer][Netcode] Network decoding limits nesting depth") {
	{
		int len = 0;
		ERR_PRINT_OFF;
		CHECK_MESSAGE(MultiplayerAPI::encode_and_compress_variant(_nested_arrays(MultiplayerAPI::MAX_NETWORK_VARIANT_DEPTH + 1), nullptr, len, false) != OK, "Data the receiver would reject must fail to encode.");
		ERR_PRINT_ON;
	}
	for (int depth : { MultiplayerAPI::MAX_NETWORK_VARIANT_DEPTH, 1000 }) {
		const Variant v = _nested_arrays(depth);
		int len = 0;
		Vector<uint8_t> buf;
		if (depth == MultiplayerAPI::MAX_NETWORK_VARIANT_DEPTH) {
			REQUIRE(MultiplayerAPI::encode_and_compress_variant(v, nullptr, len, false) == OK);
			buf.resize(len);
			MultiplayerAPI::encode_and_compress_variant(v, buf.ptrw(), len, false);
		} else {
			// Hand-built payload: the multiplayer encoder refuses this depth.
			REQUIRE(encode_variant(v, nullptr, len, false) == OK);
			buf.resize(len);
			encode_variant(v, buf.ptrw(), len, false);
		}
		Variant out;
		int used = 0;
		ERR_PRINT_OFF;
		const Error err = MultiplayerAPI::decode_and_decompress_variant(out, buf.ptr(), len, &used, false);
		ERR_PRINT_ON;
		if (depth == MultiplayerAPI::MAX_NETWORK_VARIANT_DEPTH) {
			CHECK(err == OK);
			int levels = 0;
			while (out.get_type() == Variant::ARRAY && Array(out).size() == 1) {
				out = Array(out)[0];
				levels++;
			}
			CHECK(levels == depth);
		} else {
			CHECK_MESSAGE(err != OK, "Deeply nested network data must be rejected.");
		}
	}
}

TEST_CASE("[Multiplayer][Netcode] Structs round-trip without object decoding") {
	StructInfoBuilder b;
	b.set_logical_type_id("Vec2");
	StructInfo::Field f;
	f.name = "x";
	f.type = Variant::STRING;
	f.is_typed = true;
	b.add_field(f);
	const Variant s = Struct(b.build());
	Array nested;
	nested.push_back(1);
	nested.push_back(s);

	for (const Variant &v : { s, Variant(nested) }) {
		int len = 0;
		REQUIRE(MultiplayerAPI::encode_and_compress_variant(v, nullptr, len, false) == OK);

		REQUIRE(encode_variant(v, nullptr, len, false) == OK);
		Vector<uint8_t> buf;
		buf.resize(len);
		encode_variant(v, buf.ptrw(), len, false);
		Variant out;
		int used = 0;
		REQUIRE(MultiplayerAPI::decode_and_decompress_variant(out, buf.ptr(), len, &used, false) == OK);
		CHECK(out.get_type() == v.get_type());
		CHECK(used == len);
	}
}

TEST_CASE("[Multiplayer][Netcode] Interpolation mode round-trips through serialization") {
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	CHECK(cfg->property_get_interpolation(NodePath(".:position")) == SceneReplicationConfig::INTERPOLATION_NONE);
	CHECK_FALSE(cfg->is_sync_interpolated());
	cfg->set("properties/1/interpolation", SceneReplicationConfig::INTERPOLATION_ANGLE);
	CHECK(int(cfg->get("properties/1/interpolation")) == SceneReplicationConfig::INTERPOLATION_ANGLE);
	CHECK(cfg->property_get_interpolation(NodePath(".:rotation")) == SceneReplicationConfig::INTERPOLATION_ANGLE);
	CHECK(cfg->is_sync_interpolated());
	CHECK(cfg->get_sync_interpolations().size() == 2);
	CHECK(cfg->get_sync_interpolations()[1] == SceneReplicationConfig::INTERPOLATION_ANGLE);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Snapshot interpolation buffers and blends remote state") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_interpolation(NodePath(".:position"), SceneReplicationConfig::INTERPOLATION_LINEAR);
	Node3D *server = world.add_synced(0, "Player", cfg);
	Node3D *client = world.add_synced(1, "Player", cfg);
	MultiplayerSynchronizer *client_sync = Object::cast_to<MultiplayerSynchronizer>(client->get_node(NodePath("Sync")));
	client_sync->set_interpolation_delay(0.5);

	world.poll();
	server->set_position(Vector3(0, 0, 0));
	world.poll();
	CHECK_MESSAGE(client->get_position() == Vector3(), "First snapshot must snap.");

	OS::get_singleton()->delay_usec(200000);
	server->set_position(Vector3(10, 0, 0));
	server->set_rotation(Vector3(0, 0.5, 0));
	world.poll(1);
	CHECK_MESSAGE(client->get_position().x < 1, "New snapshots must be delayed by the interpolation buffer.");
	CHECK_MESSAGE(client->get_rotation().is_equal_approx(Vector3(0, 0.5, 0)), "Non-interpolated properties apply immediately.");

	OS::get_singleton()->delay_usec(400000);
	world.endpoints[1].mp->poll();
	const real_t mid = client->get_position().x;
	CHECK_MESSAGE(mid > 0, "Render time between snapshots must blend.");
	CHECK_MESSAGE(mid < 10, "Render time between snapshots must blend.");

	OS::get_singleton()->delay_usec(600000);
	world.endpoints[1].mp->poll();
	CHECK(client->get_position().is_equal_approx(Vector3(10, 0, 0)));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Bandwidth limit sends by accumulated priority") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const float priorities[3] = { 4, 1, 1 };
	Node3D *server[3];
	Node3D *client[3];
	for (int i = 0; i < 3; i++) {
		server[i] = world.add_synced(0, vformat("N%d", i), cfg);
		client[i] = world.add_synced(1, vformat("N%d", i), cfg);
		Object::cast_to<MultiplayerSynchronizer>(server[i]->get_node(NodePath("Sync")))->set_replication_priority(priorities[i]);
	}
	world.poll();

	const int limit = 2000;
	world.endpoints[0].mp->set_sync_bandwidth_limit(limit);
	const uint64_t bytes_before = world.endpoints[0].peer->bytes_sent;
	const uint64_t t0 = OS::get_singleton()->get_ticks_usec();
	int updates[3] = { 0, 0, 0 };
	for (int tick = 1; tick <= 120; tick++) {
		for (int i = 0; i < 3; i++) {
			server[i]->set_position(Vector3(tick, 0, 0));
		}
		world.poll(1);
		for (int i = 0; i < 3; i++) {
			if (client[i]->get_position().x == tick) {
				updates[i]++;
			}
		}
		OS::get_singleton()->delay_usec(2000);
	}
	const double elapsed = (OS::get_singleton()->get_ticks_usec() - t0) / 1000000.0;
	const uint64_t sent = world.endpoints[0].peer->bytes_sent - bytes_before;

	CHECK_MESSAGE(updates[0] + updates[1] + updates[2] < 120, "Budget must throttle sends.");
	CHECK_MESSAGE(updates[1] > 0, "Low priority must not starve.");
	CHECK_MESSAGE(updates[2] > 0, "Low priority must not starve.");
	CHECK_MESSAGE(updates[0] > 2 * updates[1], "Higher priority must be sent more often.");
	CHECK_MESSAGE(updates[0] > 2 * updates[2], "Higher priority must be sent more often.");
	CHECK_MESSAGE(sent < limit * elapsed + 600, vformat("Sent %d bytes in %.3f s over a %d B/s budget.", (int64_t)sent, elapsed, limit));

	world.endpoints[0].mp->set_sync_bandwidth_limit(0);
	for (int i = 0; i < 3; i++) {
		server[i]->set_position(Vector3(-1, 0, 0));
	}
	world.poll(1);
	for (int i = 0; i < 3; i++) {
		CHECK_MESSAGE(client[i]->get_position().x == -1, "No limit sends everything every tick.");
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Priority distance sends closer nodes more often") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const real_t offsets[3] = { 0, 20, 200 };
	Node3D *server[3];
	Node3D *client[3];
	for (int i = 0; i < 3; i++) {
		server[i] = world.add_synced(0, vformat("N%d", i), cfg);
		client[i] = world.add_synced(1, vformat("N%d", i), cfg);
		Object::cast_to<MultiplayerSynchronizer>(server[i]->get_node(NodePath("Sync")))->set_priority_distance(10);
	}
	Node3D *viewer = memnew(Node3D);
	world.endpoints[0].root->add_child(viewer);
	world.endpoints[0].mp->set_peer_view_node(world.endpoints[1].peer->id, viewer);
	world.poll();

	world.endpoints[0].mp->set_sync_bandwidth_limit(2000);
	int updates[3] = { 0, 0, 0 };
	for (int tick = 1; tick <= 300; tick++) {
		viewer->set_position(Vector3(tick, 0, 0));
		for (int i = 0; i < 3; i++) {
			server[i]->set_position(Vector3(tick, offsets[i], 0));
		}
		world.poll(1);
		for (int i = 0; i < 3; i++) {
			if (client[i]->get_position().x == tick) {
				updates[i]++;
			}
		}
		OS::get_singleton()->delay_usec(2000);
	}
	INFO(vformat("Updates: %d, %d, %d", updates[0], updates[1], updates[2]));
	CHECK_MESSAGE(updates[0] > 2 * updates[1], "Closer nodes must be sent more often.");
	CHECK_MESSAGE(updates[1] > 2 * updates[2], "Closer nodes must be sent more often.");
	CHECK_MESSAGE(updates[2] > 0, "Distant nodes must not starve.");

	world.endpoints[0].mp->set_peer_view_node(world.endpoints[1].peer->id, nullptr);
	for (int i = 0; i < 3; i++) {
		updates[i] = 0;
	}
	for (int tick = 1000; tick < 1300; tick++) {
		for (int i = 0; i < 3; i++) {
			server[i]->set_position(Vector3(tick, offsets[i], 0));
		}
		world.poll(1);
		for (int i = 0; i < 3; i++) {
			if (client[i]->get_position().x == tick) {
				updates[i]++;
			}
		}
		OS::get_singleton()->delay_usec(2000);
	}
	INFO(vformat("Without viewer: %d, %d, %d", updates[0], updates[1], updates[2]));
	CHECK_MESSAGE(updates[2] * 2 > updates[0], "Without a view node, priority must not depend on distance.");
	CHECK_MESSAGE(updates[0] * 2 > updates[2], "Without a view node, priority must not depend on distance.");
}

static Ref<SceneReplicationConfig> _make_wide_config() {
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	NodePath scale(".:scale");
	NodePath visible(".:visible");
	cfg->add_property(scale);
	cfg->add_property(visible);
	cfg->property_set_replication_mode(scale, SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_replication_mode(visible, SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	return cfg;
}

static bool _same_state(Node3D *p_a, Node3D *p_b) {
	return p_a->get_position() == p_b->get_position() && p_a->get_rotation() == p_b->get_rotation() && p_a->get_scale() == p_b->get_scale() && p_a->is_visible() == p_b->is_visible();
}

static uint64_t _bytes_for_moving_node(bool p_compress) {
	LoopbackWorld world(1);
	world.endpoints[0].mp->set_sync_delta_compression(p_compress);
	Ref<SceneReplicationConfig> cfg = _make_wide_config();
	Node3D *server = world.add_synced(0, "Thing", cfg);
	world.add_synced(1, "Thing", cfg);
	world.poll();
	const uint64_t before = world.endpoints[0].peer->bytes_sent;
	for (int t = 0; t < 100; t++) {
		server->set_position(Vector3(t, 0, 0));
		world.poll(1);
	}
	return world.endpoints[0].peer->bytes_sent - before;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Sync delta compression sends only changed properties") {
	LoopbackWorld world(2);
	world.endpoints[0].mp->set_sync_delta_compression(true);
	Ref<SceneReplicationConfig> cfg = _make_wide_config();
	Node3D *server = world.add_synced(0, "Thing", cfg);
	Node3D *clients[2] = { world.add_synced(1, "Thing", cfg), world.add_synced(2, "Thing", cfg) };
	world.poll();

	for (int t = 0; t < 20; t++) {
		server->set_position(Vector3(t, t * 2, 0));
		if (t == 10) {
			server->set_scale(Vector3(2, 2, 2));
			server->set_visible(false);
		}
		if (t == 15) {
			server->set_scale(Vector3(1, 1, 1));
		}
		world.poll(1);
		for (Node3D *c : clients) {
			CHECK(_same_state(server, c));
		}
	}

	const uint64_t plain = _bytes_for_moving_node(false);
	const uint64_t compressed = _bytes_for_moving_node(true);
	MESSAGE(vformat("100 ticks, 4 properties, 1 changing: %d bytes plain, %d bytes compressed", (int64_t)plain, (int64_t)compressed));
	CHECK(compressed * 10 < plain * 8);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Sync delta compression survives loss in both directions") {
	LoopbackWorld world(1);
	world.endpoints[0].mp->set_sync_delta_compression(true);
	Ref<SceneReplicationConfig> cfg = _make_wide_config();
	Node3D *server = world.add_synced(0, "Thing", cfg);
	Node3D *client = world.add_synced(1, "Thing", cfg);
	world.poll();

	uint32_t rng = 12345;
	auto next = [&rng]() {
		rng = rng * 1664525u + 1013904223u;
		return rng >> 8;
	};
	for (int t = 0; t < 400; t++) {
		const uint32_t r = next();
		if (r % 3 == 0) {
			server->set_position(Vector3(next() % 7, 0, 0));
		}
		if (r % 5 == 0) {
			server->set_rotation(Vector3(0, (next() % 5) * 0.25, 0));
		}
		if (r % 11 == 0) {
			server->set_scale(Vector3(1 + next() % 3, 1, 1));
		}
		if (r % 13 == 0) {
			server->set_visible(!server->is_visible());
		}
		world.endpoints[0].peer->drop_unreliable = next() % 4 == 0;
		world.endpoints[1].peer->drop_unreliable = next() % 3 == 0;
		world.poll(1);
		if (!world.endpoints[0].peer->drop_unreliable) {
			CHECK_MESSAGE(_same_state(server, client), vformat("Diverged at tick %d.", t));
		}
	}

	// Budget-deferred sends age the baselines; visibility toggles must invalidate them.
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(server->get_node(NodePath("Sync")));
	const int client_id = world.endpoints[1].peer->id;
	world.endpoints[0].mp->set_sync_bandwidth_limit(3000);
	for (int t = 0; t < 200; t++) {
		const uint32_t r = next();
		server->set_position(Vector3(next() % 7, 0, 0));
		if (r % 4 == 0) {
			server->set_scale(Vector3(1 + next() % 3, 1, 1));
		}
		if (r % 23 == 0) {
			sync->set_visibility_for(client_id, !sync->get_visibility_for(client_id));
		}
		world.endpoints[0].peer->drop_unreliable = next() % 5 == 0;
		world.endpoints[1].peer->drop_unreliable = next() % 5 == 0;
		world.poll(1);
		OS::get_singleton()->delay_usec(5000);
	}
	world.endpoints[0].mp->set_sync_bandwidth_limit(0);
	sync->set_visibility_public(true);
	sync->set_visibility_for(client_id, true);
	world.endpoints[0].peer->drop_unreliable = false;
	world.endpoints[1].peer->drop_unreliable = false;
	world.poll(3);
	CHECK(_same_state(server, client));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Ranged precision works with sync delta compression") {
	for (int compress = 0; compress < 2; compress++) {
		LoopbackWorld world(1);
		world.endpoints[0].mp->set_sync_delta_compression(compress == 1);
		Ref<SceneReplicationConfig> cfg = _make_wide_config();
		const NodePath pos(".:position");
		const NodePath rot(".:rotation");
		cfg->property_set_precision(pos, SceneReplicationConfig::PRECISION_RANGED);
		cfg->property_set_quantization_range(pos, Vector2(-64, 64));
		cfg->property_set_quantization_bits(pos, 16);
		cfg->property_set_precision(rot, SceneReplicationConfig::PRECISION_RANGED);
		cfg->property_set_quantization_range(rot, Vector2(-Math::PI, Math::PI));
		cfg->property_set_quantization_bits(rot, 12);
		Node3D *server = world.add_synced(0, "Thing", cfg);
		Node3D *client = world.add_synced(1, "Thing", cfg);
		world.poll();

		const real_t pos_err = 128.0 / 65535 + 1e-4;
		const real_t rot_err = Math::TAU / 4095 + 1e-4;
		uint32_t rng = 999;
		auto next = [&rng]() {
			rng = rng * 1664525u + 1013904223u;
			return rng >> 8;
		};
		for (int t = 0; t < 200; t++) {
			const uint32_t r = next();
			server->set_position(Vector3((next() % 1000) * 0.1 - 50, 0.37 * (t % 9), 0));
			if (r % 3 == 0) {
				server->set_rotation(Vector3(0, (next() % 100) * 0.05 - 2.5, 0));
			}
			if (r % 7 == 0) {
				server->set_scale(Vector3(1 + next() % 3, 1, 1));
			}
			world.endpoints[0].peer->drop_unreliable = next() % 4 == 0;
			world.endpoints[1].peer->drop_unreliable = next() % 4 == 0;
			world.poll(1);
			if (!world.endpoints[0].peer->drop_unreliable) {
				const Vector3 dp = (server->get_position() - client->get_position()).abs();
				const Vector3 dr = (server->get_rotation() - client->get_rotation()).abs();
				CHECK_MESSAGE(dp[dp.max_axis_index()] <= pos_err, vformat("Position off by %s at tick %d.", dp, t));
				CHECK_MESSAGE(dr[dr.max_axis_index()] <= rot_err, vformat("Rotation off by %s at tick %d.", dr, t));
				CHECK(server->get_scale() == client->get_scale());
				CHECK(server->is_visible() == client->is_visible());
			}
		}
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Lag compensation rewinds to what the client sees") {
	LoopbackWorld world(1);
	SceneMultiplayer *server_mp = world.endpoints[0].mp.ptr();
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_interpolation(NodePath(".:position"), SceneReplicationConfig::INTERPOLATION_LINEAR);
	Node3D *server[2] = { world.add_synced(0, "A", cfg), world.add_synced(0, "B", cfg) };
	Node3D *client[2] = { world.add_synced(1, "A", cfg), world.add_synced(1, "B", cfg) };
	MultiplayerSynchronizer *client_sync = Object::cast_to<MultiplayerSynchronizer>(client[0]->get_node(NodePath("Sync")));
	Object::cast_to<MultiplayerSynchronizer>(client[1]->get_node(NodePath("Sync")))->set_interpolation_delay(0.05);
	client_sync->set_interpolation_delay(0.05);
	CHECK(server_mp->rewind(0) == 0);
	server_mp->set_lag_compensation_window(0.2);
	CHECK(client_sync->get_view_time() < 0);

	const uint64_t start = OS::get_singleton()->get_ticks_usec();
	auto pos_at = [start]() {
		return Vector3((OS::get_singleton()->get_ticks_usec() - start) / 10000.0, 0, 0);
	};
	while (OS::get_singleton()->get_ticks_usec() - start < 400000) {
		server[0]->set_position(pos_at());
		server[1]->set_position(-pos_at());
		world.poll(1);
		OS::get_singleton()->delay_usec(3000);
	}
	const Vector3 live[2] = { server[0]->get_position(), server[1]->get_position() };

	const double view = client_sync->get_view_time();
	const Vector3 seen[2] = { client[0]->get_position(), client[1]->get_position() };
	REQUIRE(view > 0);
	CHECK(server_mp->rewind(view) == 2);
	CHECK_MESSAGE(server[0]->get_position().distance_to(seen[0]) < 0.1, vformat("Rewound %s, client saw %s.", server[0]->get_position(), seen[0]));
	CHECK_MESSAGE(server[1]->get_position().distance_to(seen[1]) < 0.1, vformat("Rewound %s, client saw %s.", server[1]->get_position(), seen[1]));
	CHECK(server[0]->get_position().x < live[0].x - 2);
	server_mp->restore();
	CHECK(server[0]->get_position() == live[0]);
	CHECK(server[1]->get_position() == live[1]);

	Array exclude;
	exclude.push_back(server[1]);
	CHECK(server_mp->rewind(view, exclude) == 1);
	CHECK(server[1]->get_position() == live[1]);
	server_mp->restore();

	const double now = server_mp->get_network_time();
	server_mp->rewind(now - 0.2);
	const Vector3 oldest = server[0]->get_position();
	server_mp->rewind(now - 30);
	CHECK_MESSAGE(server[0]->get_position().distance_to(oldest) < 0.5, "Rewind must clamp to the window.");
	CHECK(server[0]->get_position().x > live[0].x - 22);
	server_mp->rewind(now + 30);
	CHECK(server[0]->get_position().distance_to(live[0]) < 0.5);
	server_mp->restore();
	CHECK(server[0]->get_position() == live[0]);

	CHECK(world.endpoints[1].mp->rewind(view) == 0);

	server_mp->rewind(view);
	ERR_PRINT_OFF;
	world.poll(1);
	ERR_PRINT_ON;
	CHECK_MESSAGE(server[0]->get_position() == live[0], "Forgotten restore must be undone at the next tick.");

	server_mp->set_lag_compensation_window(0);
	CHECK(server_mp->rewind(view) == 0);
}

struct PredictionHarness : public Object {
	Node3D *node = nullptr;
	int replays = 0;
	void replay(const Variant &p_input) {
		node->set_position(node->get_position() + Vector3(p_input, 0, 0));
		replays++;
	}
};

static MultiplayerSynchronizer *_sync_of(Node *p_node) {
	return Object::cast_to<MultiplayerSynchronizer>(p_node->get_node(NodePath("Sync")));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Client prediction reconciles with server state") {
	bool compress = false;
	SUBCASE("Plain sync") {}
	SUBCASE("Delta compression") {
		compress = true;
	}
	LoopbackWorld world(2);
	world.endpoints[0].mp->set_sync_delta_compression(compress);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const int client_id = world.endpoints[1].peer->id;
	const int other_id = world.endpoints[2].peer->id;
	Node3D *server = world.add_synced(0, "Player", cfg);
	Node3D *client = world.add_synced(1, "Player", cfg);
	Node3D *other = world.add_synced(2, "Player", cfg);
	MultiplayerSynchronizer *server_sync = _sync_of(server);
	MultiplayerSynchronizer *client_sync = _sync_of(client);
	MultiplayerSynchronizer *other_sync = _sync_of(other);
	server_sync->set_input_authority(client_id);
	client_sync->set_input_authority(client_id);
	other_sync->set_input_authority(other_id);
	PredictionHarness harness;
	harness.node = client;
	client_sync->connect("replay_input", callable_mp(&harness, &PredictionHarness::replay));
	world.poll();

	CHECK_FALSE(server_sync->is_input_authority());
	CHECK(client_sync->is_input_authority());
	ERR_PRINT_OFF;
	CHECK(server_sync->submit_input(1.0) == 0);
	ERR_PRINT_ON;
	CHECK(server_sync->pop_input().get_type() == Variant::NIL);

	uint32_t rng = 4242;
	auto next = [&rng]() {
		rng = rng * 1664525u + 1013904223u;
		return rng >> 8;
	};
	int submitted = 0;
	int processed = 0;
	for (int t = 0; t < 300; t++) {
		const bool lossy = t >= 100 && t < 200;
		world.endpoints[0].peer->drop_unreliable = lossy && next() % 4 == 0;
		world.endpoints[1].peer->drop_unreliable = lossy && next() % 4 == 0;

		CHECK(client_sync->submit_input(1.0) == submitted + 1);
		client->set_position(client->get_position() + Vector3(1, 0, 0));
		submitted++;
		other_sync->submit_input(1000.0);

		const Variant input = server_sync->pop_input();
		if (input.get_type() != Variant::NIL) {
			server->set_position(server->get_position() + Vector3(input, 0, 0));
			processed++;
		}
		if (t == 250) {
			server->set_position(server->get_position() + Vector3(0, 7, 0));
		}
		world.poll(1);
		if (t < 250) {
			CHECK_MESSAGE(client->get_position().x == submitted, vformat("Tick %d: predicted %f, submitted %d.", t, client->get_position().x, submitted));
		}
	}
	world.endpoints[0].peer->drop_unreliable = false;
	world.endpoints[1].peer->drop_unreliable = false;
	world.poll(1);
	CHECK(server_sync->get_pending_input_count() <= 8);
	while (server_sync->pop_input().get_type() != Variant::NIL) {
		server->set_position(server->get_position() + Vector3(1, 0, 0));
		processed++;
	}
	world.poll(3);
	CHECK_MESSAGE(processed == submitted, "Redundant sends must survive loss.");
	CHECK_MESSAGE(server->get_position().x == submitted, "Inputs from a peer that is not the input authority must be ignored.");
	CHECK_MESSAGE(client->get_position() == Vector3(submitted, 7, 0), "Server corrections must reach the predicted client.");
	CHECK(client_sync->get_unacknowledged_input_count() == 0);
	CHECK(harness.replays > 0);
}

#ifndef PHYSICS_2D_DISABLED
struct RigidReplayHarness : public Object {
	RigidBody2D *body = nullptr;
	int replays = 0;
	void replay(const Variant &p_input) {
		body->apply_central_impulse(Vector2(p_input, 0));
		replays++;
	}
};

static RigidBody2D *_make_rigid_2d(Node *p_parent, const String &p_name, const Ref<SceneReplicationConfig> &p_config) {
	RigidBody2D *body = memnew(RigidBody2D);
	body->set_name(p_name);
	body->set_gravity_scale(0);
	body->set_linear_damp_mode(RigidBody2D::DAMP_MODE_REPLACE);
	body->set_linear_damp(0);
	body->set_can_sleep(false);
	body->set_collision_layer(0);
	body->set_collision_mask(0);
	p_parent->add_child(body);
	if (p_config.is_valid()) {
		MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
		sync->set_name("Sync");
		sync->set_replication_config(p_config);
		body->add_child(sync);
	}
	return body;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Physics rollback replays rigid body inputs") {
	bool rollback = true;
	SUBCASE("Rollback") {}
	SUBCASE("Without rollback") {
		rollback = false;
	}
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	for (const NodePath &path : { NodePath(".:position"), NodePath(".:linear_velocity") }) {
		cfg->add_property(path);
		cfg->property_set_replication_mode(path, SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	}
	const int client_id = world.endpoints[1].peer->id;
	RigidBody2D *server = _make_rigid_2d(world.endpoints[0].root, "Ball", cfg);
	RigidBody2D *client = _make_rigid_2d(world.endpoints[1].root, "Ball", cfg);
	Node *root = SceneTree::get_singleton()->get_root();
	RigidBody2D *reference = _make_rigid_2d(root, "Reference", Ref<SceneReplicationConfig>());
	RigidBody2D *bystander = _make_rigid_2d(root, "Bystander", Ref<SceneReplicationConfig>());
	bystander->set_linear_velocity(Vector2(0, 30));
	MultiplayerSynchronizer *server_sync = Object::cast_to<MultiplayerSynchronizer>(server->get_node(NodePath("Sync")));
	MultiplayerSynchronizer *client_sync = Object::cast_to<MultiplayerSynchronizer>(client->get_node(NodePath("Sync")));
	server_sync->set_input_authority(client_id);
	client_sync->set_input_authority(client_id);
	client_sync->set_physics_rollback(rollback);
	RigidReplayHarness harness;
	harness.body = client;
	client_sync->connect("replay_input", callable_mp(&harness, &RigidReplayHarness::replay));

	PhysicsServer2D *ps = PhysicsServer2D::get_singleton();
	const real_t dt = 1.0 / Engine::get_singleton()->get_physics_ticks_per_second();
	int steps = 0;
	auto physics_tick = [&]() {
		ps->step(dt);
		ps->flush_queries();
		steps++;
	};
	world.poll();
	physics_tick();

	real_t worst = 0;
	for (int t = 0; t < 120; t++) {
		client_sync->submit_input(1.0);
		client->apply_central_impulse(Vector2(1, 0));
		reference->apply_central_impulse(Vector2(1, 0));
		const Variant input = server_sync->pop_input();
		if (input.get_type() != Variant::NIL) {
			server->apply_central_impulse(Vector2(input, 0));
		}
		physics_tick();
		world.endpoints[0].mp->poll();
		// The client only hears from the server every few ticks, so several inputs are replayed at once.
		if (t % 4 == 3) {
			world.endpoints[1].mp->poll();
			worst = MAX(worst, client->get_position().distance_to(reference->get_position()));
		}
	}

	CHECK(harness.replays > 100);
	if (rollback) {
		CHECK_MESSAGE(worst < 0.01, vformat("Replayed physics must rebuild the prediction, off by %f.", worst));
		CHECK(client->get_linear_velocity().is_equal_approx(reference->get_linear_velocity()));
	} else {
		CHECK_MESSAGE(worst > 1, "Without stepping, replayed impulses must not move the body.");
	}
	CHECK_MESSAGE(bystander->get_position().is_equal_approx(Vector2(0, 30 * dt * steps)), "Replays must not advance other bodies.");
	CHECK(bystander->get_linear_velocity() == Vector2(0, 30));
	memdelete(reference);
	memdelete(bystander);
}
#endif // PHYSICS_2D_DISABLED

#ifndef PHYSICS_2D_DISABLED
struct FreeingReplayHarness : public Object {
	Node *node = nullptr;
	int replays = 0;
	void replay(const Variant &p_input) {
		replays++;
		if (node) {
			Node *n = node;
			node = nullptr;
			memdelete(n);
		}
	}
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] Freeing the predicted node during a replay is safe") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:position"));
	cfg->property_set_replication_mode(NodePath(".:position"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const int client_id = world.endpoints[1].peer->id;
	// The synchronizer lives outside its root, so the handler can free the root while the signal is emitted.
	MultiplayerSynchronizer *syncs[2];
	for (int i = 0; i < 2; i++) {
		_make_rigid_2d(world.endpoints[i].root, "Ball", Ref<SceneReplicationConfig>());
		syncs[i] = memnew(MultiplayerSynchronizer);
		syncs[i]->set_name("BallSync");
		syncs[i]->set_root_path(NodePath("../Ball"));
		syncs[i]->set_replication_config(cfg);
		world.endpoints[i].root->add_child(syncs[i]);
		syncs[i]->set_input_authority(client_id);
	}
	syncs[1]->set_physics_rollback(true);
	FreeingReplayHarness harness;
	harness.node = world.endpoints[1].root->get_node(NodePath("Ball"));
	syncs[1]->connect("replay_input", callable_mp(&harness, &FreeingReplayHarness::replay));
	world.poll();
	for (int i = 0; i < 4; i++) {
		syncs[1]->submit_input(1.0);
	}
	world.endpoints[0].mp->poll();
	ERR_PRINT_OFF;
	world.poll();
	ERR_PRINT_ON;
	CHECK(harness.replays >= 1);
	CHECK(world.endpoints[1].root->get_node_or_null(NodePath("Ball")) == nullptr);
}
#endif // PHYSICS_2D_DISABLED

TEST_CASE("[Multiplayer][Netcode][SceneTree] Repeated inputs are sent compactly and arrive intact") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const int client_id = world.endpoints[1].peer->id;
	Node3D *server = world.add_synced(0, "Player", cfg);
	Node3D *client = world.add_synced(1, "Player", cfg);
	MultiplayerSynchronizer *server_sync = _sync_of(server);
	MultiplayerSynchronizer *client_sync = _sync_of(client);
	server_sync->set_input_authority(client_id);
	client_sync->set_input_authority(client_id);
	world.poll();

	auto sync_bytes = [&]() {
		return int64_t(Dictionary(world.endpoints[1].mp->get_peer_stats(1)["bytes_sent_by_type"])["sync"]);
	};
	uint32_t rng = 99;
	Vector<Variant> submitted;
	Vector<Variant> received;
	int64_t bytes[2] = {};
	for (int phase = 0; phase < 2; phase++) {
		const int64_t before = sync_bytes();
		for (int t = 0; t < 120; t++) {
			rng = rng * 1664525u + 1013904223u;
			world.endpoints[1].peer->drop_unreliable = (rng >> 8) % 5 == 0;
			const Variant input = phase == 0 ? Variant(Vector2(t / 7, 1)) : Variant(Vector2(t, 1));
			client_sync->submit_input(input);
			submitted.push_back(input);
			Variant got = server_sync->pop_input();
			while (got.get_type() != Variant::NIL) {
				received.push_back(got);
				got = server_sync->pop_input();
			}
			world.poll(1);
		}
		bytes[phase] = sync_bytes() - before;
	}
	world.endpoints[1].peer->drop_unreliable = false;
	client_sync->submit_input(Vector2());
	submitted.push_back(Vector2());
	world.poll(3);
	Variant got = server_sync->pop_input();
	while (got.get_type() != Variant::NIL) {
		received.push_back(got);
		got = server_sync->pop_input();
	}
	CHECK(received == submitted);
	CHECK_MESSAGE(bytes[0] * 4 < bytes[1] * 3, vformat("Repeated inputs: %d bytes, distinct inputs: %d bytes.", bytes[0], bytes[1]));
}

TEST_CASE("[Multiplayer][Netcode] Adaptive input buffer absorbs jitter and drains backlog") {
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	uint32_t rng = 777;
	auto next = [&rng]() {
		rng = rng * 1664525u + 1013904223u;
		return rng >> 8;
	};

	SUBCASE("Jitter") {
		double depth[2] = {};
		int starved[2] = {};
		for (int adaptive = 0; adaptive < 2; adaptive++) {
			rng = 777;
			sync->set_adaptive_input_buffer(adaptive);
			sync->clear_inputs();
			uint32_t delivered = 0;
			int hold = 0;
			int last = 0;
			for (int t = 0; t < 6000; t++) {
				if (hold == 0 && next() % 100 < 2) {
					hold = 6;
				}
				if (hold > 0) {
					hold--;
				} else {
					const uint32_t frontier = MAX(0, t + 1 - int(next() % 3));
					while (delivered < frontier) {
						delivered++;
						sync->queue_input(delivered, int(delivered));
					}
				}
				const Variant input = sync->pop_input();
				if (input.get_type() != Variant::NIL) {
					CHECK(int(input) > last);
					last = input;
				}
				if (t >= 1000) {
					starved[adaptive] += input.get_type() == Variant::NIL;
					depth[adaptive] += double(delivered - sync->get_last_processed_input()) / 5000.0;
				}
			}
		}
		CHECK_MESSAGE(depth[1] < depth[0] * 0.5, "Adaptive buffer must keep less input latency.");
		CHECK_MESSAGE(starved[1] < 5000 * 0.02 * 6, "Adaptive buffer starves at most during loss bursts.");
		CHECK(sync->get_input_buffer_target() >= 2);
	}

	SUBCASE("Backlog") {
		sync->set_adaptive_input_buffer(true);
		uint32_t seq = 0;
		for (int i = 0; i < 20; i++) {
			sync->queue_input(++seq, 0);
		}
		for (int t = 0; t < 64 * 30; t++) {
			sync->queue_input(++seq, 0);
			sync->pop_input();
		}
		CHECK(sync->get_pending_input_count() <= 2);
		CHECK(sync->get_input_buffer_target() == 1);
		CHECK(sync->get_last_processed_input() == seq - sync->get_pending_input_count());
	}

	SUBCASE("Disabled keeps every input") {
		uint32_t seq = 0;
		for (int i = 0; i < 20; i++) {
			sync->queue_input(++seq, 0);
		}
		for (int t = 0; t < 64 * 30; t++) {
			sync->queue_input(++seq, 0);
			sync->pop_input();
		}
		CHECK(sync->get_pending_input_count() == 20);
	}
	memdelete(sync);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Input time scale keeps the server input queue short") {
	bool slow_server = true;
	SUBCASE("Client ahead of server") {}
	SUBCASE("Client behind server") {
		slow_server = false;
	}
	for (int dilate = 0; dilate < 2; dilate++) {
		LoopbackWorld world(1);
		Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
		const int client_id = world.endpoints[1].peer->id;
		Node3D *server = world.add_synced(0, "Player", cfg);
		Node3D *client = world.add_synced(1, "Player", cfg);
		MultiplayerSynchronizer *server_sync = _sync_of(server);
		MultiplayerSynchronizer *client_sync = _sync_of(client);
		server_sync->set_input_authority(client_id);
		client_sync->set_input_authority(client_id);
		world.poll();

		const double client_rate = slow_server ? 1.0 : 0.975;
		double input_time = 0;
		int max_late_queue = 0;
		int late_starved = 0;
		for (int t = 0; t < 3000; t++) {
			input_time += client_rate * (dilate ? client_sync->get_input_time_scale() : 1.0);
			while (input_time >= 1.0) {
				input_time -= 1.0;
				client_sync->submit_input(1.0);
			}
			if (!slow_server || t % 40 != 0) {
				const bool starved = server_sync->pop_input().get_type() == Variant::NIL;
				late_starved += t >= 1500 && starved;
			}
			world.poll(1);
			if (t >= 1500) {
				max_late_queue = MAX(max_late_queue, server_sync->get_pending_input_count());
			}
		}
		if (slow_server && dilate) {
			CHECK_MESSAGE(max_late_queue <= 4, vformat("Queue reached %d inputs with time dilation.", max_late_queue));
			CHECK(client_sync->get_input_time_scale() < 1.0);
		} else if (slow_server) {
			CHECK_MESSAGE(max_late_queue > 20, vformat("Queue only reached %d inputs without time dilation.", max_late_queue));
			CHECK(client_sync->get_input_buffer_offset() > 2);
		} else if (dilate) {
			CHECK_MESSAGE(late_starved < 10, vformat("Server starved %d times with time dilation.", late_starved));
			CHECK(client_sync->get_input_time_scale() > 1.0);
		} else {
			CHECK_MESSAGE(late_starved > 25, vformat("Server only starved %d times without time dilation.", late_starved));
			CHECK(client_sync->get_input_buffer_offset() < 0);
		}
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Prediction corrections are smoothed on the visual node") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const int client_id = world.endpoints[1].peer->id;
	Node3D *server = world.add_synced(0, "Player", cfg);
	Node3D *client = world.add_synced(1, "Player", cfg);
	Node3D *visual = memnew(Node3D);
	visual->set_name("Visual");
	visual->set_position(Vector3(0, 1, 0));
	client->add_child(visual);
	MultiplayerSynchronizer *client_sync = _sync_of(client);
	_sync_of(server)->set_input_authority(client_id);
	client_sync->set_input_authority(client_id);
	client_sync->set_correction_node(NodePath("../Visual"));
	client_sync->set_correction_smoothing(0.1);
	world.poll(2);
	CHECK_FALSE(client_sync->is_correcting());

	server->set_position(Vector3(4, 0, 0));
	world.poll(1);
	CHECK_MESSAGE(client->get_position() == Vector3(4, 0, 0), "Simulation state must be corrected immediately.");
	CHECK(client_sync->is_correcting());
	CHECK(visual->get_global_position().distance_to(Vector3(0, 1, 0)) < 0.1);

	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	CHECK(client_sync->process_correction(now + 33000));
	const real_t offset = visual->get_position().x;
	CHECK(offset < -1);
	CHECK(offset > -4);
	CHECK(visual->get_position().y == doctest::Approx(1));

	server->set_position(Vector3(5, 0, 0));
	world.poll(1);
	CHECK_MESSAGE(visual->get_position().x == doctest::Approx(offset - 1).epsilon(0.02), "A new correction must keep the remaining offset.");

	CHECK_FALSE(client_sync->process_correction(now + 2000000));
	CHECK_FALSE(client_sync->is_correcting());
	CHECK(visual->get_position() == Vector3(0, 1, 0));

	client_sync->set_correction_snap_distance(5);
	server->set_position(Vector3(25, 0, 0));
	world.poll(1);
	CHECK(client->get_position() == Vector3(25, 0, 0));
	CHECK_MESSAGE(visual->get_position() == Vector3(0, 1, 0), "Corrections past the snap distance must not be smoothed.");
	CHECK_FALSE(client_sync->is_correcting());

	server->set_position(Vector3(24, 0, 0));
	world.poll(1);
	CHECK(client_sync->is_correcting());
	client_sync->set_correction_smoothing(0);
	CHECK(visual->get_position() == Vector3(0, 1, 0));
	CHECK_FALSE(client_sync->is_correcting());
}

struct AuthSink : public Object {
	void on_auth(int p_peer, const PackedByteArray &p_data) {}
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] Authenticating peers are capped") {
	LoopbackWorld world(0);
	AuthSink sink;
	world.endpoints[0].mp->set_auth_callback(callable_mp(&sink, &AuthSink::on_auth));
	world.endpoints[0].mp->set_max_auth_pending(2);
	Vector<Ref<LoopbackMultiplayerPeer>> clients;
	for (int i = 0; i < 3; i++) {
		Ref<LoopbackMultiplayerPeer> c;
		c.instantiate();
		c->id = 2000 + i;
		LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), c.ptr());
		clients.push_back(c);
	}
	CHECK(world.endpoints[0].mp->get_authenticating_peer_ids().size() == 2);
	CHECK(clients[0]->links.has(1));
	CHECK(clients[1]->links.has(1));
	CHECK_FALSE_MESSAGE(clients[2]->links.has(1), "Peers past the limit must be disconnected.");

	world.endpoints[0].mp->disconnect_peer(clients[0]->id);
	Ref<LoopbackMultiplayerPeer> late;
	late.instantiate();
	late->id = 2100;
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), late.ptr());
	CHECK_MESSAGE(late->links.has(1), "A freed slot must admit a new peer.");
	for (Ref<LoopbackMultiplayerPeer> &c : clients) {
		c->close();
	}
	late->close();
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Malformed RPC arguments do not invoke the method") {
	LoopbackWorld world(1);
	world.poll();
	Dictionary rpc_cfg;
	rpc_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_ANY_PEER;
	Node *targets[2];
	for (int i = 0; i < 2; i++) {
		targets[i] = memnew(Node);
		targets[i]->set_name("Target");
		targets[i]->rpc_config("set_meta", rpc_cfg);
		world.endpoints[i].root->add_child(targets[i]);
	}
	world.poll();
	targets[1]->rpc_id(1, "set_meta", "k", 1);
	world.poll();
	CHECK(int(targets[0]->get_meta("k", 0)) == 1);

	targets[1]->rpc_id(1, "set_meta", "k", 7);
	const Vector<uint8_t> packet = world.endpoints[1].peer->last_sent;
	world.poll();
	CHECK(int(targets[0]->get_meta("k", 0)) == 7);

	targets[0]->set_meta("k", 5);
	ERR_PRINT_OFF;
	world.endpoints[0].peer->deliver(world.endpoints[1].peer->id, packet.ptr(), packet.size() - 1, MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
	world.poll();
	ERR_PRINT_ON;
	CHECK(int(targets[0]->get_meta("k", 0)) == 5);

	world.endpoints[0].peer->deliver(world.endpoints[1].peer->id, packet.ptr(), packet.size(), MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
	world.poll();
	CHECK(int(targets[0]->get_meta("k", 0)) == 7);
}

static Vector<Node *> _make_rpc_targets(LoopbackWorld &p_world) {
	Dictionary rpc_cfg;
	rpc_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_ANY_PEER;
	Vector<Node *> targets;
	for (uint32_t i = 0; i < p_world.endpoints.size(); i++) {
		Node *t = memnew(Node);
		t->set_name("Target");
		t->rpc_config("set_meta", rpc_cfg);
		p_world.endpoints[i].root->add_child(t);
		targets.push_back(t);
	}
	p_world.poll();
	return targets;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Native RPCs with the wrong number of arguments are rejected") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	ERR_PRINT_OFF;
	targets[1]->rpc_id(1, "set_meta", "few");
	targets[1]->rpc_id(1, "set_meta", "many", 1, 2, 3);
	world.poll();
	ERR_PRINT_ON;
	CHECK_FALSE(targets[0]->has_meta("few"));
	CHECK_FALSE(targets[0]->has_meta("many"));
	targets[1]->rpc_id(1, "set_meta", "ok", 7);
	world.poll();
	CHECK(int(targets[0]->get_meta("ok", 0)) == 7);

	Dictionary rpc_cfg;
	rpc_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_ANY_PEER;
	for (Node *t : targets) {
		t->rpc_config("add_to_group", rpc_cfg);
		t->rpc_config("call", rpc_cfg);
	}
	targets[1]->rpc_id(1, "add_to_group", "defaulted");
	targets[1]->rpc_id(1, "call", "set_meta", "vararg", 9);
	world.poll();
	CHECK_MESSAGE(targets[0]->is_in_group("defaulted"), "Defaulted arguments may be omitted.");
	CHECK_MESSAGE(int(targets[0]->get_meta("vararg", 0)) == 9, "Vararg methods take any number of arguments.");
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] RPCs return the transport's send error") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	world.endpoints[1].peer->refuse_send = true;
	ERR_PRINT_OFF;
	const Error err = targets[1]->rpc_id(1, "set_meta", "refused", 1);
	ERR_PRINT_ON;
	world.endpoints[1].peer->refuse_send = false;
	CHECK(err == ERR_UNAVAILABLE);
	CHECK(targets[1]->rpc_id(1, "set_meta", "sent", 1) == OK);
}

#ifdef MODULE_GDSCRIPT_ENABLED
TEST_CASE("[Multiplayer][Netcode][SceneTree] RPCs to script methods that shadow native ones use the script's arguments") {
	GDScriptLanguage::get_singleton()->init();
	LoopbackWorld world(1);
	world.poll();
	Ref<GDScript> script;
	script.instantiate();
	script->set_source_code("extends Node\n@warning_ignore(\"native_method_override\")\nfunc set_meta(p_name: StringName, p_value: Variant = 5) -> void:\n\tsuper.set_meta(p_name, p_value)\n");
	REQUIRE(script->reload() == OK);
	Vector<Node *> targets = _make_rpc_targets(world);
	for (Node *t : targets) {
		t->set_script(script);
	}
	targets[1]->rpc_id(1, "set_meta", "defaulted");
	world.poll();
	CHECK(int(targets[0]->get_meta("defaulted", 0)) == 5);
	for (Node *t : targets) {
		t->set_script(Variant());
	}
	script.unref();
	GDScriptLanguage::get_singleton()->finish();
}
#endif // MODULE_GDSCRIPT_ENABLED

TEST_CASE("[Multiplayer][Netcode][SceneTree] Changing rpc_config at runtime takes effect") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	targets[1]->rpc_id(1, "set_meta", "k", 1);
	world.poll();
	CHECK(int(targets[0]->get_meta("k", 0)) == 1);

	Dictionary authority_cfg;
	authority_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_AUTHORITY;
	targets[0]->rpc_config("set_meta", authority_cfg);
	targets[1]->rpc_id(1, "set_meta", "k", 2);
	ERR_PRINT_OFF;
	world.poll();
	ERR_PRINT_ON;
	CHECK(int(targets[0]->get_meta("k", 0)) == 1);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] RPC paths cannot leave the multiplayer root") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	targets[1]->rpc_id(1, "set_meta", "k", 3);
	const Vector<uint8_t> packet = world.endpoints[1].peer->last_sent;
	world.poll();
	CHECK(int(targets[0]->get_meta("k", 0)) == 3);

	const uint32_t node_target = decode_uint32(packet.ptr() + 1);
	REQUIRE((node_target & 0x80000000) != 0);
	const int path_ofs = node_target & 0x7FFFFFFF;
	REQUIRE(path_ofs < packet.size());
	for (const String &path : { String("../Net1/Target"), String("/root/Net1/Target") }) {
		Vector<uint8_t> crafted = packet.slice(0, path_ofs);
		const CharString cs = path.utf8();
		for (int i = 0; i <= cs.length(); i++) {
			crafted.push_back(cs.get_data()[i]);
		}
		ERR_PRINT_OFF;
		world.endpoints[0].peer->deliver(world.endpoints[1].peer->id, crafted.ptr(), crafted.size(), MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
		world.poll();
		ERR_PRINT_ON;
		CHECK_FALSE(targets[1]->has_meta("k"));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relay bandwidth limit drops excess relayed traffic") {
	LoopbackWorld world(2, true);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	const int other = world.endpoints[2].peer->id;
	String big;
	for (int i = 0; i < 600; i++) {
		big += "x";
	}

	world.endpoints[0].mp->set_relay_bandwidth_limit(1000);
	ERR_PRINT_OFF;
	for (int i = 0; i < 5; i++) {
		targets[1]->rpc_id(other, "set_meta", vformat("k%d", i), big);
	}
	world.poll();
	ERR_PRINT_ON;
	int received = 0;
	for (int i = 0; i < 5; i++) {
		received += targets[2]->has_meta(vformat("k%d", i)) ? 1 : 0;
	}
	CHECK(received == 2);

	world.endpoints[0].mp->set_relay_bandwidth_limit(0);
	for (int i = 0; i < 5; i++) {
		targets[1]->rpc_id(other, "set_meta", vformat("j%d", i), big);
	}
	world.poll();
	received = 0;
	for (int i = 0; i < 5; i++) {
		received += targets[2]->has_meta(vformat("j%d", i)) ? 1 : 0;
	}
	CHECK(received == 5);

	world.endpoints[0].mp->set_relay_bandwidth_limit(1000);
	world.poll();
	uint8_t flood[SceneMultiplayer::SYS_CMD_SIZE + 1] = {};
	flood[0] = SceneMultiplayer::NETWORK_COMMAND_SYS;
	flood[1] = SceneMultiplayer::SYS_COMMAND_RELAY;
	encode_uint32(9999, &flood[2]);
	world.endpoints[1].peer->set_target_peer(1);
	for (int i = 0; i < 40; i++) {
		world.endpoints[1].peer->put_packet(flood, sizeof(flood));
	}
	ERR_PRINT_OFF;
	targets[1]->rpc_id(other, "set_meta", "after_flood", 1);
	world.poll();
	ERR_PRINT_ON;
	CHECK_FALSE_MESSAGE(targets[2]->has_meta("after_flood"), "Relay packets to missing peers must count against the budget.");
}

static int test_spawn_calls = 0;
static Node *_test_spawn_node(const Variant &p_data) {
	test_spawn_calls++;
	return memnew(Node);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Spawn receive rejects replays, bad sizes and limit overflow") {
	LoopbackWorld world(1);
	world.poll();
	test_spawn_calls = 0;
	MultiplayerSpawner *spawners[2];
	Node *containers[2];
	for (int i = 0; i < 2; i++) {
		containers[i] = memnew(Node);
		containers[i]->set_name("Spawned");
		world.endpoints[i].root->add_child(containers[i]);
		spawners[i] = memnew(MultiplayerSpawner);
		spawners[i]->set_name("Spawner");
		spawners[i]->set_spawn_function(callable_mp_static(&_test_spawn_node));
		containers[i]->add_child(spawners[i]);
		spawners[i]->set_spawn_path(NodePath(".."));
	}
	spawners[1]->set_spawn_limit(2);
	world.poll();

	LoopbackMultiplayerPeer *server_peer = world.endpoints[0].peer.ptr();
	LoopbackMultiplayerPeer *client_peer = world.endpoints[1].peer.ptr();
	const int server_id = server_peer->id;
	server_peer->capture_command = SceneMultiplayer::NETWORK_COMMAND_SPAWN;
	Node *first = spawners[0]->spawn(0);
	world.poll();
	REQUIRE(server_peer->captured.size() > 18);
	CHECK(containers[1]->get_child_count() == 2);
	CHECK(test_spawn_calls == 2);

	const Vector<uint8_t> packet = server_peer->captured;
	Vector<uint8_t> renamed = packet;
	const uint32_t name_end = 18 + decode_uint32(packet.ptr() + 10) * 4 + decode_uint32(packet.ptr() + 14);
	REQUIRE(name_end <= uint32_t(packet.size()));
	renamed.write[name_end - 1] = 'x';
	ERR_PRINT_OFF;
	client_peer->deliver(server_id, packet.ptr(), packet.size(), MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
	client_peer->deliver(server_id, renamed.ptr(), renamed.size(), MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
	world.poll();

	Vector<uint8_t> wrapped = packet;
	encode_uint32(0x40000000, wrapped.ptrw() + 10);
	client_peer->deliver(server_id, wrapped.ptr(), wrapped.size(), MultiplayerPeer::TRANSFER_MODE_RELIABLE, 0);
	world.poll();
	ERR_PRINT_ON;
	CHECK(containers[1]->get_child_count() == 2);
	CHECK(test_spawn_calls == 2);

	spawners[0]->spawn(0);
	ERR_PRINT_OFF;
	spawners[0]->spawn(0);
	world.poll();
	ERR_PRINT_ON;
	CHECK(containers[1]->get_child_count() == 3);
	CHECK(test_spawn_calls == 5);

	containers[0]->remove_child(first);
	memdelete(first);
	world.poll();
	CHECK(containers[1]->get_child_count() == 2);
	spawners[0]->spawn(0);
	world.poll();
	CHECK(containers[1]->get_child_count() == 3);
	CHECK(test_spawn_calls == 7);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Network simulation delays received packets") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	SceneMultiplayer *client = world.endpoints[1].mp.ptr();
	client->set_simulated_latency(0.05);
	targets[0]->rpc_id(world.endpoints[1].peer->id, "set_meta", "k", 1);
	world.poll();
	CHECK_FALSE(targets[1]->has_meta("k"));
	OS::get_singleton()->delay_usec(60000);
	world.poll();
	CHECK(int(targets[1]->get_meta("k", 0)) == 1);

	client->set_simulated_latency(0);
	OS::get_singleton()->delay_usec(10000);
	world.poll(10);
	const double rtt_before = client->get_peer_rtt(1);
	client->set_ping_interval(0.001);
	client->set_simulated_latency(0.03);
	world.endpoints[0].mp->set_simulated_latency(0.03);
	for (int i = 0; i < 60; i++) {
		OS::get_singleton()->delay_usec(10000);
		world.poll();
	}
	CHECK(client->get_peer_rtt(1) >= 0.055);
	CHECK(rtt_before < 0.06);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Network simulation drops only unreliable packets") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	Dictionary unreliable_cfg;
	unreliable_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_ANY_PEER;
	unreliable_cfg["transfer_mode"] = MultiplayerPeer::TRANSFER_MODE_UNRELIABLE;
	Node *lossy[2];
	for (int i = 0; i < 2; i++) {
		lossy[i] = memnew(Node);
		lossy[i]->set_name("Lossy");
		lossy[i]->rpc_config("set_meta", unreliable_cfg);
		world.endpoints[i].root->add_child(lossy[i]);
	}
	world.poll();
	lossy[0]->rpc_id(world.endpoints[1].peer->id, "set_meta", "k", 1);
	world.poll();
	REQUIRE(int(lossy[1]->get_meta("k", 0)) == 1);

	world.endpoints[1].mp->set_simulated_packet_loss(1.0);
	for (int i = 0; i < 20; i++) {
		lossy[0]->rpc_id(world.endpoints[1].peer->id, "set_meta", "k", 2);
	}
	targets[0]->rpc_id(world.endpoints[1].peer->id, "set_meta", "reliable", 1);
	world.poll();
	CHECK(int(lossy[1]->get_meta("k", 0)) == 1);
	CHECK(int(targets[1]->get_meta("reliable", 0)) == 1);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Network simulation keeps reliable packets in order under jitter") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	world.endpoints[1].mp->set_simulated_jitter(0.03);
	const int count = 40;
	for (int i = 1; i <= count; i++) {
		targets[0]->rpc_id(world.endpoints[1].peer->id, "set_meta", "k", i);
	}
	world.poll();
	int last = 0;
	bool ordered = true;
	for (int r = 0; r < 50 && last < count; r++) {
		OS::get_singleton()->delay_usec(1000);
		world.endpoints[1].mp->poll();
		const int value = targets[1]->get_meta("k", 0);
		ordered = ordered && value >= last;
		last = value;
	}
	CHECK(ordered);
	CHECK(last == count);
}

#ifdef MODULE_ENET_ENABLED
TEST_CASE("[Multiplayer][Netcode][SceneTree] Unique ID queries after the peer closed do not error") {
	// Created by name: ENet headers must not be included here (see modules/enet/tests).
	Ref<MultiplayerPeer> peer = Object::cast_to<MultiplayerPeer>(ClassDB::instantiate("ENetMultiplayerPeer"));
	REQUIRE(peer.is_valid());
	REQUIRE(int(peer->call("create_client", "127.0.0.1", 9)) == OK);
	Ref<SceneMultiplayer> mp;
	mp.instantiate();
	mp->set_multiplayer_peer(peer);
	peer->close();
	ErrorDetector ed;
	CHECK(mp->get_unique_id() == 0);
	CHECK_FALSE(ed.has_error);
	mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
}
#endif

TEST_CASE("[Multiplayer][Netcode][SceneTree] Peer stats count traffic by type") {
	LoopbackWorld world(1);
	world.poll();
	Vector<Node *> targets = _make_rpc_targets(world);
	const int client_id = world.endpoints[1].peer->id;
	for (int i = 0; i < 10; i++) {
		targets[0]->rpc_id(client_id, "set_meta", "k", i);
	}
	world.poll();
	const Dictionary s = world.endpoints[0].mp->get_peer_stats(client_id);
	const Dictionary c = world.endpoints[1].mp->get_peer_stats(1);
	const int64_t rpc_sent = Dictionary(s["bytes_sent_by_type"])["rpc"];
	CHECK(rpc_sent > 0);
	CHECK(rpc_sent == int64_t(Dictionary(c["bytes_received_by_type"])["rpc"]));
	CHECK(int64_t(Dictionary(c["bytes_sent_by_type"])["path"]) > 0);
	CHECK(int64_t(s["packets_sent"]) >= 10);
	CHECK(int64_t(c["packets_received"]) >= 10);
	CHECK(int64_t(s["bytes_sent"]) >= rpc_sent);
	CHECK(world.endpoints[0].mp->get_peer_stats(12345).is_empty());
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Peer stats estimate packet loss and rates") {
	LoopbackWorld world(1);
	SceneMultiplayer *server = world.endpoints[0].mp.ptr();
	SceneMultiplayer *client = world.endpoints[1].mp.ptr();
	server->set_ping_interval(0.01);
	client->set_ping_interval(0.01);
	world.poll();
	for (int i = 0; i < 40; i++) {
		OS::get_singleton()->delay_usec(10000);
		world.poll();
	}
	CHECK(double(client->get_peer_stats(1)["packet_loss"]) == 0.0);

	server->set_simulated_packet_loss(1.0);
	for (int i = 0; i < 70; i++) {
		OS::get_singleton()->delay_usec(10000);
		world.poll();
	}
	const Dictionary c = client->get_peer_stats(1);
	CHECK(double(c["packet_loss"]) > 0.5);
	CHECK(double(c["bytes_sent_per_second"]) > 0.0);
	CHECK(double(c["packets_sent_per_second"]) > 0.0);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Ping measures RTT and syncs network time") {
	LoopbackWorld world(2);
	world.poll(4);
	SceneMultiplayer *server = world.endpoints[0].mp.ptr();
	SceneMultiplayer *client = world.endpoints[1].mp.ptr();
	CHECK(server->is_network_time_synced());
	CHECK(client->is_network_time_synced());
	CHECK(client->get_peer_rtt(1) >= 0);
	CHECK(server->get_peer_rtt(world.endpoints[1].peer->id) >= 0);
	CHECK(server->get_peer_rtt(world.endpoints[2].peer->id) >= 0);
	CHECK(client->get_peer_rtt(12345) < 0);
	CHECK(Math::abs(client->get_network_time() - server->get_network_time()) < 0.05);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relevancy radius culls distant peers with hysteresis") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	Node3D *server = world.add_synced(0, "Thing", cfg);
	Node3D *client = world.add_synced(1, "Thing", cfg);
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(server->get_node(NodePath("Sync")));
	sync->set_relevancy_radius(10);

	Node3D *viewer = memnew(Node3D);
	world.endpoints[0].root->add_child(viewer);
	const int client_id = world.endpoints[1].peer->id;
	world.endpoints[0].mp->set_peer_view_node(client_id, viewer);
	CHECK(world.endpoints[0].mp->get_peer_view_node(client_id) == viewer);

	CHECK_FALSE_MESSAGE(sync->is_visible_to(0), "Relevancy must force per-peer evaluation.");

	viewer->set_position(Vector3(100, 0, 0));
	sync->update_visibility(0);
	server->set_position(Vector3(1, 2, 3));
	world.poll();
	CHECK_MESSAGE(client->get_position() == Vector3(), "Out-of-range peer must not receive state.");

	viewer->set_position(Vector3(5, 0, 0));
	sync->update_visibility(0);
	world.poll();
	CHECK(client->get_position() == Vector3(1, 2, 3));

	viewer->set_position(Vector3(10.5, 0, 0));
	CHECK_MESSAGE(sync->is_visible_to(client_id), "Hysteresis keeps a relevant peer slightly past the radius.");
	viewer->set_position(Vector3(12, 0, 0));
	CHECK_FALSE(sync->is_visible_to(client_id));
	viewer->set_position(Vector3(10.5, 0, 0));
	CHECK_FALSE_MESSAGE(sync->is_visible_to(client_id), "Re-entry requires the plain radius.");

	world.endpoints[0].mp->set_peer_view_node(client_id, nullptr);
	CHECK_MESSAGE(sync->is_visible_to(client_id), "No view node means relevant.");
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relevancy grid matches distance checks") {
	const int clients = 3;
	const int node_count = 60;
	const real_t radius = 30;
	LoopbackWorld world(clients);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	RandomPCG rng(42);
	Vector<Node3D *> server_nodes;
	Vector<MultiplayerSynchronizer *> syncs;
	Vector<Vector<Node3D *>> client_nodes;
	client_nodes.resize(clients + 1);
	for (int n = 0; n < node_count; n++) {
		const String name = vformat("R%d", n);
		Node3D *node = world.add_synced(0, name, cfg);
		MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(node->get_node(NodePath("Sync")));
		sync->set_relevancy_radius(radius);
		server_nodes.push_back(node);
		syncs.push_back(sync);
		for (int c = 1; c <= clients; c++) {
			client_nodes.write[c].push_back(world.add_synced(c, name, cfg));
		}
	}
	Vector<Node3D *> viewers;
	for (int c = 1; c < clients; c++) {
		Node3D *viewer = memnew(Node3D);
		world.endpoints[0].root->add_child(viewer);
		world.endpoints[0].mp->set_peer_view_node(world.endpoints[c].peer->id, viewer);
		viewers.push_back(viewer);
	}
	world.poll();

	int checked_in = 0;
	int checked_out = 0;
	for (int f = 0; f < 40; f++) {
		for (Node3D *viewer : viewers) {
			viewer->set_position(Vector3(rng.random(-100.0f, 100.0f), rng.random(-10.0f, 10.0f), rng.random(-100.0f, 100.0f)));
		}
		for (int n = 0; n < node_count; n++) {
			server_nodes[n]->set_position(Vector3(rng.random(-100.0f, 100.0f), rng.random(-10.0f, 10.0f), rng.random(-100.0f, 100.0f)));
		}
		for (MultiplayerSynchronizer *sync : syncs) {
			sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
		}
		world.poll();
		for (int n = 0; n < node_count; n++) {
			const Vector3 pos = server_nodes[n]->get_position();
			for (int c = 1; c <= clients; c++) {
				const bool received = client_nodes[c][n]->get_position() == pos;
				if (c == clients) {
					CHECK_MESSAGE(received, "A peer without a view node always receives state.");
					continue;
				}
				const real_t dist = viewers[c - 1]->get_position().distance_to(pos);
				if (dist <= radius) {
					CHECK(received);
					checked_in++;
				} else if (dist > radius * 1.1f) {
					CHECK_FALSE(received);
					checked_out++;
				}
			}
		}
	}
	CHECK(checked_in > 50);
	CHECK(checked_out > 1000);
	CHECK_MESSAGE(syncs[0]->is_fast_relevancy_synced(), "Public relevancy-only synchronizers use the grid.");
}

static Node *_test_spawn_relevant(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(_make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS));
	sync->set_relevancy_radius(10);
	node->add_child(sync);
	return node;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relevancy spawns and despawns through the grid") {
	LoopbackWorld world(1);
	world.poll();
	MultiplayerSpawner *spawners[2];
	Node *containers[2];
	for (int i = 0; i < 2; i++) {
		containers[i] = memnew(Node);
		containers[i]->set_name("Spawned");
		world.endpoints[i].root->add_child(containers[i]);
		spawners[i] = memnew(MultiplayerSpawner);
		spawners[i]->set_name("Spawner");
		spawners[i]->set_spawn_function(callable_mp_static(&_test_spawn_relevant));
		containers[i]->add_child(spawners[i]);
		spawners[i]->set_spawn_path(NodePath(".."));
	}
	Node3D *viewer = memnew(Node3D);
	world.endpoints[0].root->add_child(viewer);
	viewer->set_position(Vector3(100, 0, 0));
	world.endpoints[0].mp->set_peer_view_node(world.endpoints[1].peer->id, viewer);
	world.poll();

	Node3D *spawned = Object::cast_to<Node3D>(spawners[0]->spawn(0));
	REQUIRE(spawned);
	MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(spawned->get_node(NodePath("Sync")));
	world.poll();
	CHECK(containers[1]->get_child_count() == 1);

	viewer->set_position(Vector3(5, 0, 0));
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	CHECK(containers[1]->get_child_count() == 2);
	CHECK(sync->is_fast_relevancy_synced());

	spawned->set_position(Vector3(3, 0, 0));
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	Node3D *remote = Object::cast_to<Node3D>(containers[1]->get_child(1));
	REQUIRE(remote);
	CHECK(remote->get_position() == Vector3(3, 0, 0));

	viewer->set_position(Vector3(50, 0, 0));
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	CHECK(containers[1]->get_child_count() == 1);
}

static Ref<SceneReplicationConfig> _make_condition_config(SceneReplicationConfig::ReplicationMode p_mode) {
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	const NodePath props[3] = { NodePath(".:position"), NodePath(".:rotation"), NodePath(".:scale") };
	const SceneReplicationConfig::ReplicationCondition conds[3] = { SceneReplicationConfig::CONDITION_NONE, SceneReplicationConfig::CONDITION_OWNER_ONLY, SceneReplicationConfig::CONDITION_SKIP_OWNER };
	for (int i = 0; i < 3; i++) {
		cfg->add_property(props[i]);
		cfg->property_set_replication_mode(props[i], p_mode);
		cfg->property_set_condition(props[i], conds[i]);
	}
	return cfg;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Replication conditions filter properties per peer") {
	SceneReplicationConfig::ReplicationMode mode = SceneReplicationConfig::REPLICATION_MODE_ALWAYS;
	bool delta = false;
	SUBCASE("Always") {}
	SUBCASE("Always with delta compression") {
		delta = true;
	}
	SUBCASE("On change") {
		mode = SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE;
	}
	LoopbackWorld world(2);
	world.endpoints[0].mp->set_sync_delta_compression(delta);
	Ref<SceneReplicationConfig> cfg = _make_condition_config(mode);
	const int owner_id = world.endpoints[1].peer->id;
	Node3D *nodes[3];
	for (int i = 0; i < 3; i++) {
		nodes[i] = world.add_synced(i, "Player", cfg);
		_sync_of(nodes[i])->set_input_authority(owner_id);
	}
	world.poll();
	for (int round = 1; round <= 3; round++) {
		const real_t v = round;
		nodes[0]->set_position(Vector3(v, 0, 0));
		nodes[0]->set_rotation(Vector3(0, v * 0.1, 0));
		nodes[0]->set_scale(Vector3(v + 1, v + 1, v + 1));
		world.poll(4);
		CHECK(nodes[1]->get_position() == Vector3(v, 0, 0));
		CHECK(nodes[1]->get_rotation().is_equal_approx(Vector3(0, v * 0.1, 0)));
		CHECK(nodes[1]->get_scale() == Vector3(1, 1, 1));
		CHECK(nodes[2]->get_position() == Vector3(v, 0, 0));
		CHECK(nodes[2]->get_rotation() == Vector3());
		CHECK(nodes[2]->get_scale() == Vector3(v + 1, v + 1, v + 1));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Threaded sync matches single-threaded results") {
	bool delta = false;
	int limit = 0;
	SUBCASE("Plain") {}
	SUBCASE("Delta compression") {
		delta = true;
	}
	SUBCASE("Bandwidth limit with delta compression") {
		delta = true;
		limit = 10000000;
	}
	const int clients = 24;
	LoopbackWorld world(clients);
	world.endpoints[0].mp->set_sync_delta_compression(delta);
	Ref<SceneReplicationConfig> cfg = _make_condition_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const int node_count = 6;
	LocalVector<Node3D *> nodes;
	for (int e = 0; e <= clients; e++) {
		for (int n = 0; n < node_count; n++) {
			Node3D *node = world.add_synced(e, vformat("P%d", n), cfg);
			_sync_of(node)->set_input_authority(world.endpoints[1 + n].peer->id);
			nodes.push_back(node);
		}
	}
	world.poll();
	world.endpoints[0].mp->set_sync_bandwidth_limit(limit);
	for (int round = 1; round <= 4; round++) {
		for (int n = 0; n < node_count; n++) {
			const real_t v = round * 10 + n;
			nodes[n]->set_position(Vector3(v, 0, 0));
			nodes[n]->set_rotation(Vector3(0, v * 0.01, 0));
			nodes[n]->set_scale(Vector3(v, v, v));
		}
		for (int i = 0; i < 4; i++) {
			OS::get_singleton()->delay_usec(2000);
			world.poll(1);
		}
		for (int e = 1; e <= clients; e++) {
			for (int n = 0; n < node_count; n++) {
				const real_t v = round * 10 + n;
				const Node3D *node = nodes[e * node_count + n];
				const bool owner = e == 1 + n;
				CHECK(node->get_position() == Vector3(v, 0, 0));
				CHECK(node->get_rotation().is_equal_approx(owner ? Vector3(0, v * 0.01, 0) : Vector3()));
				CHECK(node->get_scale() == (owner ? Vector3(1, 1, 1) : Vector3(v, v, v)));
			}
		}
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Replication conditions leave unconditioned configs unchanged") {
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	CHECK_FALSE(cfg->has_conditions());
	const SceneReplicationConfig::PropertySet &owner = cfg->get_sync_set(SceneReplicationConfig::AUDIENCE_OWNER);
	const SceneReplicationConfig::PropertySet &others = cfg->get_sync_set(SceneReplicationConfig::AUDIENCE_OTHERS);
	CHECK(owner.props.size() == 2);
	CHECK(others.props.size() == 2);
	cfg->property_set_condition(NodePath(".:rotation"), SceneReplicationConfig::CONDITION_OWNER_ONLY);
	CHECK(cfg->has_conditions());
	CHECK(cfg->get_sync_set(SceneReplicationConfig::AUDIENCE_OWNER).props.size() == 2);
	CHECK(cfg->get_sync_set(SceneReplicationConfig::AUDIENCE_OTHERS).props.size() == 1);
	CHECK(cfg->get_sync_properties().size() == 2);
}

static int condition_spawn_owner = 0;
static bool condition_spawn_local = true;

static Node *_test_spawn_conditional(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	const NodePath rot(".:rotation");
	const NodePath scale(".:scale");
	for (const NodePath &prop : { rot, scale }) {
		cfg->add_property(prop);
		cfg->property_set_spawn(prop, true);
		cfg->property_set_replication_mode(prop, SceneReplicationConfig::REPLICATION_MODE_NEVER);
	}
	cfg->property_set_condition(rot, SceneReplicationConfig::CONDITION_OWNER_ONLY);
	cfg->property_set_condition(scale, SceneReplicationConfig::CONDITION_SKIP_OWNER);
	if (condition_spawn_local) {
		node->set_rotation(Vector3(0, 0.5, 0));
		node->set_scale(Vector3(3, 3, 3));
	}
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(cfg);
	sync->set_input_authority(condition_spawn_owner);
	node->add_child(sync);
	return node;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Replication conditions apply to spawn state") {
	LoopbackWorld world(2);
	world.poll();
	condition_spawn_owner = world.endpoints[1].peer->id;
	Node *containers[3];
	MultiplayerSpawner *spawners[3];
	for (int i = 0; i < 3; i++) {
		containers[i] = memnew(Node);
		containers[i]->set_name("Spawned");
		world.endpoints[i].root->add_child(containers[i]);
		spawners[i] = memnew(MultiplayerSpawner);
		spawners[i]->set_name("Spawner");
		spawners[i]->set_spawn_function(callable_mp_static(&_test_spawn_conditional));
		containers[i]->add_child(spawners[i]);
		spawners[i]->set_spawn_path(NodePath(".."));
	}
	world.poll();
	condition_spawn_local = true;
	REQUIRE(spawners[0]->spawn(0));
	condition_spawn_local = false;
	world.poll();
	REQUIRE(containers[1]->get_child_count() == 2);
	REQUIRE(containers[2]->get_child_count() == 2);
	Node3D *at_owner = Object::cast_to<Node3D>(containers[1]->get_child(1));
	Node3D *at_other = Object::cast_to<Node3D>(containers[2]->get_child(1));
	REQUIRE(at_owner);
	REQUIRE(at_other);
	CHECK(at_owner->get_rotation().is_equal_approx(Vector3(0, 0.5, 0)));
	CHECK(at_owner->get_scale() == Vector3(1, 1, 1));
	CHECK(at_other->get_rotation() == Vector3());
	CHECK(at_other->get_scale() == Vector3(3, 3, 3));
	condition_spawn_local = true;
}

static Node *_test_spawn_replayed(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(_make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS));
	node->add_child(sync);
	return node;
}

struct ReplayScene {
	Node *container = nullptr;
	Node3D *fixed = nullptr;

	void build(Node *p_root, const Ref<SceneReplicationConfig> &p_config) {
		container = memnew(Node);
		container->set_name("Spawned");
		p_root->add_child(container);
		MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);
		spawner->set_name("Spawner");
		spawner->set_spawn_function(callable_mp_static(&_test_spawn_replayed));
		container->add_child(spawner);
		spawner->set_spawn_path(NodePath(".."));
		fixed = memnew(Node3D);
		fixed->set_name("Fixed");
		Dictionary rpc_cfg;
		rpc_cfg["rpc_mode"] = MultiplayerAPI::RPC_MODE_AUTHORITY;
		fixed->rpc_config("set_meta", rpc_cfg);
		p_root->add_child(fixed);
		MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
		sync->set_name("Sync");
		sync->set_replication_config(p_config);
		sync->set_input_authority(1001);
		fixed->add_child(sync);
	}
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] Replays reproduce what the recording client received") {
	LoopbackWorld world(0);
	LoopbackWorld::Endpoint client;
	client.root = memnew(Node);
	client.root->set_name("Net1");
	SceneTree::get_singleton()->get_root()->add_child(client.root);
	client.mp.instantiate();
	client.peer.instantiate();
	client.peer->id = 1001;
	client.mp->set_multiplayer_peer(client.peer);
	SceneTree::get_singleton()->set_multiplayer(client.mp, client.root->get_path());
	world.endpoints.push_back(client);

	REQUIRE(client.mp->start_recording() == OK);
	CHECK(client.mp->is_recording());
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), client.peer.ptr());
	ERR_PRINT_OFF;
	CHECK(client.mp->start_recording() == ERR_ALREADY_IN_USE);
	CHECK(world.endpoints[0].mp->start_recording() == ERR_ALREADY_IN_USE);
	ERR_PRINT_ON;

	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	ReplayScene server_scene;
	ReplayScene client_scene;
	server_scene.build(world.endpoints[0].root, cfg);
	client_scene.build(client.root, cfg);
	world.poll();

	MultiplayerSpawner *spawner = Object::cast_to<MultiplayerSpawner>(server_scene.container->get_node(NodePath("Spawner")));
	Vector<Node3D *> spawned;
	for (int i = 0; i < 3; i++) {
		spawned.push_back(Object::cast_to<Node3D>(spawner->spawn(i)));
	}
	for (int t = 0; t < 30; t++) {
		for (int i = 0; i < spawned.size(); i++) {
			spawned[i]->set_position(Vector3(t, i, t % 3 == 0 ? i : 0));
		}
		server_scene.fixed->set_rotation(Vector3(0, t * 0.01, 0));
		if (t == 20) {
			server_scene.fixed->rpc("set_meta", "k", 7);
		}
		world.poll(1);
	}
	world.poll();
	const PackedByteArray data = client.mp->stop_recording();
	CHECK_FALSE(client.mp->is_recording());
	REQUIRE(data.size() > 9);
	REQUIRE(client_scene.container->get_child_count() == 4);
	REQUIRE(int(client_scene.fixed->get_meta("k", 0)) == 7);
	CHECK(_sync_of(client_scene.fixed)->is_input_authority());

	Node *replay_root = memnew(Node);
	replay_root->set_name("Replay");
	SceneTree::get_singleton()->get_root()->add_child(replay_root);
	Ref<SceneMultiplayer> replay_mp;
	replay_mp.instantiate();
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	REQUIRE(replay->load(data) == OK);
	replay_mp->set_multiplayer_peer(replay);
	SceneTree::get_singleton()->set_multiplayer(replay_mp, replay_root->get_path());
	ReplayScene replay_scene;
	replay_scene.build(replay_root, cfg);
	CHECK(replay_mp->is_replaying());
	CHECK(replay->get_length() >= 0);
	replay_mp->poll();
	CHECK(replay_mp->get_unique_id() == 1001);
	replay->seek(replay->get_length());
	replay_mp->poll();
	replay_mp->poll();
	CHECK(replay->is_finished());

	REQUIRE(replay_scene.container->get_child_count() == client_scene.container->get_child_count());
	for (int i = 1; i < client_scene.container->get_child_count(); i++) {
		Node3D *recorded = Object::cast_to<Node3D>(client_scene.container->get_child(i));
		Node3D *replayed = Object::cast_to<Node3D>(replay_scene.container->get_node(NodePath(recorded->get_name())));
		REQUIRE(replayed);
		CHECK(replayed->get_position() == recorded->get_position());
	}
	CHECK(replay_scene.fixed->get_rotation() == client_scene.fixed->get_rotation());
	CHECK(int(replay_scene.fixed->get_meta("k", 0)) == 7);
	CHECK_FALSE(_sync_of(replay_scene.fixed)->is_input_authority());

	{
		ErrorDetector ed;
		replay->seek(0);
		replay_mp->poll();
		CHECK(replay_mp->get_peer_ids().size() == 1);
		CHECK(replay_scene.container->get_child_count() == 1);
		replay->seek(replay->get_length() * 0.5);
		replay_mp->poll();
		replay->seek(replay->get_length());
		replay_mp->poll();
		replay_mp->poll();
		CHECK(replay_scene.container->get_child_count() == client_scene.container->get_child_count());
		replay->seek(replay->get_length() * 0.999);
		replay_mp->poll();
		replay->seek(replay->get_length());
		replay_mp->poll();
		replay_mp->poll();
		CHECK_FALSE(ed.has_error);
	}
	REQUIRE(replay_scene.container->get_child_count() == client_scene.container->get_child_count());
	for (int i = 1; i < client_scene.container->get_child_count(); i++) {
		Node3D *recorded = Object::cast_to<Node3D>(client_scene.container->get_child(i));
		Node3D *replayed = Object::cast_to<Node3D>(replay_scene.container->get_node(NodePath(recorded->get_name())));
		REQUIRE(replayed);
		CHECK(replayed->get_position() == recorded->get_position());
	}
	CHECK(replay_scene.fixed->get_rotation() == client_scene.fixed->get_rotation());

	const NodePath replay_path = replay_root->get_path();
	memdelete(replay_root);
	SceneTree::get_singleton()->set_multiplayer(Ref<MultiplayerAPI>(), replay_path);
	replay_mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
}

TEST_CASE("[Multiplayer][Netcode] Seeking a paused replay to its end delivers the last packet") {
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	PackedByteArray data;
	data.resize(9);
	encode_uint32(MultiplayerReplayPeer::FORMAT_MAGIC, data.ptrw());
	data.write[4] = MultiplayerReplayPeer::FORMAT_VERSION;
	encode_uint32(1001, &data.write[5]);
	// 249 us after start: its length in seconds converts back to slightly less than 249 us.
	const uint8_t entry[] = { 0xF9, 0x01, 1, 0, 0, 0, 0, 2, 1, SceneMultiplayer::NETWORK_COMMAND_RAW };
	for (uint8_t b : entry) {
		data.push_back(b);
	}
	REQUIRE(replay->load(data) == OK);
	replay->poll();
	replay->set_paused(true);
	replay->seek(replay->get_length());
	replay->poll();
	REQUIRE(replay->get_available_packet_count() == 1);
	const uint8_t *buf = nullptr;
	int len = 0;
	REQUIRE(replay->get_packet(&buf, len) == OK);
	replay->poll();
	CHECK(replay->is_finished());
}

TEST_CASE("[Multiplayer][Netcode] Replay peer follows speed and pause") {
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	PackedByteArray data;
	data.resize(9);
	encode_uint32(MultiplayerReplayPeer::FORMAT_MAGIC, data.ptrw());
	data.write[4] = MultiplayerReplayPeer::FORMAT_VERSION;
	encode_uint32(1001, &data.write[5]);
	const uint8_t entry[] = { 0x80, 0x89, 0x7A, 1, 0, 0, 0, 0, 2, 1, SceneMultiplayer::NETWORK_COMMAND_RAW }; // 2 s after start, raw packet from peer 1.
	for (uint8_t b : entry) {
		data.push_back(b);
	}
	REQUIRE(replay->load(data) == OK);
	CHECK(replay->get_length() == doctest::Approx(2.0));
	ERR_PRINT_OFF;
	CHECK(replay->load(PackedByteArray()) != OK);
	ERR_PRINT_ON;
	REQUIRE(replay->load(data) == OK);
	replay->poll();
	CHECK(replay->get_connection_status() == MultiplayerPeer::CONNECTION_CONNECTED);
	replay->set_speed(8.0);
	OS::get_singleton()->delay_usec(50000);
	replay->poll();
	CHECK(replay->get_position() >= 0.35);
	replay->set_paused(true);
	const double paused_at = replay->get_position();
	OS::get_singleton()->delay_usec(30000);
	replay->poll();
	CHECK(replay->get_position() == paused_at);
	CHECK(replay->get_available_packet_count() == 0);
	replay->seek(2.0);
	replay->poll();
	CHECK(replay->get_available_packet_count() == 1);
	CHECK(replay->get_packet_peer() == 1);
	replay->get_packet_peer();
	const uint8_t *buf = nullptr;
	int len = 0;
	REQUIRE(replay->get_packet(&buf, len) == OK);
	replay->seek(1.0);
	CHECK(replay->get_position() == doctest::Approx(1.0));
	CHECK(replay->consume_restart());
	CHECK_FALSE(replay->consume_restart());
	replay->poll();
	CHECK(replay->get_available_packet_count() == 0);
	replay->seek(2.0);
	replay->poll();
	CHECK(replay->get_available_packet_count() == 1);
	CHECK(replay->is_seeking());
}

static Node *_test_spawn_at(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	node->set_position(p_data);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(_make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS));
	node->add_child(sync);
	return node;
}

struct PredictionSignals : public Object {
	GDSOFTCLASS(PredictionSignals, Object);

public:
	int confirmed = 0;
	int failed = 0;
	void on_confirmed(Node *p_node) { confirmed++; }
	void on_failed(Node *p_node) { failed++; }
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] Predicted spawns are adopted by the authority's spawn") {
	LoopbackWorld world(2);
	world.poll();
	const int predictor_id = world.endpoints[1].peer->id;
	Node *containers[3];
	MultiplayerSpawner *spawners[3];
	for (int i = 0; i < 3; i++) {
		containers[i] = memnew(Node);
		containers[i]->set_name("Spawned");
		world.endpoints[i].root->add_child(containers[i]);
		spawners[i] = memnew(MultiplayerSpawner);
		spawners[i]->set_name("Spawner");
		spawners[i]->set_spawn_function(callable_mp_static(&_test_spawn_at));
		containers[i]->add_child(spawners[i]);
		spawners[i]->set_spawn_path(NodePath(".."));
	}
	PredictionSignals signals;
	spawners[1]->connect("predicted_spawn_confirmed", callable_mp(&signals, &PredictionSignals::on_confirmed));
	spawners[1]->connect("predicted_spawn_failed", callable_mp(&signals, &PredictionSignals::on_failed));
	world.poll();

	ERR_PRINT_OFF;
	CHECK(spawners[0]->spawn_predicted(Vector3()) == 0);
	ERR_PRINT_ON;
	const int key = spawners[1]->spawn_predicted(Vector3(5, 0, 0));
	REQUIRE(key > 0);
	Node3D *predicted = Object::cast_to<Node3D>(spawners[1]->get_predicted_node(key));
	REQUIRE(predicted);
	CHECK(spawners[1]->is_predicted(predicted));
	CHECK(containers[1]->get_child_count() == 2);
	predicted->set_position(Vector3(6, 0, 0));

	Node *unrelated = spawners[0]->spawn(Vector3(9, 0, 0));
	REQUIRE(unrelated);
	world.poll();
	CHECK(containers[1]->get_child_count() == 3);
	CHECK(spawners[1]->is_predicted(predicted));
	memdelete(unrelated);
	world.poll();
	CHECK(containers[1]->get_child_count() == 2);

	Node3D *authority = Object::cast_to<Node3D>(spawners[0]->spawn_predicted_for(predictor_id, key, Vector3(5, 0, 0)));
	REQUIRE(authority);
	world.poll();
	CHECK(signals.confirmed == 1);
	CHECK(containers[1]->get_child_count() == 2);
	CHECK(containers[2]->get_child_count() == 2);
	CHECK_FALSE(spawners[1]->is_predicted(predicted));
	CHECK(predicted->get_name() == authority->get_name());
	Node3D *other = Object::cast_to<Node3D>(containers[2]->get_node(NodePath(authority->get_name())));
	REQUIRE(other);
	CHECK(other->get_position() == Vector3(5, 0, 0));

	authority->set_position(Vector3(8, 0, 0));
	world.poll();
	CHECK(predicted->get_position() == Vector3(8, 0, 0));
	CHECK(other->get_position() == Vector3(8, 0, 0));

	memdelete(authority);
	world.poll();
	CHECK(containers[1]->get_child_count() == 1);
	CHECK(containers[2]->get_child_count() == 1);

	spawners[1]->set_prediction_timeout(0.02);
	const int lost_key = spawners[1]->spawn_predicted(Vector3(1, 0, 0));
	Node *lost = spawners[1]->get_predicted_node(lost_key);
	REQUIRE(lost);
	OS::get_singleton()->delay_usec(30000);
	spawners[1]->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	CHECK(signals.failed == 1);
	CHECK(lost->is_queued_for_deletion());
	CHECK(spawners[1]->get_predicted_node(lost_key) == nullptr);
	memdelete(lost);

	REQUIRE(spawners[0]->spawn_predicted_for(predictor_id, lost_key, Vector3(2, 0, 0)));
	world.poll();
	CHECK(signals.confirmed == 1);
	CHECK(containers[1]->get_child_count() == 2);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relevancy stays correct for peers that join later") {
	LoopbackWorld world(1);
	world.poll();
	auto add_containers = [](Node *p_root) {
		Node *container = memnew(Node);
		container->set_name("Spawned");
		p_root->add_child(container);
		MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);
		spawner->set_name("Spawner");
		spawner->set_spawn_function(callable_mp_static(&_test_spawn_relevant));
		container->add_child(spawner);
		spawner->set_spawn_path(NodePath(".."));
		return container;
	};
	Node *server_container = add_containers(world.endpoints[0].root);
	Node *first_container = add_containers(world.endpoints[1].root);
	Node3D *near_view = memnew(Node3D);
	world.endpoints[0].root->add_child(near_view);
	world.endpoints[0].mp->set_peer_view_node(world.endpoints[1].peer->id, near_view);
	world.poll();
	MultiplayerSpawner *spawner = Object::cast_to<MultiplayerSpawner>(server_container->get_node(NodePath("Spawner")));
	Node3D *spawned = Object::cast_to<Node3D>(spawner->spawn(0));
	REQUIRE(spawned);
	MultiplayerSynchronizer *sync = _sync_of(spawned);
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	REQUIRE(first_container->get_child_count() == 2);
	REQUIRE(sync->is_fast_relevancy_synced());

	LoopbackWorld::Endpoint late;
	late.root = memnew(Node);
	late.root->set_name("Net2");
	SceneTree::get_singleton()->get_root()->add_child(late.root);
	late.mp.instantiate();
	late.peer.instantiate();
	late.peer->id = 1002;
	late.mp->set_multiplayer_peer(late.peer);
	SceneTree::get_singleton()->set_multiplayer(late.mp, late.root->get_path());
	world.endpoints.push_back(late);
	Node *late_container = add_containers(late.root);
	Node3D *far_view = memnew(Node3D);
	far_view->set_position(Vector3(100, 0, 0));
	world.endpoints[0].root->add_child(far_view);
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), late.peer.ptr());
	world.endpoints[0].mp->set_peer_view_node(1002, far_view);
	world.poll();
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	CHECK(sync->is_fast_relevancy_synced());
	CHECK(late_container->get_child_count() == 1);
	CHECK(first_container->get_child_count() == 2);

	far_view->set_position(Vector3(2, 0, 0));
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	CHECK(late_container->get_child_count() == 2);
	near_view->set_position(Vector3(100, 0, 0));
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	CHECK(first_container->get_child_count() == 1);
	CHECK(late_container->get_child_count() == 2);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relevancy culls peers whose view node arrives after connecting") {
	LoopbackWorld world(1);
	world.poll();
	Node *containers[2];
	MultiplayerSpawner *spawners[2];
	for (int i = 0; i < 2; i++) {
		containers[i] = memnew(Node);
		containers[i]->set_name("Spawned");
		world.endpoints[i].root->add_child(containers[i]);
		spawners[i] = memnew(MultiplayerSpawner);
		spawners[i]->set_name("Spawner");
		spawners[i]->set_spawn_function(callable_mp_static(&_test_spawn_relevant));
		containers[i]->add_child(spawners[i]);
		spawners[i]->set_spawn_path(NodePath(".."));
	}
	world.poll();
	Node3D *spawned = Object::cast_to<Node3D>(spawners[0]->spawn(0));
	REQUIRE(spawned);
	MultiplayerSynchronizer *sync = _sync_of(spawned);
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	REQUIRE_MESSAGE(containers[1]->get_child_count() == 2, "Without a view node the peer sees everything.");
	REQUIRE(sync->is_fast_relevancy_synced());

	Node3D *view = memnew(Node3D);
	view->set_position(Vector3(100, 0, 0));
	world.endpoints[0].root->add_child(view);
	world.endpoints[0].mp->set_peer_view_node(world.endpoints[1].peer->id, view);
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	CHECK_MESSAGE(containers[1]->get_child_count() == 1, "A view node far away must despawn the node.");

	view->set_position(Vector3(1, 0, 0));
	sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	world.poll();
	CHECK(containers[1]->get_child_count() == 2);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree][Benchmark] Relevancy update cost vs peers and nodes" * doctest::skip()) {
	const int client_counts[] = { 8, 32, 64 };
	const int node_count = 1000;
	for (int clients : client_counts) {
		LoopbackWorld world(clients);
		Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
		RandomPCG rng(1234);
		Vector<MultiplayerSynchronizer *> syncs;
		for (int n = 0; n < node_count; n++) {
			Node3D *node = world.add_synced(0, vformat("E%d", n), cfg);
			node->set_position(Vector3(rng.random(0.0f, 2000.0f), 0, rng.random(0.0f, 2000.0f)));
			MultiplayerSynchronizer *sync = Object::cast_to<MultiplayerSynchronizer>(node->get_node(NodePath("Sync")));
			sync->set_relevancy_radius(100);
			syncs.push_back(sync);
		}
		Vector<Node3D *> viewers;
		for (int c = 1; c <= clients; c++) {
			Node3D *viewer = memnew(Node3D);
			world.endpoints[0].root->add_child(viewer);
			world.endpoints[0].mp->set_peer_view_node(world.endpoints[c].peer->id, viewer);
			viewers.push_back(viewer);
		}
		const int frames = 60;
		uint64_t usec = 0;
		uint64_t poll_usec = 0;
		for (int f = 0; f < frames; f++) {
			for (Node3D *viewer : viewers) {
				viewer->set_position(Vector3(rng.random(0.0f, 2000.0f), 0, rng.random(0.0f, 2000.0f)));
			}
			const uint64_t begin = OS::get_singleton()->get_ticks_usec();
			for (MultiplayerSynchronizer *sync : syncs) {
				sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
			}
			const uint64_t mid = OS::get_singleton()->get_ticks_usec();
			world.endpoints[0].mp->poll();
			usec += mid - begin;
			poll_usec += OS::get_singleton()->get_ticks_usec() - mid;
		}
		MESSAGE(vformat("relevancy clients=%d nodes=%d: visibility %.1f us/frame, poll %.1f us/frame", clients, node_count, double(usec) / frames, double(poll_usec) / frames));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree][Benchmark] Server sync tick vs peers and nodes" * doctest::skip()) {
	const int client_counts[] = { 1, 8, 32 };
	const int node_count = 200;
	const char *mode_names[] = { "always      ", "on_change   ", "4prop plain ", "4prop delta " };
	for (int clients : client_counts) {
		for (int mode = 0; mode < 4; mode++) {
			LoopbackWorld world(clients);
			Ref<SceneReplicationConfig> cfg = mode >= 2 ? _make_wide_config() : _make_config(mode == 0 ? SceneReplicationConfig::REPLICATION_MODE_ALWAYS : SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
			world.endpoints[0].mp->set_sync_delta_compression(mode == 3);
			Vector<Node3D *> server_nodes;
			for (int n = 0; n < node_count; n++) {
				const String name = vformat("E%d", n);
				server_nodes.push_back(world.add_synced(0, name, cfg));
				for (int c = 1; c <= clients; c++) {
					world.add_synced(c, name, cfg);
				}
			}
			world.poll();
			for (LoopbackWorld::Endpoint &e : world.endpoints) {
				e.peer->drop_unreliable = mode < 2;
			}
			const int ticks = 60;
			uint64_t server_usec = 0;
			uint64_t client_usec = 0;
			const uint64_t bytes_before = world.endpoints[0].peer->bytes_sent;
			for (int t = 0; t < ticks; t++) {
				for (int n = 0; n < node_count; n++) {
					server_nodes[n]->set_position(Vector3(t, n, t * 0.5));
				}
				const uint64_t begin = OS::get_singleton()->get_ticks_usec();
				world.endpoints[0].mp->poll();
				server_usec += OS::get_singleton()->get_ticks_usec() - begin;
				const uint64_t client_begin = OS::get_singleton()->get_ticks_usec();
				for (uint32_t c = 1; c < world.endpoints.size(); c++) {
					world.endpoints[c].mp->poll();
				}
				client_usec += OS::get_singleton()->get_ticks_usec() - client_begin;
			}
			const double bytes_per_client = double(world.endpoints[0].peer->bytes_sent - bytes_before) / ticks / clients;
			MESSAGE(vformat("%s clients=%d nodes=%d: server tick %.1f us, client tick %.1f us, %.0f bytes/client/tick",
					mode_names[mode], clients, node_count, double(server_usec) / ticks, double(client_usec) / ticks / clients, bytes_per_client));
		}
	}
}

static Node *_bench_spawn(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	node->set_position(p_data);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(_make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS));
	sync->set_priority_distance(50);
	node->add_child(sync);
	return node;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree][Benchmark] Spawn burst and bandwidth-limited spawned sync tick" * doctest::skip()) {
	const int client_counts[] = { 8, 32 };
	const int node_count = 200;
	for (int clients : client_counts) {
		LoopbackWorld world(clients);
		world.poll();
		LocalVector<Node *> containers;
		MultiplayerSpawner *server_spawner = nullptr;
		for (LoopbackWorld::Endpoint &e : world.endpoints) {
			Node *container = memnew(Node);
			container->set_name("Spawned");
			e.root->add_child(container);
			MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);
			spawner->set_name("Spawner");
			spawner->set_spawn_function(callable_mp_static(&_bench_spawn));
			spawner->set_spawn_limit(0);
			container->add_child(spawner);
			spawner->set_spawn_path(NodePath(".."));
			containers.push_back(container);
			if (!server_spawner) {
				server_spawner = spawner;
			}
		}
		world.poll();
		RandomPCG rng(99);
		Vector<Node3D *> server_nodes;
		const uint64_t spawn_begin = OS::get_singleton()->get_ticks_usec();
		const uint64_t spawn_bytes = world.endpoints[0].peer->bytes_sent;
		for (int n = 0; n < node_count; n++) {
			server_nodes.push_back(Object::cast_to<Node3D>(server_spawner->spawn(Vector3(rng.random(0.0f, 500.0f), 0, rng.random(0.0f, 500.0f)))));
		}
		world.endpoints[0].mp->poll();
		const uint64_t spawn_usec = OS::get_singleton()->get_ticks_usec() - spawn_begin;
		const double spawn_bytes_per_client = double(world.endpoints[0].peer->bytes_sent - spawn_bytes) / clients;
		world.poll();
		CHECK(containers[1]->get_child_count() == node_count + 1);

		world.endpoints[0].mp->set_sync_bandwidth_limit(300000);
		for (int c = 1; c <= clients; c++) {
			Node3D *viewer = memnew(Node3D);
			world.endpoints[0].root->add_child(viewer);
			viewer->set_position(Vector3(rng.random(0.0f, 500.0f), 0, rng.random(0.0f, 500.0f)));
			world.endpoints[0].mp->set_peer_view_node(world.endpoints[c].peer->id, viewer);
		}
		const int ticks = 60;
		uint64_t server_usec = 0;
		const uint64_t bytes_before = world.endpoints[0].peer->bytes_sent;
		for (int t = 0; t < ticks; t++) {
			for (int n = 0; n < node_count; n++) {
				server_nodes[n]->set_position(server_nodes[n]->get_position() + Vector3(0.1, 0, 0));
			}
			OS::get_singleton()->delay_usec(5000);
			const uint64_t begin = OS::get_singleton()->get_ticks_usec();
			world.endpoints[0].mp->poll();
			server_usec += OS::get_singleton()->get_ticks_usec() - begin;
			for (uint32_t c = 1; c < world.endpoints.size(); c++) {
				world.endpoints[c].mp->poll();
			}
		}
		MESSAGE(vformat("clients=%d nodes=%d: spawn burst %.1f us, %.0f bytes/client; limited tick %.1f us, %.0f bytes/client/tick",
				clients, node_count, double(spawn_usec), spawn_bytes_per_client, double(server_usec) / ticks, double(world.endpoints[0].peer->bytes_sent - bytes_before) / ticks / clients));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree][Benchmark] RPC send and receive cost" * doctest::skip()) {
	const int client_counts[] = { 8, 32 };
	const int calls = 200;
	for (int clients : client_counts) {
		LoopbackWorld world(clients);
		world.poll();
		Vector<Node *> targets = _make_rpc_targets(world);
		const int rounds = 20;
		uint64_t broadcast_usec = 0;
		uint64_t targeted_usec = 0;
		uint64_t receive_usec = 0;
		for (int r = 0; r < rounds; r++) {
			uint64_t begin = OS::get_singleton()->get_ticks_usec();
			for (int i = 0; i < calls; i++) {
				targets[0]->rpc("set_meta", "k", i);
			}
			broadcast_usec += OS::get_singleton()->get_ticks_usec() - begin;
			begin = OS::get_singleton()->get_ticks_usec();
			for (int i = 0; i < calls; i++) {
				targets[0]->rpc_id(world.endpoints[1 + (i % clients)].peer->id, "set_meta", "k", i);
			}
			targeted_usec += OS::get_singleton()->get_ticks_usec() - begin;
			for (uint32_t c = 1; c < world.endpoints.size(); c++) {
				world.endpoints[c].mp->poll();
				for (int i = 0; i < calls / clients + 1; i++) {
					targets[c]->rpc_id(1, "set_meta", "k", i);
				}
			}
			begin = OS::get_singleton()->get_ticks_usec();
			world.endpoints[0].mp->poll();
			receive_usec += OS::get_singleton()->get_ticks_usec() - begin;
		}
		MESSAGE(vformat("clients=%d: broadcast %.2f us/call, rpc_id %.2f us/call, server receive %.2f us/call",
				clients, double(broadcast_usec) / rounds / calls, double(targeted_usec) / rounds / calls, double(receive_usec) / rounds / ((calls / clients + 1) * clients)));
	}
}

class KickingNode3D : public Node3D {
	GDCLASS(KickingNode3D, Node3D);

protected:
	bool _set(const StringName &p_name, const Variant &p_value) {
		if (p_name != StringName("kick")) {
			return false;
		}
		if (config_sync && replace_in_setter) {
			MultiplayerSynchronizer *sync = config_sync;
			config_sync = nullptr;
			sync->set_replication_config(new_config);
			kicks++;
		}
		return true;
	}

	bool _get(const StringName &p_name, Variant &r_ret) const {
		if (p_name != StringName("kick")) {
			return false;
		}
		if (mp && kick_peer) {
			const int peer = kick_peer;
			kick_peer = 0;
			mp->disconnect_peer(peer);
			kicks++;
		}
		if (free_node) {
			Node *n = free_node;
			free_node = nullptr;
			memdelete(n);
			kicks++;
		}
		if (mp && kick_all) {
			kick_all = false;
			for (const int peer : mp->get_peer_ids()) {
				mp->disconnect_peer(peer);
			}
			kicks++;
		}
		if (hide_sync) {
			MultiplayerSynchronizer *sync = hide_sync;
			hide_sync = nullptr;
			sync->set_visibility_for(hide_peer, false);
			kicks++;
		}
		if (mp && toggle_delta) {
			toggle_delta = false;
			mp->set_sync_delta_compression(!mp->is_sync_delta_compression_enabled());
			kicks++;
		}
		if (config_sync && !replace_in_setter) {
			MultiplayerSynchronizer *sync = config_sync;
			config_sync = nullptr;
			sync->set_replication_config(new_config);
			kicks++;
		}
		if (restart_node) {
			Node *n = restart_node;
			restart_node = nullptr;
			Node *parent = n->get_parent();
			parent->remove_child(n);
			parent->add_child(n);
			kicks++;
		}
		if (restart_parent) {
			// Each node's synchronizer stops, a new one takes its slot, and it restarts on a new slot.
			Node *parent = restart_parent;
			restart_parent = nullptr;
			for (uint32_t i = 0; i < restart_nodes.size(); i++) {
				Node *n = restart_nodes[i];
				parent->remove_child(n);
				KickingNode3D *taker = memnew(KickingNode3D);
				taker->set_name(vformat("Taker%d", i));
				MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
				sync->set_name("Sync");
				sync->set_replication_config(restart_config);
				taker->add_child(sync);
				parent->add_child(taker);
				parent->add_child(n);
			}
			kicks++;
		}
		r_ret = 0;
		return true;
	}

public:
	SceneMultiplayer *mp = nullptr;
	mutable int kick_peer = 0;
	mutable Node *free_node = nullptr;
	mutable bool kick_all = false;
	mutable bool toggle_delta = false;
	mutable MultiplayerSynchronizer *hide_sync = nullptr;
	int hide_peer = 0;
	mutable MultiplayerSynchronizer *config_sync = nullptr;
	Ref<SceneReplicationConfig> new_config;
	bool replace_in_setter = false;
	mutable Node *restart_node = nullptr;
	mutable Node *restart_parent = nullptr;
	LocalVector<Node *> restart_nodes;
	Ref<SceneReplicationConfig> restart_config;
	mutable int kicks = 0;
};

static Ref<SceneReplicationConfig> _make_kick_config() {
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:position"));
	cfg->add_property(NodePath(".:kick"));
	cfg->property_set_replication_mode(NodePath(".:position"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_replication_mode(NodePath(".:kick"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	return cfg;
}

static KickingNode3D *_add_kicking(Node *p_parent, const String &p_name, const Ref<SceneReplicationConfig> &p_config) {
	KickingNode3D *n = memnew(KickingNode3D);
	n->set_name(p_name);
	p_parent->add_child(n);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(p_config);
	n->add_child(sync);
	return n;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A property getter that moves synchronizers to new slots during sync is safe") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	LoopbackWorld world(2);
	Ref<SceneReplicationConfig> cfg = _make_kick_config();
	KickingNode3D *server = nullptr;
	LocalVector<Node *> others;
	for (uint32_t i = 0; i < world.endpoints.size(); i++) {
		KickingNode3D *player = _add_kicking(world.endpoints[i].root, "Player", cfg);
		for (int k = 0; k < 7; k++) {
			Node *other = _add_kicking(world.endpoints[i].root, vformat("Other%d", k), cfg);
			if (i == 0) {
				others.push_back(other);
			}
		}
		if (i == 0) {
			server = player;
		}
	}
	ERR_PRINT_OFF;
	world.poll();
	server->restart_config = cfg;
	server->restart_nodes = others;
	server->restart_parent = world.endpoints[0].root;
	for (int i = 0; i < 4; i++) {
		server->set_position(Vector3(i, 0, 0));
		world.poll();
	}
	ERR_PRINT_ON;
	CHECK(server->kicks == 1);
	for (int c = 1; c <= 2; c++) {
		Node3D *client = Object::cast_to<Node3D>(world.endpoints[c].root->get_node(NodePath("Player")));
		CHECK(client->get_position() == Vector3(3, 0, 0));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Toggling delta compression from a property getter during sync is safe") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	LoopbackWorld world(2);
	Ref<SceneReplicationConfig> cfg = _make_kick_config();
	KickingNode3D *server = nullptr;
	for (uint32_t i = 0; i < world.endpoints.size(); i++) {
		KickingNode3D *player = _add_kicking(world.endpoints[i].root, "Player", cfg);
		_add_kicking(world.endpoints[i].root, "Other", cfg);
		if (i == 0) {
			server = player;
		}
	}
	SceneMultiplayer *mp = world.endpoints[0].mp.ptr();
	world.poll();
	const bool before = mp->is_sync_delta_compression_enabled();
	server->mp = mp;
	server->toggle_delta = true;
	ERR_PRINT_OFF;
	for (int i = 0; i < 4; i++) {
		server->set_position(Vector3(i, 0, 0));
		world.poll();
	}
	ERR_PRINT_ON;
	CHECK(server->kicks == 1);
	CHECK(mp->is_sync_delta_compression_enabled() == !before);
	for (int c = 1; c <= 2; c++) {
		Node3D *client = Object::cast_to<Node3D>(world.endpoints[c].root->get_node(NodePath("Player")));
		CHECK(client->get_position() == Vector3(3, 0, 0));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] The protocol version is resent when the transport could not send it") {
	LoopbackWorld world(0);
	LoopbackWorld::Endpoint client;
	client.root = memnew(Node);
	client.root->set_name("Net1");
	SceneTree::get_singleton()->get_root()->add_child(client.root);
	client.mp.instantiate();
	client.peer.instantiate();
	client.peer->id = 1001;
	client.mp->set_multiplayer_peer(client.peer);
	SceneTree::get_singleton()->set_multiplayer(client.mp, client.root->get_path());
	world.endpoints.push_back(client);

	world.endpoints[0].peer->refuse_send = true;
	ERR_PRINT_OFF;
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), client.peer.ptr());
	world.poll();
	ERR_PRINT_ON;
	CHECK_FALSE(client.mp->get_peer_ids().has(1));
	world.endpoints[0].peer->refuse_send = false;
	world.poll();
	CHECK_MESSAGE(client.mp->get_peer_ids().has(1), "The server must send its version once the transport can.");
	CHECK(world.endpoints[0].mp->get_peer_ids().has(1001));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A property getter that disconnects a peer during sync is safe") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	for (int clients : { 3, 20 }) {
		for (const bool free_other : { false, true }) {
			LoopbackWorld world(clients);
			Ref<SceneReplicationConfig> cfg;
			cfg.instantiate();
			cfg->add_property(NodePath(".:position"));
			cfg->add_property(NodePath(".:kick"));
			cfg->property_set_replication_mode(NodePath(".:position"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
			cfg->property_set_replication_mode(NodePath(".:kick"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
			KickingNode3D *server = nullptr;
			Node *server_other = nullptr;
			for (uint32_t i = 0; i < world.endpoints.size(); i++) {
				for (const char *name : { "Other", "Player" }) {
					KickingNode3D *n = memnew(KickingNode3D);
					n->set_name(name);
					world.endpoints[i].root->add_child(n);
					MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
					sync->set_name("Sync");
					sync->set_replication_config(cfg);
					n->add_child(sync);
					if (i == 0) {
						if (String(name) == "Player") {
							server = n;
						} else {
							server_other = n;
						}
					}
				}
			}
			ERR_PRINT_OFF;
			world.poll();
			server->mp = world.endpoints[0].mp.ptr();
			if (free_other) {
				server->free_node = server_other;
			} else {
				server->kick_peer = world.endpoints[1].peer->id;
			}
			for (int i = 0; i < 4; i++) {
				server->set_position(Vector3(i, 0, 0));
				world.poll();
			}
			ERR_PRINT_ON;
			CHECK(server->kicks == 1);
			CHECK(world.endpoints[0].mp->get_peer_ids().has(world.endpoints[1].peer->id) == free_other);
			for (int c = free_other ? 1 : 2; c <= clients; c++) {
				Node3D *client = Object::cast_to<Node3D>(world.endpoints[c].root->get_node(NodePath("Player")));
				CHECK(client->get_position() == Vector3(3, 0, 0));
			}
		}
	}
}

struct PacketSink : public Object {
	LocalVector<int> peers;
	LocalVector<PackedByteArray> packets;
	void on_packet(int p_id, const PackedByteArray &p_packet) {
		peers.push_back(p_id);
		packets.push_back(p_packet);
	}
};

static void _send_raw_bytes(LoopbackMultiplayerPeer *p_from, int p_to, const LocalVector<uint8_t> &p_bytes, MultiplayerPeer::TransferMode p_mode = MultiplayerPeer::TRANSFER_MODE_RELIABLE) {
	p_from->set_target_peer(p_to);
	p_from->set_transfer_mode(p_mode);
	p_from->set_transfer_channel(0);
	p_from->put_packet(p_bytes.ptr(), p_bytes.size());
}

static LocalVector<uint8_t> _version_packet(uint32_t p_version) {
	LocalVector<uint8_t> b;
	b.resize(6);
	b[0] = SceneMultiplayer::NETWORK_COMMAND_SYS;
	b[1] = SceneMultiplayer::SYS_COMMAND_VERSION;
	encode_uint32(p_version, &b[2]);
	return b;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Peers are admitted only with a matching protocol version") {
	LoopbackWorld world(1);
	SceneMultiplayer *server = world.endpoints[0].mp.ptr();
	const int client_id = world.endpoints[1].peer->id;
	CHECK_FALSE_MESSAGE(server->get_peer_ids().has(client_id), "Peers must wait for the remote protocol version.");
	CHECK(server->get_authenticating_peer_ids().is_empty());
	world.poll();
	CHECK(server->get_peer_ids().has(client_id));
	CHECK(world.endpoints[1].mp->get_peer_ids().has(1));

	SUBCASE("A different version is rejected") {
		Ref<LoopbackMultiplayerPeer> rogue;
		rogue.instantiate();
		rogue->id = 3000;
		LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), rogue.ptr());
		_send_raw_bytes(rogue.ptr(), 1, _version_packet(SceneMultiplayer::PROTOCOL_VERSION + 1));
		ERR_PRINT_OFF;
		world.poll();
		ERR_PRINT_ON;
		CHECK_FALSE(rogue->links.has(1));
		CHECK_FALSE(server->get_peer_ids().has(3000));
		CHECK(server->get_peer_ids().has(client_id));
	}

	SUBCASE("A peer that sends no version is dropped after the timeout") {
		server->set_auth_timeout(0.05);
		Ref<LoopbackMultiplayerPeer> old;
		old.instantiate();
		old->id = 3001;
		LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), old.ptr());
		_send_raw_bytes(old.ptr(), 1, LocalVector<uint8_t>({ uint8_t(SceneMultiplayer::NETWORK_COMMAND_RAW), 1, 2, 3 }));
		world.poll();
		CHECK(old->links.has(1));
		CHECK_FALSE(server->get_peer_ids().has(3001));
		OS::get_singleton()->delay_usec(80000);
		ERR_PRINT_OFF;
		world.poll();
		ERR_PRINT_ON;
		CHECK_FALSE(old->links.has(1));
		CHECK_FALSE(server->get_peer_ids().has(3001));
	}

	SUBCASE("Packets that arrive before the version are delivered in order after it") {
		PacketSink sink;
		server->connect("peer_packet", callable_mp(&sink, &PacketSink::on_packet));
		Ref<LoopbackMultiplayerPeer> early;
		early.instantiate();
		early->id = 3002;
		LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), early.ptr());
		for (uint8_t i = 0; i < 3; i++) {
			_send_raw_bytes(early.ptr(), 1, LocalVector<uint8_t>({ uint8_t(SceneMultiplayer::NETWORK_COMMAND_RAW), i }));
		}
		world.poll();
		CHECK(sink.packets.is_empty());
		_send_raw_bytes(early.ptr(), 1, _version_packet(SceneMultiplayer::PROTOCOL_VERSION));
		world.poll();
		CHECK(server->get_peer_ids().has(3002));
		REQUIRE(sink.packets.size() == 3);
		for (uint8_t i = 0; i < 3; i++) {
			CHECK(sink.peers[i] == 3002);
			CHECK(sink.packets[i] == PackedByteArray({ i }));
		}
		early->close();
	}

	SUBCASE("Unreliable packets before the version are dropped without counting against the peer") {
		PacketSink sink;
		server->connect("peer_packet", callable_mp(&sink, &PacketSink::on_packet));
		Ref<LoopbackMultiplayerPeer> early;
		early.instantiate();
		early->id = 3004;
		LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), early.ptr());
		for (int i = 0; i < 1000; i++) {
			_send_raw_bytes(early.ptr(), 1, LocalVector<uint8_t>({ uint8_t(SceneMultiplayer::NETWORK_COMMAND_RAW), 7 }), MultiplayerPeer::TRANSFER_MODE_UNRELIABLE);
		}
		world.poll();
		CHECK(early->links.has(1));
		_send_raw_bytes(early.ptr(), 1, _version_packet(SceneMultiplayer::PROTOCOL_VERSION));
		world.poll();
		CHECK(server->get_peer_ids().has(3004));
		CHECK(sink.packets.is_empty());
		early->close();
	}

	SUBCASE("Reliable packets that overtake the remote's auth completion are delivered") {
		AuthSink auth;
		server->set_auth_callback(callable_mp(&auth, &AuthSink::on_auth));
		PacketSink sink;
		server->connect("peer_packet", callable_mp(&sink, &PacketSink::on_packet));
		Ref<LoopbackMultiplayerPeer> late;
		late.instantiate();
		late->id = 3005;
		LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), late.ptr());
		_send_raw_bytes(late.ptr(), 1, _version_packet(SceneMultiplayer::PROTOCOL_VERSION));
		world.poll();
		REQUIRE(server->complete_auth(3005) == OK);
		_send_raw_bytes(late.ptr(), 1, LocalVector<uint8_t>({ uint8_t(SceneMultiplayer::NETWORK_COMMAND_RAW), 9 }));
		world.poll();
		CHECK(late->links.has(1));
		CHECK(sink.packets.is_empty());
		_send_raw_bytes(late.ptr(), 1, LocalVector<uint8_t>({ uint8_t(SceneMultiplayer::NETWORK_COMMAND_SYS), uint8_t(SceneMultiplayer::SYS_COMMAND_AUTH) }));
		world.poll();
		CHECK(server->get_peer_ids().has(3005));
		REQUIRE(sink.packets.size() == 1);
		CHECK(sink.packets[0] == PackedByteArray({ 9 }));
		late->close();
	}

	SUBCASE("Authentication still runs after the version") {
		AuthSink auth;
		server->set_auth_callback(callable_mp(&auth, &AuthSink::on_auth));
		Ref<LoopbackMultiplayerPeer> late;
		late.instantiate();
		late->id = 3003;
		LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), late.ptr());
		CHECK(server->get_authenticating_peer_ids().has(3003));
		_send_raw_bytes(late.ptr(), 1, _version_packet(SceneMultiplayer::PROTOCOL_VERSION));
		world.poll();
		CHECK_FALSE_MESSAGE(server->get_peer_ids().has(3003), "A matching version must not skip authentication.");
		CHECK(server->complete_auth(3003) == OK);
		_send_raw_bytes(late.ptr(), 1, LocalVector<uint8_t>({ uint8_t(SceneMultiplayer::NETWORK_COMMAND_SYS), uint8_t(SceneMultiplayer::SYS_COMMAND_AUTH) }));
		world.poll();
		CHECK(server->get_peer_ids().has(3003));
		late->close();
	}
}

struct RewindProbe : public Object {
	Node3D *node = nullptr;
	Vector3 seen;
	int calls = 0;
	int look() {
		calls++;
		seen = node->get_position();
		return 42;
	}
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] rewind_call restores after the callable") {
	LoopbackWorld world(1);
	SceneMultiplayer *server_mp = world.endpoints[0].mp.ptr();
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	Node3D *server = world.add_synced(0, "A", cfg);
	world.add_synced(1, "A", cfg);
	server_mp->set_lag_compensation_window(1.0);
	world.poll();
	OS::get_singleton()->delay_usec(5000);
	server->set_position(Vector3(1, 0, 0));
	world.poll(1);
	OS::get_singleton()->delay_usec(30000);
	const double past = OS::get_singleton()->get_ticks_usec() / 1000000.0;
	OS::get_singleton()->delay_usec(30000);
	server->set_position(Vector3(5, 0, 0));
	world.poll(1);

	RewindProbe probe;
	probe.node = server;
	const Callable look = callable_mp(&probe, &RewindProbe::look);
	CHECK(int(server_mp->rewind_call(past, look)) == 42);
	CHECK_MESSAGE(probe.seen == Vector3(1, 0, 0), vformat("Rewound to %s.", probe.seen));
	CHECK(server->get_position() == Vector3(5, 0, 0));

	Array exclude;
	exclude.push_back(server);
	server_mp->rewind_call(past, look, exclude);
	CHECK(probe.seen == Vector3(5, 0, 0));

	CHECK(server_mp->rewind(past) == 1);
	ERR_PRINT_OFF;
	CHECK(server_mp->rewind_call(past, look) == Variant());
	ERR_PRINT_ON;
	CHECK_MESSAGE(probe.calls == 2, "rewind_call must not run while already rewound.");
	server_mp->restore();
	CHECK(server->get_position() == Vector3(5, 0, 0));

	MultiplayerSynchronizer *sync = _sync_of(server);
	REQUIRE(sync->rewind(past));
	ERR_PRINT_OFF;
	CHECK(server_mp->rewind_call(past, look) == Variant());
	ERR_PRINT_ON;
	CHECK_MESSAGE(probe.calls == 2, "rewind_call must not run while a synchronizer was rewound directly.");
	sync->restore();
	CHECK(server->get_position() == Vector3(5, 0, 0));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Disabling network simulation keeps queued packets in order") {
	LoopbackWorld world(1);
	world.poll();
	SceneMultiplayer *client = world.endpoints[1].mp.ptr();
	const int client_id = world.endpoints[1].peer->id;
	PacketSink sink;
	client->connect("peer_packet", callable_mp(&sink, &PacketSink::on_packet));
	client->set_simulated_latency(0.05);
	world.endpoints[0].mp->send_bytes(PackedByteArray({ 1 }), client_id);
	world.poll();
	CHECK(sink.packets.is_empty());
	client->set_simulated_latency(0);
	world.endpoints[0].mp->send_bytes(PackedByteArray({ 2 }), client_id);
	world.poll();
	OS::get_singleton()->delay_usec(60000);
	world.poll();
	REQUIRE(sink.packets.size() == 2);
	CHECK(sink.packets[0] == PackedByteArray({ 1 }));
	CHECK(sink.packets[1] == PackedByteArray({ 2 }));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Simulated packets are dropped when their connection ends") {
	LoopbackWorld world(1);
	world.poll();
	SceneMultiplayer *client = world.endpoints[1].mp.ptr();
	const int client_id = world.endpoints[1].peer->id;
	PacketSink sink;
	client->connect("peer_packet", callable_mp(&sink, &PacketSink::on_packet));
	client->set_simulated_latency(0.05);
	world.endpoints[0].mp->send_bytes(PackedByteArray({ 1 }), client_id);
	world.poll();
	world.endpoints[0].peer->disconnect_peer(client_id);
	world.poll();
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), world.endpoints[1].peer.ptr());
	world.poll();
	REQUIRE(client->get_peer_ids().has(1));
	OS::get_singleton()->delay_usec(60000);
	world.poll();
	CHECK(sink.packets.is_empty());
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Recording ends with its connection") {
	LoopbackWorld world(0);
	LoopbackWorld::Endpoint client;
	client.root = memnew(Node);
	client.root->set_name("Net1");
	SceneTree::get_singleton()->get_root()->add_child(client.root);
	client.mp.instantiate();
	client.peer.instantiate();
	client.peer->id = 1001;
	client.mp->set_multiplayer_peer(client.peer);
	SceneTree::get_singleton()->set_multiplayer(client.mp, client.root->get_path());
	world.endpoints.push_back(client);

	REQUIRE(client.mp->start_recording() == OK);
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), client.peer.ptr());
	world.poll();
	world.endpoints[0].mp->send_bytes(PackedByteArray({ 1 }), 1001);
	world.poll();
	CHECK(client.mp->is_recording());
	world.endpoints[0].peer->disconnect_peer(1001);
	world.poll();
	CHECK_FALSE(client.mp->is_recording());
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), client.peer.ptr());
	world.poll();
	world.endpoints[0].mp->send_bytes(PackedByteArray({ 2 }), 1001);
	world.poll();

	const PackedByteArray data = client.mp->stop_recording();
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	REQUIRE(replay->load(data) == OK);
	replay->seek(replay->get_length());
	replay->poll();
	bool first = false;
	bool second = false;
	while (replay->get_available_packet_count()) {
		const uint8_t *buf = nullptr;
		int len = 0;
		REQUIRE(replay->get_packet(&buf, len) == OK);
		if (len == 2 && (buf[0] & SceneMultiplayer::CMD_MASK) == SceneMultiplayer::NETWORK_COMMAND_RAW) {
			first = first || buf[1] == 1;
			second = second || buf[1] == 2;
		}
	}
	CHECK(first);
	CHECK_FALSE(second);
}

static PackedByteArray _one_packet_replay() {
	PackedByteArray data;
	data.resize(9);
	encode_uint32(MultiplayerReplayPeer::FORMAT_MAGIC, data.ptrw());
	data.write[4] = MultiplayerReplayPeer::FORMAT_VERSION;
	encode_uint32(1001, &data.write[5]);
	// 249 us after start, a reliable raw packet from peer 1.
	const uint8_t entry[] = { 0xF9, 0x01, 1, 0, 0, 0, 0, 2, 2, SceneMultiplayer::NETWORK_COMMAND_RAW, 7 };
	for (uint8_t b : entry) {
		data.push_back(b);
	}
	return data;
}

struct ReplayProbe : public Object {
	MultiplayerReplayPeer *replay = nullptr;
	int packets = 0;
	int disconnected = 0;
	bool seeking = false;
	void on_packet(int p_id, const PackedByteArray &p_packet) {
		packets++;
		seeking = replay->is_seeking();
	}
	void on_disconnected(int p_id) { disconnected++; }
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] Replay seek status and reloading through the multiplayer") {
	Node *root = memnew(Node);
	root->set_name("ReplayProbe");
	SceneTree::get_singleton()->get_root()->add_child(root);
	Ref<SceneMultiplayer> mp;
	mp.instantiate();
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	REQUIRE(replay->load(_one_packet_replay()) == OK);
	CHECK_FALSE(replay->consume_restart());
	replay->set_paused(true);
	// Replays are delivered as recorded, even with the network simulator on.
	mp->set_simulated_packet_loss(0.1);
	mp->set_multiplayer_peer(replay);
	SceneTree::get_singleton()->set_multiplayer(mp, root->get_path());
	ReplayProbe probe;
	probe.replay = replay.ptr();
	mp->connect("peer_packet", callable_mp(&probe, &ReplayProbe::on_packet));
	mp->connect("peer_disconnected", callable_mp(&probe, &ReplayProbe::on_disconnected));
	mp->poll();
	REQUIRE(mp->get_peer_ids().has(1));
	CHECK(probe.packets == 0);

	replay->seek(replay->get_length());
	mp->poll();
	CHECK(probe.packets == 1);
	CHECK_MESSAGE(probe.seeking, "The last packet of a seek must still report seeking.");
	CHECK_FALSE(replay->is_seeking());

	REQUIRE(replay->load(_one_packet_replay()) == OK);
	mp->poll();
	CHECK(probe.disconnected == 1);
	CHECK(mp->get_peer_ids().has(1));

	const NodePath path = root->get_path();
	memdelete(root);
	SceneTree::get_singleton()->set_multiplayer(Ref<MultiplayerAPI>(), path);
	mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
}

TEST_CASE("[Multiplayer][Netcode] Replay sync clock stops while paused") {
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	REQUIRE(replay->load(_one_packet_replay()) == OK);
	replay->poll();
	replay->set_paused(true);
	const uint64_t frozen = replay->get_clock_usec(OS::get_singleton()->get_ticks_usec());
	OS::get_singleton()->delay_usec(30000);
	CHECK(replay->get_clock_usec(OS::get_singleton()->get_ticks_usec()) == frozen);
	replay->set_paused(false);
	const uint64_t resumed = replay->get_clock_usec(OS::get_singleton()->get_ticks_usec());
	CHECK(resumed >= frozen);
	CHECK(resumed - frozen < 20000);
}

TEST_CASE("[Multiplayer][Netcode] Ranged precision keeps double scalars within half a step") {
	SceneReplicationConfig::QuantizeRange range;
	range.min = 0;
	range.max = 1;
	range.bits = 30;
	const int precision = SceneReplicationConfig::PRECISION_RANGED;
	const Variant value = 0.1;
	const Variant *vp = &value;
	uint8_t buf[16] = {};
	int len = 0;
	REQUIRE(MultiplayerSynchronizer::encode_state_quantized(&vp, &precision, 1, buf, len, false, nullptr, &range) == OK);
	Vector<Variant> out;
	out.resize(1);
	int consumed = 0;
	REQUIRE(MultiplayerSynchronizer::decode_state_quantized(out, &precision, buf, len, consumed, false, nullptr, &range) == OK);
	CHECK(consumed == len);
	CHECK(Math::abs(double(out[0]) - 0.1) <= 0.5 / double((1u << 30) - 1) + 1e-15);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Changing the replication config drops buffered snapshots") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> pos_cfg;
	pos_cfg.instantiate();
	pos_cfg->add_property(NodePath(".:position"));
	pos_cfg->property_set_interpolation(NodePath(".:position"), SceneReplicationConfig::INTERPOLATION_LINEAR);
	Ref<SceneReplicationConfig> scale_cfg;
	scale_cfg.instantiate();
	scale_cfg->add_property(NodePath(".:scale"));
	scale_cfg->property_set_interpolation(NodePath(".:scale"), SceneReplicationConfig::INTERPOLATION_LINEAR);
	Node3D *node = world.add_synced(1, "Thing", pos_cfg);
	MultiplayerSynchronizer *sync = _sync_of(node);
	sync->set_interpolation_delay(0.1);
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	Vector<Variant> state;
	state.push_back(Vector3(5, 0, 0));
	REQUIRE(sync->apply_sync_state(pos_cfg->get_sync_properties(), node, state, true, 1000, now) == OK);
	state.write[0] = Vector3(7, 0, 0);
	REQUIRE(sync->apply_sync_state(pos_cfg->get_sync_properties(), node, state, true, 1100, now) == OK);
	sync->set_replication_config(scale_cfg);
	CHECK_FALSE(sync->process_interpolation(now + 200000));
	CHECK(node->get_scale() == Vector3(1, 1, 1));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Lag history keeps its own copy of containers") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:metadata/items"));
	Node3D *node = world.add_synced(0, "Thing", cfg);
	MultiplayerSynchronizer *sync = _sync_of(node);
	Array items;
	items.push_back(1);
	node->set_meta("items", items);
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	const uint64_t then = now - 100000;
	sync->record_lag_history(then, 1.0);
	items[0] = 2;
	sync->record_lag_history(now, 1.0);
	const double at = double(then / 1000) / 1000.0;

	REQUIRE(sync->rewind(at));
	Array rewound = node->get_meta("items");
	CHECK(int(rewound[0]) == 1);
	rewound[0] = 5;
	sync->restore();
	Array live = node->get_meta("items");
	CHECK(int(live[0]) == 2);

	REQUIRE(sync->rewind(at));
	rewound = node->get_meta("items");
	CHECK(int(rewound[0]) == 1);
	sync->restore();
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Changing authority while rewound restores the old root") {
	LoopbackWorld world(1);
	Node3D *node = world.add_synced(0, "Thing", _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS));
	MultiplayerSynchronizer *sync = _sync_of(node);
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	const uint64_t then = now - 100000;
	node->set_position(Vector3(1, 0, 0));
	sync->record_lag_history(then, 1.0);
	node->set_position(Vector3(9, 0, 0));
	sync->record_lag_history(now, 1.0);
	REQUIRE(sync->rewind(double(then / 1000) / 1000.0));
	CHECK(node->get_position() == Vector3(1, 0, 0));
	sync->set_multiplayer_authority(world.endpoints[1].peer->id);
	CHECK(node->get_position() == Vector3(9, 0, 0));
}

struct NestedPrediction : public Object {
	GDSOFTCLASS(NestedPrediction, Object);

public:
	MultiplayerSpawner *spawner = nullptr;
	bool fired = false;
	int nested = 0;
	void on_order_changed() {
		if (!fired) {
			fired = true;
			nested = spawner->spawn_predicted(Vector3());
		}
	}
	void free_node(Node *p_node) { memdelete(p_node); }
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] Predicted spawns honor the limit, nested predictions and freeing handlers") {
	LoopbackWorld world(1);
	world.poll();
	Node *container = memnew(Node);
	container->set_name("Spawned");
	world.endpoints[1].root->add_child(container);
	MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);
	spawner->set_name("Spawner");
	spawner->set_spawn_function(callable_mp_static(&_test_spawn_at));
	container->add_child(spawner);
	spawner->set_spawn_path(NodePath(".."));
	spawner->set_spawn_limit(1);
	world.poll();

	const int first = spawner->spawn_predicted(Vector3());
	REQUIRE(first > 0);
	ERR_PRINT_OFF;
	CHECK(spawner->spawn_predicted(Vector3()) == 0);
	ERR_PRINT_ON;
	CHECK(container->get_child_count() == 2);

	NestedPrediction harness;
	harness.spawner = spawner;
	spawner->set_prediction_timeout(0.02);
	spawner->connect("predicted_spawn_failed", callable_mp(&harness, &NestedPrediction::free_node));
	OS::get_singleton()->delay_usec(30000);
	spawner->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
	CHECK(spawner->get_predicted_node(first) == nullptr);
	CHECK(container->get_child_count() == 1);
	spawner->disconnect("predicted_spawn_failed", callable_mp(&harness, &NestedPrediction::free_node));

	spawner->set_spawn_limit(0);
	spawner->set_prediction_timeout(10);
	container->connect("child_order_changed", callable_mp(&harness, &NestedPrediction::on_order_changed));
	const int outer = spawner->spawn_predicted(Vector3());
	container->disconnect("child_order_changed", callable_mp(&harness, &NestedPrediction::on_order_changed));
	REQUIRE(outer > 0);
	REQUIRE(harness.nested > 0);
	CHECK(outer != harness.nested);
	Node *outer_node = spawner->get_predicted_node(outer);
	REQUIRE(outer_node);
	CHECK(outer_node->get_name() == StringName("_Predicted_" + itos(outer)));
}

static int secret_spawn_owner = 0;

static Node *_test_spawn_secret(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	const NodePath secret(".:metadata/secret");
	const NodePath pos(".:position");
	for (const NodePath &prop : { secret, pos }) {
		cfg->add_property(prop);
		cfg->property_set_spawn(prop, true);
		cfg->property_set_replication_mode(prop, SceneReplicationConfig::REPLICATION_MODE_NEVER);
	}
	cfg->property_set_condition(secret, SceneReplicationConfig::CONDITION_OWNER_ONLY);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(cfg);
	sync->set_input_authority(secret_spawn_owner);
	node->add_child(sync);
	return node;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A failed owner spawn packet is retried on the next visibility update") {
	LoopbackWorld world(2);
	world.poll();
	secret_spawn_owner = world.endpoints[1].peer->id;
	Node *containers[3];
	MultiplayerSpawner *spawners[3];
	for (int i = 0; i < 3; i++) {
		containers[i] = memnew(Node);
		containers[i]->set_name("Spawned");
		world.endpoints[i].root->add_child(containers[i]);
		spawners[i] = memnew(MultiplayerSpawner);
		spawners[i]->set_name("Spawner");
		spawners[i]->set_spawn_function(callable_mp_static(&_test_spawn_secret));
		containers[i]->add_child(spawners[i]);
		spawners[i]->set_spawn_path(NodePath(".."));
	}
	world.poll();
	ERR_PRINT_OFF;
	Node *spawned = spawners[0]->spawn(0);
	world.poll();
	ERR_PRINT_ON;
	REQUIRE(spawned);
	CHECK(containers[1]->get_child_count() == 1);
	CHECK(containers[2]->get_child_count() == 2);

	spawned->set_meta("secret", 7);
	_sync_of(spawned)->update_visibility(0);
	world.poll();
	REQUIRE(containers[1]->get_child_count() == 2);
	CHECK(int(containers[1]->get_child(1)->get_meta("secret", 0)) == 7);
	CHECK(containers[2]->get_child_count() == 2);
	secret_spawn_owner = 0;
}

static bool _sync_packet_tick(const Vector<uint8_t> &p_data, uint32_t &r_tick) {
	if (p_data.size() < 11 || (p_data[0] & SceneMultiplayer::CMD_MASK) != SceneMultiplayer::NETWORK_COMMAND_SYNC) {
		return false;
	}
	const uint8_t flags = p_data[0];
	if ((flags & (1 << SceneMultiplayer::CMD_FLAG_3_SHIFT)) || (flags & (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT)) || !(flags & (1 << SceneMultiplayer::CMD_FLAG_2_SHIFT))) {
		return false;
	}
	const int ofs = 3 + ((flags & (1 << SceneMultiplayer::CMD_FLAG_1_SHIFT)) ? 4 : 0) + 2;
	r_tick = decode_uint32(&p_data[ofs]);
	return true;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A late packet does not replace a newer delta baseline in the same slot") {
	LoopbackWorld world(1);
	world.endpoints[0].mp->set_sync_delta_compression(true);
	LocalVector<LoopbackMultiplayerPeer::Tapped> tapped;
	world.endpoints[1].peer->tap = &tapped;
	Ref<SceneReplicationConfig> cfg = _make_wide_config();
	Node3D *server = world.add_synced(0, "Thing", cfg);
	Node3D *client = world.add_synced(1, "Thing", cfg);

	bool have_first = false;
	uint32_t first = 0;
	uint32_t last = 0;
	LoopbackMultiplayerPeer::Tapped stale;
	uint32_t scanned = 0;
	bool aligned = false;
	for (int t = 0; t < 400 && !aligned; t++) {
		server->set_position(Vector3(t % 7, 0, 0));
		world.poll(1);
		for (; scanned < tapped.size(); scanned++) {
			uint32_t tick = 0;
			if (!_sync_packet_tick(tapped[scanned].data, tick)) {
				continue;
			}
			if (!have_first) {
				have_first = true;
				first = tick;
				stale = tapped[scanned];
			}
			last = tick;
		}
		aligned = have_first && last != first && (last - first) % 64 == 0;
	}
	world.endpoints[1].peer->tap = nullptr;
	REQUIRE(aligned);
	REQUIRE(_same_state(server, client));

	world.endpoints[1].peer->deliver(stale.from, stale.data.ptr(), stale.data.size(), stale.mode, stale.channel);
	for (int t = 0; t < 5; t++) {
		server->set_position(Vector3(50 + t, 0, 0));
		world.poll(1);
		CHECK_MESSAGE(_same_state(server, client), vformat("Diverged %d ticks after the late packet.", t));
	}
}

#ifndef PHYSICS_2D_DISABLED
TEST_CASE("[Multiplayer][Netcode][SceneTree] Physics queries see rewound character bodies") {
	LoopbackWorld world(1);
	SceneMultiplayer *server_mp = world.endpoints[0].mp.ptr();
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:position"));
	cfg->property_set_replication_mode(NodePath(".:position"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	CharacterBody2D *server = nullptr;
	for (int i = 0; i < 2; i++) {
		CharacterBody2D *body = memnew(CharacterBody2D);
		body->set_name("Hitbox");
		CollisionShape2D *shape = memnew(CollisionShape2D);
		Ref<CircleShape2D> circle;
		circle.instantiate();
		circle->set_radius(4);
		shape->set_shape(circle);
		body->add_child(shape);
		MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
		sync->set_name("Sync");
		sync->set_replication_config(cfg);
		body->add_child(sync);
		world.endpoints[i].root->add_child(body);
		if (i == 0) {
			server = body;
		}
	}
	server_mp->set_lag_compensation_window(1.0);
	PhysicsServer2D *ps = PhysicsServer2D::get_singleton();
	auto physics_tick = [&]() {
		ps->step(1.0 / 60.0);
		ps->flush_queries();
	};
	// Tests run no frames, so push the node transform to the physics server like a frame would.
	auto move = [&](const Vector2 &p_position) {
		server->set_position(p_position);
		server->force_update_transform();
		ps->body_set_state(server->get_rid(), PhysicsServer2D::BODY_STATE_TRANSFORM, server->get_global_transform());
	};
	auto hits = [&](const Vector2 &p_point) {
		PhysicsDirectSpaceState2D *state = ps->space_get_direct_state(server->get_world_2d()->get_space());
		PhysicsDirectSpaceState2D::PointParameters params;
		params.position = p_point;
		PhysicsDirectSpaceState2D::ShapeResult results[8];
		const int count = state->intersect_point(params, results, 8);
		for (int i = 0; i < count; i++) {
			if (results[i].collider_id == server->get_instance_id()) {
				return true;
			}
		}
		return false;
	};
	world.poll();
	move(Vector2(100, 0));
	physics_tick();
	OS::get_singleton()->delay_usec(5000);
	world.poll(1);
	OS::get_singleton()->delay_usec(30000);
	const double past = OS::get_singleton()->get_ticks_usec() / 1000000.0;
	OS::get_singleton()->delay_usec(30000);
	move(Vector2(300, 0));
	physics_tick();
	world.poll(1);
	REQUIRE(hits(Vector2(300, 0)));
	REQUIRE_FALSE(hits(Vector2(100, 0)));
	const Vector2 velocity = ps->body_get_state(server->get_rid(), PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY);
	REQUIRE(velocity.x > 0);

	REQUIRE(server_mp->rewind(past) == 1);
	CHECK(server->get_position() == Vector2(100, 0));
	CHECK_MESSAGE(hits(Vector2(100, 0)), "Queries made while rewound must test the rewound position.");
	CHECK_FALSE(hits(Vector2(300, 0)));
	server_mp->restore();
	CHECK(hits(Vector2(300, 0)));
	CHECK_FALSE(hits(Vector2(100, 0)));
	CHECK(ps->body_get_mode(server->get_rid()) == PhysicsServer2D::BODY_MODE_KINEMATIC);
	CHECK_MESSAGE(Vector2(ps->body_get_state(server->get_rid(), PhysicsServer2D::BODY_STATE_LINEAR_VELOCITY)) == velocity, "Rewinding must not change the body's velocity, which platforms pass on to characters.");

	move(Vector2(320, 0));
	physics_tick();
	CHECK_MESSAGE(hits(Vector2(320, 0)), "The body must keep moving as a kinematic body after a restore.");
}
#endif // PHYSICS_2D_DISABLED

#ifndef PHYSICS_3D_DISABLED
TEST_CASE("[Multiplayer][Netcode][SceneTree] Physics queries see rewound 3D character bodies") {
	LoopbackWorld world(1);
	SceneMultiplayer *server_mp = world.endpoints[0].mp.ptr();
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:position"));
	cfg->property_set_replication_mode(NodePath(".:position"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	CharacterBody3D *server = nullptr;
	for (int i = 0; i < 2; i++) {
		CharacterBody3D *body = memnew(CharacterBody3D);
		body->set_name("Hitbox3D");
		CollisionShape3D *shape = memnew(CollisionShape3D);
		Ref<SphereShape3D> sphere;
		sphere.instantiate();
		sphere->set_radius(0.5);
		shape->set_shape(sphere);
		body->add_child(shape);
		MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
		sync->set_name("Sync");
		sync->set_replication_config(cfg);
		body->add_child(sync);
		world.endpoints[i].root->add_child(body);
		if (i == 0) {
			server = body;
		}
	}
	server_mp->set_lag_compensation_window(1.0);
	PhysicsServer3D *ps = PhysicsServer3D::get_singleton();
	auto physics_tick = [&]() {
		ps->step(1.0 / 60.0);
		ps->flush_queries();
	};
	auto move = [&](const Vector3 &p_position) {
		server->set_position(p_position);
		server->force_update_transform();
		ps->body_set_state(server->get_rid(), PhysicsServer3D::BODY_STATE_TRANSFORM, server->get_global_transform());
	};
	auto hits = [&](const Vector3 &p_point) {
		PhysicsDirectSpaceState3D *state = ps->space_get_direct_state(server->get_world_3d()->get_space());
		PhysicsDirectSpaceState3D::PointParameters params;
		params.position = p_point;
		PhysicsDirectSpaceState3D::ShapeResult results[8];
		const int count = state->intersect_point(params, results, 8);
		for (int i = 0; i < count; i++) {
			if (results[i].collider_id == server->get_instance_id()) {
				return true;
			}
		}
		return false;
	};
	world.poll();
	move(Vector3(10, 0, 0));
	physics_tick();
	OS::get_singleton()->delay_usec(5000);
	world.poll(1);
	OS::get_singleton()->delay_usec(30000);
	const double past = OS::get_singleton()->get_ticks_usec() / 1000000.0;
	OS::get_singleton()->delay_usec(30000);
	move(Vector3(30, 0, 0));
	physics_tick();
	world.poll(1);
	REQUIRE(hits(Vector3(30, 0, 0)));
	REQUIRE_FALSE(hits(Vector3(10, 0, 0)));
	const Vector3 velocity = ps->body_get_state(server->get_rid(), PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY);

	REQUIRE(server_mp->rewind(past) == 1);
	CHECK(server->get_position() == Vector3(10, 0, 0));
	CHECK_MESSAGE(hits(Vector3(10, 0, 0)), "Queries made while rewound must test the rewound position.");
	CHECK_FALSE(hits(Vector3(30, 0, 0)));
	server_mp->restore();
	CHECK(hits(Vector3(30, 0, 0)));
	CHECK_FALSE(hits(Vector3(10, 0, 0)));
	CHECK(ps->body_get_mode(server->get_rid()) == PhysicsServer3D::BODY_MODE_KINEMATIC);
	CHECK(Vector3(ps->body_get_state(server->get_rid(), PhysicsServer3D::BODY_STATE_LINEAR_VELOCITY)).is_equal_approx(velocity));

	move(Vector3(32, 0, 0));
	physics_tick();
	CHECK_MESSAGE(hits(Vector3(32, 0, 0)), "The body must keep moving as a kinematic body after a restore.");
}
#endif // PHYSICS_3D_DISABLED

TEST_CASE("[Multiplayer][Netcode][SceneTree] Submitted inputs keep their own copy of containers") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const int client_id = world.endpoints[1].peer->id;
	MultiplayerSynchronizer *server_sync = _sync_of(world.add_synced(0, "Player", cfg));
	MultiplayerSynchronizer *client_sync = _sync_of(world.add_synced(1, "Player", cfg));
	server_sync->set_input_authority(client_id);
	client_sync->set_input_authority(client_id);
	world.poll();
	Dictionary input;
	input["move"] = 1;
	client_sync->submit_input(input);
	input["move"] = 0;
	world.poll();
	const Variant got = server_sync->pop_input();
	REQUIRE(got.get_type() == Variant::DICTIONARY);
	CHECK(int(Dictionary(got)["move"]) == 1);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A property getter that disconnects peers during on-change sync is safe") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	for (int clients : { 3, 20 }) {
		LoopbackWorld world(clients);
		Ref<SceneReplicationConfig> cfg;
		cfg.instantiate();
		cfg->add_property(NodePath(".:position"));
		cfg->add_property(NodePath(".:kick"));
		cfg->property_set_replication_mode(NodePath(".:position"), SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
		cfg->property_set_replication_mode(NodePath(".:kick"), SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
		KickingNode3D *server = nullptr;
		for (uint32_t i = 0; i < world.endpoints.size(); i++) {
			// Synchronizers are visited in the order they were added: the getter runs first, and the
			// delta pass keeps going after it.
			KickingNode3D *n = _add_kicking(world.endpoints[i].root, "Player", cfg);
			if (i == 0) {
				server = n;
			}
			for (int k = 0; k < 6; k++) {
				_add_kicking(world.endpoints[i].root, vformat("Other%d", k), cfg);
			}
		}
		ERR_PRINT_OFF;
		world.poll();
		server->mp = world.endpoints[0].mp.ptr();
		// Disconnecting everyone also removes the peer whose delta is being built.
		server->kick_all = true;
		for (int i = 0; i < 4; i++) {
			server->set_position(Vector3(i, 0, 0));
			world.poll();
		}
		ERR_PRINT_ON;
		CHECK(server->kicks == 1);
		CHECK(world.endpoints[0].mp->get_peer_ids().is_empty());
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A lost last input is sent again") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const int client_id = world.endpoints[1].peer->id;
	MultiplayerSynchronizer *server_sync = _sync_of(world.add_synced(0, "Player", cfg));
	MultiplayerSynchronizer *client_sync = _sync_of(world.add_synced(1, "Player", cfg));
	server_sync->set_input_authority(client_id);
	client_sync->set_input_authority(client_id);
	world.poll();
	world.endpoints[1].peer->drop_unreliable = true;
	client_sync->submit_input(42);
	world.poll();
	world.endpoints[1].peer->drop_unreliable = false;
	CHECK(server_sync->pop_input().get_type() == Variant::NIL);
	OS::get_singleton()->delay_usec(MultiplayerSynchronizer::INPUT_RETRY_USEC + 5000);
	world.poll();
	CHECK(server_sync->pop_input() == Variant(42));
	world.poll();
	CHECK(client_sync->get_unacknowledged_input_count() == 0);
	CHECK_FALSE(client_sync->has_inputs_to_send());

	// Inputs that are never acknowledged are not repeated forever.
	client_sync->submit_input(43);
	uint64_t now = OS::get_singleton()->get_ticks_usec();
	int sends = 0;
	while (client_sync->has_inputs_to_send() && sends < 1000) {
		now += MultiplayerSynchronizer::INPUT_RETRY_USEC;
		sends += client_sync->take_inputs_due(now);
	}
	CHECK(sends == MultiplayerSynchronizer::MAX_INPUT_RETRIES + 1);
}

static void _make_spawners(LoopbackWorld &p_world, const Callable &p_function, LocalVector<MultiplayerSpawner *> &r_spawners) {
	for (uint32_t i = 0; i < p_world.endpoints.size(); i++) {
		Node *container = memnew(Node);
		container->set_name("Spawned");
		p_world.endpoints[i].root->add_child(container);
		MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);
		spawner->set_name("Spawner");
		spawner->set_spawn_function(p_function);
		container->add_child(spawner);
		spawner->set_spawn_path(NodePath(".."));
		r_spawners.push_back(spawner);
	}
	p_world.poll();
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relevancy retries spawns that failed to send") {
	LoopbackWorld world(1);
	world.poll();
	LocalVector<MultiplayerSpawner *> spawners;
	_make_spawners(world, callable_mp_static(&_test_spawn_relevant), spawners);
	Node *remote = spawners[1]->get_parent();
	Node3D *viewer = memnew(Node3D);
	world.endpoints[0].root->add_child(viewer);
	world.endpoints[0].mp->set_peer_view_node(world.endpoints[1].peer->id, viewer);
	world.poll();
	Node *spawned = spawners[0]->spawn(0);
	REQUIRE(spawned);
	MultiplayerSynchronizer *sync = _sync_of(spawned);
	auto update = [&]() {
		sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
		world.poll();
	};
	update();
	REQUIRE(remote->get_child_count() == 2);
	viewer->set_position(Vector3(100, 0, 0));
	update();
	REQUIRE(remote->get_child_count() == 1);

	viewer->set_position(Vector3(5, 0, 0));
	world.endpoints[0].peer->refuse_send = true;
	ERR_PRINT_OFF;
	update();
	ERR_PRINT_ON;
	world.endpoints[0].peer->refuse_send = false;
	CHECK(remote->get_child_count() == 1);
	update();
	CHECK_MESSAGE(remote->get_child_count() == 2, "The spawn must be sent once the transport recovers, although nothing moved.");
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] The bandwidth limit includes packet headers") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:visible"));
	cfg->property_set_replication_mode(NodePath(".:visible"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	world.endpoints[0].mp->set_sync_delta_compression(true);
	world.add_synced(0, "Thing", cfg);
	world.add_synced(1, "Thing", cfg);
	world.poll();
	const int limit = 2000;
	world.endpoints[0].mp->set_sync_bandwidth_limit(limit);
	const uint64_t before = world.endpoints[0].peer->bytes_sent;
	const uint64_t start = OS::get_singleton()->get_ticks_usec();
	while (OS::get_singleton()->get_ticks_usec() - start < 400000) {
		world.poll(1);
		OS::get_singleton()->delay_usec(500);
	}
	const double elapsed = (OS::get_singleton()->get_ticks_usec() - start) / 1000000.0;
	const int64_t sent = world.endpoints[0].peer->bytes_sent - before;
	CHECK_MESSAGE(sent < limit * elapsed + 300, vformat("Sent %d bytes in %.3f s over a %d B/s budget.", sent, elapsed, limit));
	CHECK(sent > 0);
}

static Node *_test_spawn_with_syncs(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	for (int i = 0; i < int(p_data); i++) {
		MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
		sync->set_name(i ? "Sync" + itos(i) : String("Sync"));
		sync->set_replication_config(_make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS));
		node->add_child(sync);
	}
	return node;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Predictions with other synchronizers than the authority's are replaced") {
	for (int predicted_syncs : { 1, 3 }) {
		LoopbackWorld world(1);
		world.poll();
		LocalVector<MultiplayerSpawner *> spawners;
		_make_spawners(world, callable_mp_static(&_test_spawn_with_syncs), spawners);
		PredictionSignals signals;
		spawners[1]->connect("predicted_spawn_confirmed", callable_mp(&signals, &PredictionSignals::on_confirmed));
		const int key = spawners[1]->spawn_predicted(predicted_syncs);
		Node *predicted = spawners[1]->get_predicted_node(key);
		REQUIRE(predicted);
		Node3D *authority = Object::cast_to<Node3D>(spawners[0]->spawn_predicted_for(world.endpoints[1].peer->id, key, 2));
		REQUIRE(authority);
		ERR_PRINT_OFF;
		world.poll();
		ERR_PRINT_ON;
		CHECK(signals.confirmed == 0);
		CHECK(predicted->is_queued_for_deletion());
		Node3D *replaced = Object::cast_to<Node3D>(spawners[1]->get_parent()->get_node_or_null(NodePath(authority->get_name())));
		REQUIRE(replaced);
		CHECK(replaced != predicted);
		authority->set_position(Vector3(4, 0, 0));
		world.poll();
		CHECK(replaced->get_position() == Vector3(4, 0, 0));
		if (!predicted->is_inside_tree()) {
			memdelete(predicted);
		}
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] State hidden by a property getter is not sent in the same pass") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	for (int mode : { SceneReplicationConfig::REPLICATION_MODE_ALWAYS, SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE }) {
		for (int hidden : { 1, 2 }) {
			for (bool victim_first : { false, true }) {
				LoopbackWorld world(2);
				Ref<SceneReplicationConfig> cfg = _make_kick_config();
				cfg->property_set_replication_mode(NodePath(".:position"), SceneReplicationConfig::ReplicationMode(mode));
				cfg->property_set_replication_mode(NodePath(".:kick"), SceneReplicationConfig::ReplicationMode(mode));
				KickingNode3D *kickers[3];
				KickingNode3D *victims[3];
				for (int i = 0; i < 3; i++) {
					if (victim_first) {
						victims[i] = _add_kicking(world.endpoints[i].root, "Victim", cfg);
					}
					kickers[i] = _add_kicking(world.endpoints[i].root, "Kicker", cfg);
					if (!victim_first) {
						victims[i] = _add_kicking(world.endpoints[i].root, "Victim", cfg);
					}
				}
				MultiplayerSynchronizer *sync = _sync_of(victims[0]);
				sync->set_visibility_public(false);
				sync->set_visibility_for(world.endpoints[1].peer->id, true);
				sync->set_visibility_for(world.endpoints[2].peer->id, true);
				victims[0]->set_position(Vector3(1, 0, 0));
				world.poll();
				REQUIRE(victims[1]->get_position() == Vector3(1, 0, 0));
				REQUIRE(victims[2]->get_position() == Vector3(1, 0, 0));

				victims[0]->set_position(Vector3(2, 0, 0));
				kickers[0]->hide_peer = world.endpoints[hidden].peer->id;
				kickers[0]->hide_sync = sync;
				world.poll();
				CHECK(kickers[0]->kicks == 1);
				CHECK_MESSAGE(victims[hidden]->get_position() == Vector3(1, 0, 0), "The hidden state must not arrive.");
				CHECK(victims[3 - hidden]->get_position() == Vector3(2, 0, 0));
			}
		}
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Owner states survive synchronizers moving to new slots during sync") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	LoopbackWorld world(2);
	Ref<SceneReplicationConfig> cfg = _make_kick_config();
	cfg->add_property(NodePath(".:scale"));
	cfg->property_set_replication_mode(NodePath(".:scale"), SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_condition(NodePath(".:scale"), SceneReplicationConfig::CONDITION_OWNER_ONLY);
	const int owner = world.endpoints[1].peer->id;
	KickingNode3D *first[3];
	KickingNode3D *trigger = nullptr;
	LocalVector<Node *> others;
	for (int i = 0; i < 3; i++) {
		first[i] = _add_kicking(world.endpoints[i].root, "First", cfg);
		_sync_of(first[i])->set_input_authority(owner);
		KickingNode3D *second = _add_kicking(world.endpoints[i].root, "Second", cfg);
		trigger = i == 0 ? second : trigger;
		for (int k = 0; k < 9; k++) {
			Node *other = _add_kicking(world.endpoints[i].root, vformat("Other%d", k), cfg);
			_sync_of(other)->set_input_authority(owner);
			if (i == 0) {
				others.push_back(other);
			}
		}
	}
	ERR_PRINT_OFF;
	world.poll();
	first[0]->set_position(Vector3(3, 0, 0));
	first[0]->set_scale(Vector3(2, 2, 2));
	trigger->restart_config = cfg;
	trigger->restart_nodes = others;
	trigger->restart_parent = world.endpoints[0].root;
	world.poll(1);
	ERR_PRINT_ON;
	CHECK(trigger->kicks == 1);
	CHECK(first[1]->get_position() == Vector3(3, 0, 0));
	CHECK(first[1]->get_scale().is_equal_approx(Vector3(2, 2, 2)));
	CHECK(first[2]->get_position() == Vector3(3, 0, 0));
	CHECK(first[2]->get_scale().is_equal_approx(Vector3(1, 1, 1)));
}

TEST_CASE("[Multiplayer][Netcode] Replays with overflowing timestamps are rejected") {
	PackedByteArray data = _one_packet_replay();
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	REQUIRE(replay->load(data) == OK);
	// UINT64_MAX after the first packet.
	const uint8_t entry[] = { 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0xFF, 0x01, 1, 0, 0, 0, 0, 2, 2, SceneMultiplayer::NETWORK_COMMAND_RAW, 7 };
	for (uint8_t b : entry) {
		data.push_back(b);
	}
	ERR_PRINT_OFF;
	CHECK(replay->load(data) == ERR_FILE_CORRUPT);
	ERR_PRINT_ON;
}

struct ReplayHandler : public Object {
	MultiplayerReplayPeer *replay = nullptr;
	SceneMultiplayer *mp = nullptr;
	int finished = 0;
	void on_finished() {
		finished++;
		mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
	}
	Ref<MultiplayerPeer> replacement;
	int disconnected = 0;
	void on_disconnected(int p_id) {
		disconnected++;
		mp->set_multiplayer_peer(replacement);
	}
	bool close = false;
	void on_connected(int p_id) {
		if (close) {
			replay->close();
			return;
		}
		OS::get_singleton()->delay_usec(2000);
		replay->set_speed(2.0);
	}
};

TEST_CASE("[Multiplayer][Netcode] Changing the speed or closing while a replay connects is safe") {
	for (bool close : { false, true }) {
		Ref<MultiplayerReplayPeer> replay;
		replay.instantiate();
		REQUIRE(replay->load(_one_packet_replay()) == OK);
		ReplayHandler handler;
		handler.replay = replay.ptr();
		handler.close = close;
		replay->connect("peer_connected", callable_mp(&handler, &ReplayHandler::on_connected));
		replay->poll();
		CHECK(replay->get_position() < 10.0);
		CHECK_FALSE((close && replay->is_finished()));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Seeking a paused replay forward updates interpolated properties") {
	LoopbackWorld world(0);
	LoopbackWorld::Endpoint client;
	client.root = memnew(Node);
	client.root->set_name("Net1");
	SceneTree::get_singleton()->get_root()->add_child(client.root);
	client.mp.instantiate();
	client.peer.instantiate();
	client.peer->id = 1001;
	client.mp->set_multiplayer_peer(client.peer);
	SceneTree::get_singleton()->set_multiplayer(client.mp, client.root->get_path());
	world.endpoints.push_back(client);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	cfg->property_set_interpolation(NodePath(".:position"), SceneReplicationConfig::INTERPOLATION_LINEAR);

	REQUIRE(client.mp->start_recording() == OK);
	const uint64_t start = OS::get_singleton()->get_ticks_usec();
	LoopbackMultiplayerPeer::link(world.endpoints[0].peer.ptr(), client.peer.ptr());
	Node3D *server = world.add_synced(0, "Thing", cfg);
	world.add_synced(1, "Thing", cfg);
	// The position is the recorded time in milliseconds.
	while (OS::get_singleton()->get_ticks_usec() - start < 500000) {
		server->set_position(Vector3((OS::get_singleton()->get_ticks_usec() - start) / 1000.0, 0, 0));
		world.poll(1);
		OS::get_singleton()->delay_usec(5000);
	}
	const PackedByteArray data = client.mp->stop_recording();

	Node *replay_root = memnew(Node);
	replay_root->set_name("Replay");
	SceneTree::get_singleton()->get_root()->add_child(replay_root);
	Ref<SceneMultiplayer> mp;
	mp.instantiate();
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	REQUIRE(replay->load(data) == OK);
	mp->set_multiplayer_peer(replay);
	SceneTree::get_singleton()->set_multiplayer(mp, replay_root->get_path());
	Node3D *thing = memnew(Node3D);
	thing->set_name("Thing");
	replay_root->add_child(thing);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(cfg);
	sync->set_interpolation_delay(0.05);
	thing->add_child(sync);

	while (replay->get_position() < 0.2) {
		mp->poll();
		OS::get_singleton()->delay_usec(2000);
	}
	CHECK(Math::abs(thing->get_position().x - 150) < 40);
	replay->set_paused(true);
	for (double target : { 0.3, 0.4 }) {
		replay->seek(target);
		mp->poll();
		mp->poll();
		CHECK_MESSAGE(Math::abs(thing->get_position().x - (target * 1000 - 50)) < 40, vformat("At %f s the replay shows %s.", target, thing->get_position()));
	}

	const NodePath path = replay_root->get_path();
	memdelete(replay_root);
	SceneTree::get_singleton()->set_multiplayer(Ref<MultiplayerAPI>(), path);
	mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Dropping the last replay reference when it finishes is safe") {
	Ref<SceneMultiplayer> mp;
	mp.instantiate();
	mp->set_root_path(NodePath("/root"));
	Ref<MultiplayerReplayPeer> replay;
	replay.instantiate();
	REQUIRE(replay->load(_one_packet_replay()) == OK);
	const ObjectID id = replay->get_instance_id();
	ReplayHandler handler;
	handler.mp = mp.ptr();
	replay->connect("finished", callable_mp(&handler, &ReplayHandler::on_finished));
	mp->set_multiplayer_peer(replay);
	replay.unref();
	for (int i = 0; i < 20 && handler.finished == 0; i++) {
		mp->poll();
		OS::get_singleton()->delay_usec(1000);
	}
	CHECK(handler.finished == 1);
	CHECK(ObjectDB::get_instance(id) == nullptr);
	CHECK(mp->get_multiplayer_peer().is_null());
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Clearing or replacing the peer while a replay restarts is safe") {
	for (bool replace : { false, true }) {
		CAPTURE(replace);
		Ref<SceneMultiplayer> mp;
		mp.instantiate();
		mp->set_root_path(NodePath("/root"));
		Ref<MultiplayerReplayPeer> replay;
		replay.instantiate();
		REQUIRE(replay->load(_one_packet_replay()) == OK);
		replay->set_paused(true);
		mp->set_multiplayer_peer(replay);
		mp->poll();
		REQUIRE(mp->get_peer_ids().has(1));
		replay->seek(replay->get_length());
		mp->poll();

		ReplayHandler handler;
		handler.mp = mp.ptr();
		Ref<MultiplayerReplayPeer> other;
		if (replace) {
			other.instantiate();
			REQUIRE(other->load(_one_packet_replay()) == OK);
			other->set_paused(true);
			handler.replacement = other;
		}
		mp->connect("peer_disconnected", callable_mp(&handler, &ReplayHandler::on_disconnected));
		replay->seek(0);
		mp->poll();
		CHECK(handler.disconnected == 1);
		CHECK(mp->get_multiplayer_peer() == handler.replacement);
		mp->poll();
		if (replace) {
			CHECK_MESSAGE(mp->get_peer_ids().has(1), "The new peer must connect.");
		}
		mp->disconnect("peer_disconnected", callable_mp(&handler, &ReplayHandler::on_disconnected));
		mp->set_multiplayer_peer(Ref<MultiplayerPeer>());
	}
}

struct ConfigSwapper : public Object {
	LocalVector<Node3D *> nodes; ///< By endpoint.
	Ref<SceneReplicationConfig> new_config;
	int swapped = 0; ///< Endpoint whose update was not sent yet when the config changed.

	void replace(int p_target) {
		swapped = p_target == 1001 ? 2 : 1;
		for (int i : { 0, swapped }) {
			_sync_of(nodes[i])->set_replication_config(new_config);
		}
	}
	void change_range(int p_target) {
		swapped = p_target == 1001 ? 2 : 1;
		for (int i : { 0, swapped }) {
			_sync_of(nodes[i])->get_replication_config()->property_set_quantization_range(NodePath(".:position"), Vector2(-512, 512));
		}
	}
};

TEST_CASE("[Multiplayer][Netcode][SceneTree] Replacing the config while an on-change packet is sent keeps values on their properties") {
	Ref<SceneReplicationConfig> configs[2];
	for (int c = 0; c < 2; c++) {
		configs[c].instantiate();
		for (int i = 0; i < 2; i++) {
			const NodePath prop(i == c ? ".:position" : ".:scale");
			configs[c]->add_property(prop);
			configs[c]->property_set_replication_mode(prop, SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
		}
	}
	const NodePath visible(".:visible"); // Only replicated by the new config.
	configs[1]->add_property(visible);
	configs[1]->property_set_replication_mode(visible, SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
	LoopbackWorld world(2);
	ConfigSwapper swapper;
	swapper.new_config = configs[1];
	for (int i = 0; i < 3; i++) {
		swapper.nodes.push_back(world.add_synced(i, "Thing", configs[0]));
	}
	world.poll();
	swapper.nodes[0]->set_position(Vector3(5, 6, 7));
	swapper.nodes[0]->set_visible(false);
	world.endpoints[0].peer->on_delta_sent = callable_mp(&swapper, &ConfigSwapper::replace);
	for (int i = 0; i < 4; i++) {
		world.poll(1);
		REQUIRE(swapper.swapped != 0);
		CHECK_MESSAGE(swapper.nodes[swapper.swapped]->get_scale().is_equal_approx(Vector3(1, 1, 1)), "The position must not be written to the scale.");
		// The peer that was served first received the old layout, and switches now.
		_sync_of(swapper.nodes[3 - swapper.swapped])->set_replication_config(configs[1]);
		OS::get_singleton()->delay_usec(1000);
	}
	for (int i = 1; i < 3; i++) {
		CHECK(swapper.nodes[i]->get_position() == Vector3(5, 6, 7));
		CHECK_MESSAGE(!swapper.nodes[i]->is_visible(), "Both peers must receive the properties the new config added.");
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Changing a quantization range while an on-change packet is sent encodes with the new range") {
	const NodePath pos(".:position");
	LoopbackWorld world(2);
	ConfigSwapper swapper;
	for (int i = 0; i < 3; i++) {
		Ref<SceneReplicationConfig> cfg;
		cfg.instantiate();
		cfg->add_property(pos);
		cfg->property_set_replication_mode(pos, SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
		cfg->property_set_precision(pos, SceneReplicationConfig::PRECISION_RANGED);
		cfg->property_set_quantization_range(pos, Vector2(-64, 64));
		cfg->property_set_quantization_bits(pos, 16);
		swapper.nodes.push_back(world.add_synced(i, "Thing", cfg));
	}
	world.poll();
	swapper.nodes[0]->set_position(Vector3(10, 20, 30));
	world.endpoints[0].peer->on_delta_sent = callable_mp(&swapper, &ConfigSwapper::change_range);
	for (int i = 0; i < 4; i++) {
		world.poll(1);
		OS::get_singleton()->delay_usec(1000);
	}
	REQUIRE(swapper.swapped != 0);
	const Vector3 got = swapper.nodes[swapper.swapped]->get_position();
	CHECK_MESSAGE(got.distance_to(Vector3(10, 20, 30)) < 0.1, vformat("Got %s.", got));
}

static void _test_replacing_config(SceneReplicationConfig::ReplicationMode p_mode, bool p_in_setter) {
	LoopbackWorld world(1);
	KickingNode3D *nodes[2];
	for (int i = 0; i < 2; i++) {
		// Only the synchronizer keeps the config alive.
		Ref<SceneReplicationConfig> cfg;
		cfg.instantiate();
		for (const char *prop : { ".:kick", ".:position", ".:scale" }) {
			cfg->add_property(NodePath(prop));
			cfg->property_set_replication_mode(NodePath(prop), p_mode);
		}
		nodes[i] = _add_kicking(world.endpoints[i].root, "Kicker", cfg);
	}
	Ref<SceneReplicationConfig> new_config = _make_config(p_mode);
	if (!p_in_setter) {
		world.poll();
		_sync_of(nodes[1])->set_replication_config(new_config);
	}
	KickingNode3D *kicker = nodes[p_in_setter ? 1 : 0];
	kicker->replace_in_setter = p_in_setter;
	kicker->new_config = new_config;
	kicker->config_sync = _sync_of(kicker);
	nodes[0]->set_position(Vector3(1, 2, 3));
	ErrorDetector ed;
	for (int i = 0; i < 8 && kicker->kicks == 0; i++) {
		world.poll(1);
		OS::get_singleton()->delay_usec(1000);
	}
	REQUIRE(kicker->kicks == 1);
	if (p_in_setter) {
		CHECK_MESSAGE(nodes[1]->get_position() == Vector3(1, 2, 3), "The state being applied must be applied completely.");
		_sync_of(nodes[0])->set_replication_config(new_config);
	}
	for (int i = 0; i < 4; i++) {
		world.poll(1);
		OS::get_singleton()->delay_usec(1000);
	}
	CHECK_FALSE(ed.has_error);
	CHECK(nodes[1]->get_position() == Vector3(1, 2, 3));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A property getter or setter that replaces its own config during sync is safe") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	for (bool in_setter : { false, true }) {
		CAPTURE(in_setter);
		_test_replacing_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS, in_setter);
		_test_replacing_config(SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE, in_setter);
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A property getter that frees its own synchronizer during sync is safe") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	LoopbackWorld world(2);
	Ref<SceneReplicationConfig> cfg = _make_kick_config();
	KickingNode3D *nodes[3];
	for (int i = 0; i < 3; i++) {
		nodes[i] = _add_kicking(world.endpoints[i].root, "Kicker", cfg);
	}
	world.poll();
	nodes[0]->free_node = _sync_of(nodes[0]);
	ErrorDetector ed;
	world.poll();
	CHECK(nodes[0]->kicks == 1);
	CHECK_FALSE(ed.has_error);
}

static void _test_restarting_getter(SceneReplicationConfig::ReplicationMode p_mode, bool p_restart_self, bool p_kicker_first) {
	LoopbackWorld world(3);
	Ref<SceneReplicationConfig> cfg = _make_kick_config();
	for (const char *prop : { ".:position", ".:kick" }) {
		cfg->property_set_replication_mode(NodePath(prop), p_mode);
	}
	KickingNode3D *victims[4];
	KickingNode3D *kickers[4];
	for (int i = 0; i < 4; i++) {
		if (p_kicker_first) {
			kickers[i] = _add_kicking(world.endpoints[i].root, "Kicker", cfg);
		}
		victims[i] = _add_kicking(world.endpoints[i].root, "Victim", cfg);
		if (!p_kicker_first) {
			kickers[i] = _add_kicking(world.endpoints[i].root, "Kicker", cfg);
		}
	}
	victims[0]->set_position(Vector3(1, 0, 0));
	world.poll();
	REQUIRE(victims[1]->get_position() == Vector3(1, 0, 0));

	victims[0]->set_position(Vector3(2, 0, 0));
	kickers[0]->set_position(Vector3(3, 0, 0));
	kickers[0]->restart_node = p_restart_self ? kickers[0] : victims[0];
	ErrorDetector ed;
	for (int i = 0; i < 4; i++) {
		world.poll();
		OS::get_singleton()->delay_usec(1000);
	}
	CHECK_FALSE(ed.has_error);
	CHECK(kickers[0]->kicks == 1);
	for (int i = 1; i < 4; i++) {
		CHECK(victims[i]->get_position() == Vector3(2, 0, 0));
		CHECK(kickers[i]->get_position() == Vector3(3, 0, 0));
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] A property getter that restarts a synchronizer during sync is safe") {
	if (!ClassDB::class_exists("KickingNode3D")) {
		GDREGISTER_CLASS(KickingNode3D);
	}
	for (bool restart_self : { false, true }) {
		for (bool kicker_first : { false, true }) {
			CAPTURE(restart_self);
			CAPTURE(kicker_first);
			_test_restarting_getter(SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE, restart_self, kicker_first);
			_test_restarting_getter(SceneReplicationConfig::REPLICATION_MODE_ALWAYS, restart_self, kicker_first);
		}
	}
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Synchronizers freed while an on-change packet is sent are skipped") {
	LoopbackWorld world(1);
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ON_CHANGE);
	LocalVector<Node *> nodes;
	for (int i = 0; i < 8; i++) {
		nodes.push_back(world.add_synced(0, vformat("Node%d", i), cfg));
		world.add_synced(1, vformat("Node%d", i), cfg);
	}
	world.poll();
	LoopbackMultiplayerPeer *peer = world.endpoints[0].peer.ptr();
	world.endpoints[0].mp->set_max_delta_packet_size(128);
	for (Node *n : nodes) {
		Object::cast_to<Node3D>(n)->set_position(Vector3(1, 2, 3));
	}
	peer->deltas_sent = 0;
	peer->free_on_delta = nodes;
	world.poll();
	CHECK(peer->free_on_delta.is_empty());
	CHECK_MESSAGE(peer->deltas_sent == 1, "Nothing is left to send once every node is freed.");
}

static Node *_test_spawn_relevant_metadata(const Variant &p_data) {
	Node3D *node = memnew(Node3D);
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	const NodePath prop(".:metadata/value");
	cfg->add_property(prop);
	cfg->property_set_spawn(prop, true);
	cfg->property_set_replication_mode(prop, SceneReplicationConfig::REPLICATION_MODE_NEVER);
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(cfg);
	sync->set_relevancy_radius(10);
	node->add_child(sync);
	return node;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Relevancy retries spawns whose packet could not be built") {
	LoopbackWorld world(1);
	world.poll();
	LocalVector<MultiplayerSpawner *> spawners;
	_make_spawners(world, callable_mp_static(&_test_spawn_relevant_metadata), spawners);
	Node *remote = spawners[1]->get_parent();
	Node3D *viewer = memnew(Node3D);
	world.endpoints[0].root->add_child(viewer);
	viewer->set_position(Vector3(100, 0, 0));
	world.endpoints[0].mp->set_peer_view_node(world.endpoints[1].peer->id, viewer);
	world.poll();
	Node *spawned = spawners[0]->spawn(0);
	REQUIRE(spawned);
	MultiplayerSynchronizer *sync = _sync_of(spawned);
	auto update = [&]() {
		sync->notification(Node::NOTIFICATION_INTERNAL_PROCESS);
		world.poll();
	};
	update();
	viewer->set_position(Vector3(5, 0, 0));
	ERR_PRINT_OFF;
	update(); // The property doesn't exist yet.
	ERR_PRINT_ON;
	REQUIRE(remote->get_child_count() == 1);
	spawned->set_meta("value", 7);
	update();
	CHECK_MESSAGE(remote->get_child_count() == 2, "The spawn must be sent once its state can be encoded, although nothing moved.");
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Mesh sessions can't be recorded") {
	LoopbackWorld world(0);
	for (int id : { 1001, 1002 }) {
		LoopbackWorld::Endpoint e;
		e.root = memnew(Node);
		e.root->set_name(vformat("Mesh%d", id));
		SceneTree::get_singleton()->get_root()->add_child(e.root);
		e.mp.instantiate();
		e.peer.instantiate();
		e.peer->id = id;
		e.mp->set_multiplayer_peer(e.peer);
		SceneTree::get_singleton()->set_multiplayer(e.mp, e.root->get_path());
		world.endpoints.push_back(e);
	}
	REQUIRE(world.endpoints[1].mp->start_recording() == OK);
	LoopbackMultiplayerPeer::link(world.endpoints[1].peer.ptr(), world.endpoints[2].peer.ptr());
	world.poll();
	REQUIRE(world.endpoints[2].mp->send_bytes({ 1, 2, 3 }, 1001) == OK);
	ERR_PRINT_OFF;
	world.poll();
	CHECK_FALSE(world.endpoints[1].mp->is_recording());
	CHECK(world.endpoints[1].mp->stop_recording().is_empty());
	ERR_PRINT_ON;
}

static MultiplayerSpawner *nested_spawner = nullptr;
static int nested_key = 0;
static Node *_test_spawn_nested(const Variant &p_data) {
	if (int(p_data) == 1) {
		nested_key = nested_spawner->spawn_predicted(0);
	}
	return memnew(Node);
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Predictions made by the spawn function count towards the limit") {
	LoopbackWorld world(1);
	world.poll();
	LocalVector<MultiplayerSpawner *> spawners;
	_make_spawners(world, callable_mp_static(&_test_spawn_nested), spawners);
	nested_spawner = spawners[1];
	spawners[1]->set_spawn_limit(1);
	ERR_PRINT_OFF;
	CHECK(spawners[1]->spawn_predicted(1) > 0);
	ERR_PRINT_ON;
	CHECK(nested_key == 0);
	CHECK(spawners[1]->get_parent()->get_child_count() == 2);
	nested_spawner = nullptr;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Removing a spawner frees its pending predictions") {
	LoopbackWorld world(1);
	world.poll();
	LocalVector<MultiplayerSpawner *> spawners;
	_make_spawners(world, callable_mp_static(&_test_spawn_at), spawners);
	const int key = spawners[1]->spawn_predicted(Vector3());
	Node *predicted = spawners[1]->get_predicted_node(key);
	REQUIRE(predicted);
	spawners[1]->get_parent()->remove_child(spawners[1]);
	CHECK(predicted->is_queued_for_deletion());
	CHECK(spawners[1]->get_predicted_node(key) == nullptr);
	memdelete(spawners[1]);
}

static Node *_test_spawn_named(const Variant &p_data) {
	Node *node = memnew(Node);
	node->set_name(p_data);
	return node;
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Pending predictions give up their name to authority spawns") {
	LoopbackWorld world(1);
	world.poll();
	LocalVector<MultiplayerSpawner *> spawners;
	_make_spawners(world, callable_mp_static(&_test_spawn_named), spawners);
	const int key = spawners[1]->spawn_predicted("Mine");
	Node *predicted = spawners[1]->get_predicted_node(key);
	REQUIRE(predicted);
	const String name = predicted->get_name();
	REQUIRE(spawners[0]->spawn(name));
	ErrorDetector ed;
	world.poll();
	CHECK_FALSE(ed.has_error);
	Node *spawned = spawners[1]->get_parent()->get_node_or_null(NodePath(name));
	REQUIRE(spawned);
	CHECK(spawned != predicted);
	CHECK(spawners[1]->is_predicted(predicted));
}

TEST_CASE("[Multiplayer][Netcode][SceneTree] Editing the replication config in place drops recorded state") {
	LoopbackWorld world(1);
	SceneMultiplayer *server_mp = world.endpoints[0].mp.ptr();
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:position"));
	cfg->property_set_interpolation(NodePath(".:position"), SceneReplicationConfig::INTERPOLATION_LINEAR);
	auto swap_property = [&]() {
		cfg->remove_property(NodePath(".:position"));
		cfg->add_property(NodePath(".:scale"));
		cfg->property_set_interpolation(NodePath(".:scale"), SceneReplicationConfig::INTERPOLATION_LINEAR);
	};

	SUBCASE("Interpolation") {
		Node3D *node = world.add_synced(1, "Thing", cfg);
		MultiplayerSynchronizer *sync = _sync_of(node);
		const uint64_t now = OS::get_singleton()->get_ticks_usec();
		Vector<Variant> state;
		state.push_back(Vector3(5, 0, 0));
		REQUIRE(sync->apply_sync_state(cfg->get_sync_properties(), node, state, true, 1000, now) == OK);
		state.write[0] = Vector3(7, 0, 0);
		REQUIRE(sync->apply_sync_state(cfg->get_sync_properties(), node, state, true, 1100, now) == OK);
		swap_property();
		CHECK_FALSE(sync->process_interpolation(now + 200000));
		CHECK(node->get_scale() == Vector3(1, 1, 1));
	}

	SUBCASE("Lag history") {
		Node3D *node = world.add_synced(0, "Thing", cfg);
		world.add_synced(1, "Thing", cfg);
		server_mp->set_lag_compensation_window(1.0);
		node->set_position(Vector3(5, 0, 0));
		for (int i = 0; i < 3; i++) {
			world.poll(1);
			OS::get_singleton()->delay_usec(3000);
		}
		const double now = OS::get_singleton()->get_ticks_usec() / 1000000.0;
		CHECK(server_mp->rewind(now) == 1);
		node->set_position(Vector3(9, 0, 0));
		swap_property();
		server_mp->restore();
		CHECK_MESSAGE(node->get_position() == Vector3(5, 0, 0), "A property removed while rewound must still be restored.");
		CHECK(server_mp->rewind(now) == 0);
		CHECK(node->get_scale() == Vector3(1, 1, 1));
	}
}

TEST_CASE("[Multiplayer][Netcode] Quantization ranges must fit single precision") {
	Ref<SceneReplicationConfig> cfg = _make_config(SceneReplicationConfig::REPLICATION_MODE_ALWAYS);
	const NodePath pos(".:position");
	cfg->property_set_quantization_range(pos, Vector2(-4, 4));
	ERR_PRINT_OFF;
	cfg->property_set_quantization_range(pos, Vector2(-3e38, 3e38));
	ERR_PRINT_ON;
	CHECK(cfg->property_get_quantization_range(pos) == Vector2(-4, 4));
}

#ifndef PHYSICS_2D_DISABLED
TEST_CASE("[Multiplayer][Netcode][SceneTree] Rewinding moves deeply nested bodies") {
	LoopbackWorld world(1);
	SceneMultiplayer *server_mp = world.endpoints[0].mp.ptr();
	Ref<SceneReplicationConfig> cfg;
	cfg.instantiate();
	cfg->add_property(NodePath(".:position"));
	Node2D *root = memnew(Node2D);
	root->set_name("Deep");
	MultiplayerSynchronizer *sync = memnew(MultiplayerSynchronizer);
	sync->set_name("Sync");
	sync->set_replication_config(cfg);
	root->add_child(sync);
	Node *parent = root;
	for (int i = 0; i < 12; i++) {
		Node2D *child = memnew(Node2D);
		parent->add_child(child);
		parent = child;
	}
	StaticBody2D *body = memnew(StaticBody2D);
	parent->add_child(body);
	world.endpoints[0].root->add_child(root);
	server_mp->set_lag_compensation_window(1.0);
	PhysicsServer2D *ps = PhysicsServer2D::get_singleton();
	auto physics_x = [&]() {
		return Transform2D(ps->body_get_state(body->get_rid(), PhysicsServer2D::BODY_STATE_TRANSFORM)).get_origin().x;
	};
	root->set_position(Vector2(100, 0));
	world.poll(1);
	OS::get_singleton()->delay_usec(20000);
	const double past = OS::get_singleton()->get_ticks_usec() / 1000000.0;
	OS::get_singleton()->delay_usec(20000);
	root->set_position(Vector2(300, 0));
	world.poll(1);
	REQUIRE(server_mp->rewind(past) == 1);
	CHECK(physics_x() == doctest::Approx(100));
	server_mp->restore();
	CHECK(physics_x() == doctest::Approx(300));
}
#endif // PHYSICS_2D_DISABLED

} // namespace TestNetcodeLoopback

#endif // _3D_DISABLED
