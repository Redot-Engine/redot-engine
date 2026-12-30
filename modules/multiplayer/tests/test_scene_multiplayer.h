/**************************************************************************/
/*  test_scene_multiplayer.h                                              */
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
 * @file test_scene_multiplayer.h
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "tests/test_macros.h"
#include "tests/test_utils.h"

#include "core/io/marshalls.h"

#include "../multiplayer_spawner.h"
#include "../scene_multiplayer.h"

namespace TestSceneMultiplayer {

class FakeServerPeer : public MultiplayerPeer {
	GDSOFTCLASS(FakeServerPeer, MultiplayerPeer);

	List<Vector<uint8_t>> queue;
	Vector<uint8_t> current;

public:
	void deliver(const Vector<uint8_t> &p_packet) { queue.push_back(p_packet); }

	int get_available_packet_count() const override { return queue.size(); }
	Error get_packet(const uint8_t **r_buffer, int &r_buffer_size) override {
		current = queue.front()->get();
		queue.pop_front();
		*r_buffer = current.ptr();
		r_buffer_size = current.size();
		return OK;
	}
	Error put_packet(const uint8_t *p_buffer, int p_buffer_size) override { return OK; }
	int get_max_packet_size() const override { return 1 << 24; }
	void set_target_peer(int p_peer_id) override {}
	int get_packet_peer() const override { return 1; }
	TransferMode get_packet_mode() const override { return TRANSFER_MODE_RELIABLE; }
	int get_packet_channel() const override { return 0; }
	void disconnect_peer(int p_peer, bool p_force = false) override {}
	bool is_server() const override { return false; }
	void poll() override {}
	void close() override {}
	int get_unique_id() const override { return 2; }
	ConnectionStatus get_connection_status() const override { return CONNECTION_CONNECTED; }
};

static Node *_spawn_test_node(const Variant &p_data) {
	return memnew(Node);
}

static Vector<uint8_t> _make_spawn_packet(uint32_t p_net_id, uint32_t p_sync_len) {
	Vector<uint8_t> packet;
	packet.resize_initialized(27);
	uint8_t *w = packet.ptrw();
	w[0] = SceneMultiplayer::NETWORK_COMMAND_SPAWN;
	w[1] = MultiplayerSpawner::INVALID_ID;
	encode_uint32(1, &w[2]); // Spawner cache ID.
	encode_uint32(p_net_id, &w[6]);
	encode_uint32(p_sync_len, &w[10]);
	encode_uint32(1, &w[14]); // Name length.
	w[18] = 'a';
	encode_uint32(4, &w[19]); // Custom data size, followed by a nil Variant.
	return packet;
}

TEST_CASE("[Multiplayer][SceneMultiplayer][SceneTree] Spawn packets with an overflowing synchronizer count are rejected") {
	Node *root = memnew(Node);
	root->set_name("Client");
	SceneTree::get_singleton()->get_root()->add_child(root);
	const NodePath root_path = root->get_path();
	Ref<SceneMultiplayer> multiplayer;
	multiplayer.instantiate();
	Ref<FakeServerPeer> peer;
	peer.instantiate();
	multiplayer->set_multiplayer_peer(peer);
	SceneTree::get_singleton()->set_multiplayer(multiplayer, root_path);

	MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);
	spawner->set_name("Spawner");
	spawner->set_spawn_function(callable_mp_static(&_spawn_test_node));
	root->add_child(spawner);
	spawner->set_spawn_path(NodePath(".."));
	peer->emit_signal(SNAME("peer_connected"), 1);

	const CharString path = String("Spawner").utf8();
	Vector<uint8_t> simplify;
	simplify.resize_initialized(38 + path.length() + 1);
	simplify.write[0] = SceneMultiplayer::NETWORK_COMMAND_SIMPLIFY_PATH;
	const CharString md5 = multiplayer->get_rpc_md5(spawner).utf8();
	memcpy(simplify.ptrw() + 1, md5.get_data(), md5.length());
	encode_uint32(1, simplify.ptrw() + 34);
	memcpy(simplify.ptrw() + 38, path.get_data(), path.length());
	peer->deliver(simplify);
	multiplayer->poll();

	ERR_PRINT_OFF;
	peer->deliver(_make_spawn_packet(1, 0x40000000));
	multiplayer->poll();
	ERR_PRINT_ON;
	CHECK(root->get_child_count() == 1);

	peer->deliver(_make_spawn_packet(1, 0));
	multiplayer->poll();
	CHECK(root->get_child_count() == 2);

	memdelete(root);
	SceneTree::get_singleton()->set_multiplayer(Ref<MultiplayerAPI>(), root_path);
	multiplayer->set_multiplayer_peer(Ref<MultiplayerPeer>());
}

TEST_CASE("[Multiplayer][SceneMultiplayer] Defaults") {
	Ref<SceneMultiplayer> scene_multiplayer;
	scene_multiplayer.instantiate();

	REQUIRE(scene_multiplayer->has_multiplayer_peer());
	Ref<MultiplayerPeer> multiplayer_peer = scene_multiplayer->get_multiplayer_peer();
	REQUIRE_MESSAGE(Object::cast_to<OfflineMultiplayerPeer>(multiplayer_peer.ptr()) != nullptr, "By default it must be an OfflineMultiplayerPeer instance.");
	CHECK_EQ(scene_multiplayer->poll(), Error::OK);
	CHECK_EQ(scene_multiplayer->get_unique_id(), MultiplayerPeer::TARGET_PEER_SERVER);
	CHECK_EQ(scene_multiplayer->get_peer_ids(), Vector<int>());
	CHECK_EQ(scene_multiplayer->get_remote_sender_id(), 0);
	CHECK_EQ(scene_multiplayer->get_root_path(), NodePath());
	CHECK(scene_multiplayer->get_connected_peers().is_empty());
	CHECK_FALSE(scene_multiplayer->is_refusing_new_connections());
	CHECK_FALSE(scene_multiplayer->is_object_decoding_allowed());
	CHECK(scene_multiplayer->is_server_relay_enabled());
	CHECK_EQ(scene_multiplayer->get_max_sync_packet_size(), 1350);
	CHECK_EQ(scene_multiplayer->get_max_delta_packet_size(), 65535);
	CHECK(scene_multiplayer->is_server());
}

TEST_CASE("[Multiplayer][SceneMultiplayer][SceneTree] SceneTree has a OfflineMultiplayerPeer by default") {
	Ref<SceneMultiplayer> scene_multiplayer = SceneTree::get_singleton()->get_multiplayer();
	REQUIRE(scene_multiplayer->has_multiplayer_peer());

	Ref<MultiplayerPeer> multiplayer_peer = scene_multiplayer->get_multiplayer_peer();
	REQUIRE_MESSAGE(Object::cast_to<OfflineMultiplayerPeer>(multiplayer_peer.ptr()) != nullptr, "By default it must be an OfflineMultiplayerPeer instance.");
}

TEST_CASE("[Multiplayer][SceneMultiplayer][SceneTree] Object configuration add/remove") {
	Ref<SceneMultiplayer> scene_multiplayer;
	scene_multiplayer.instantiate();

	SUBCASE("Returns invalid parameter") {
		CHECK_EQ(scene_multiplayer->object_configuration_add(nullptr, "ImInvalid"), Error::ERR_INVALID_PARAMETER);
		CHECK_EQ(scene_multiplayer->object_configuration_remove(nullptr, "ImInvalid"), Error::ERR_INVALID_PARAMETER);

		NodePath foo_path("/Foo");
		NodePath bar_path("/Bar");
		CHECK_EQ(scene_multiplayer->object_configuration_add(nullptr, foo_path), Error::OK);
		ERR_PRINT_OFF;
		CHECK_EQ(scene_multiplayer->object_configuration_remove(nullptr, bar_path), Error::ERR_INVALID_PARAMETER);
		ERR_PRINT_ON;
	}

	SUBCASE("Sets root path") {
		NodePath foo_path("/Foo");
		CHECK_EQ(scene_multiplayer->object_configuration_add(nullptr, foo_path), Error::OK);

		CHECK_EQ(scene_multiplayer->get_root_path(), foo_path);
	}

	SUBCASE("Unsets root path") {
		NodePath foo_path("/Foo");
		CHECK_EQ(scene_multiplayer->object_configuration_add(nullptr, foo_path), Error::OK);

		CHECK_EQ(scene_multiplayer->object_configuration_remove(nullptr, foo_path), Error::OK);
		CHECK_EQ(scene_multiplayer->get_root_path(), NodePath());
	}

	SUBCASE("Add/Remove a MultiplayerSpawner") {
		Node2D *node = memnew(Node2D);
		MultiplayerSpawner *spawner = memnew(MultiplayerSpawner);

		CHECK_EQ(scene_multiplayer->object_configuration_add(node, spawner), Error::OK);
		CHECK_EQ(scene_multiplayer->object_configuration_remove(node, spawner), Error::OK);

		memdelete(spawner);
		memdelete(node);
	}

	SUBCASE("Add/Remove a MultiplayerSynchronizer") {
		Node2D *node = memnew(Node2D);
		MultiplayerSynchronizer *synchronizer = memnew(MultiplayerSynchronizer);

		CHECK_EQ(scene_multiplayer->object_configuration_add(node, synchronizer), Error::OK);
		CHECK_EQ(scene_multiplayer->object_configuration_remove(node, synchronizer), Error::OK);

		memdelete(synchronizer);
		memdelete(node);
	}
}

TEST_CASE("[Multiplayer][SceneMultiplayer] Root Path") {
	Ref<SceneMultiplayer> scene_multiplayer;
	scene_multiplayer.instantiate();

	SUBCASE("Is set") {
		NodePath foo_path("/Foo");
		scene_multiplayer->set_root_path(foo_path);

		CHECK_EQ(scene_multiplayer->get_root_path(), foo_path);
	}

	SUBCASE("Fails when path is empty") {
		ERR_PRINT_OFF;
		scene_multiplayer->set_root_path(NodePath());
		ERR_PRINT_ON;
	}

	SUBCASE("Fails when path is relative") {
		NodePath foo_path("Foo");
		ERR_PRINT_OFF;
		scene_multiplayer->set_root_path(foo_path);
		ERR_PRINT_ON;

		CHECK_EQ(scene_multiplayer->get_root_path(), NodePath());
	}
}

// This one could be a dummy callback because the current set of test is not actually testing the full auth flow.
static Variant auth_callback(Variant sv, Variant pvav) {
	return Variant();
}

TEST_CASE("[Multiplayer][SceneMultiplayer][SceneTree] Send Authentication") {
	Ref<SceneMultiplayer> scene_multiplayer;
	scene_multiplayer.instantiate();
	SceneTree::get_singleton()->set_multiplayer(scene_multiplayer);
	scene_multiplayer->set_auth_callback(callable_mp_static(auth_callback));

	SUBCASE("Is properly sent") {
		SIGNAL_WATCH(scene_multiplayer.ptr(), "peer_authenticating");

		// Adding a peer to MultiplayerPeer.
		Ref<MultiplayerPeer> multiplayer_peer = scene_multiplayer->get_multiplayer_peer();
		int peer_id = 42;
		multiplayer_peer->emit_signal(SNAME("peer_connected"), peer_id);
		SIGNAL_CHECK("peer_authenticating", { { peer_id } });

		CHECK_EQ(scene_multiplayer->send_auth(peer_id, String("It's me").to_ascii_buffer()), Error::OK);

		Vector<int> expected_peer_ids = { peer_id };
		CHECK_EQ(scene_multiplayer->get_authenticating_peer_ids(), expected_peer_ids);

		SIGNAL_UNWATCH(scene_multiplayer.ptr(), "peer_authenticating");
	}

	SUBCASE("peer_authentication_failed is emitted when a peer is deleted before authentication is completed") {
		SIGNAL_WATCH(scene_multiplayer.ptr(), "peer_authentication_failed");

		// Adding a peer to MultiplayerPeer.
		Ref<MultiplayerPeer> multiplayer_peer = scene_multiplayer->get_multiplayer_peer();
		int peer_id = 42;
		multiplayer_peer->emit_signal(SNAME("peer_connected"), peer_id);
		multiplayer_peer->emit_signal(SNAME("peer_disconnected"), peer_id);
		SIGNAL_CHECK("peer_authentication_failed", { { peer_id } });

		SIGNAL_UNWATCH(scene_multiplayer.ptr(), "peer_authentication_failed");
	}

	SUBCASE("peer_authentication_failed is emitted when authentication timeout") {
		SIGNAL_WATCH(scene_multiplayer.ptr(), "peer_authentication_failed");
		scene_multiplayer->set_auth_timeout(0.01);
		CHECK_EQ(scene_multiplayer->get_auth_timeout(), 0.01);

		// Adding two peesr to MultiplayerPeer.
		Ref<MultiplayerPeer> multiplayer_peer = scene_multiplayer->get_multiplayer_peer();
		int first_peer_id = 42;
		int second_peer_id = 84;
		multiplayer_peer->emit_signal(SNAME("peer_connected"), first_peer_id);
		multiplayer_peer->emit_signal(SNAME("peer_connected"), second_peer_id);

		// Let timeout happens.
		OS::get_singleton()->delay_usec(500000);

		CHECK_EQ(scene_multiplayer->poll(), Error::OK);

		SIGNAL_CHECK("peer_authentication_failed", Array({ { first_peer_id }, { second_peer_id } }));

		SIGNAL_UNWATCH(scene_multiplayer.ptr(), "peer_authentication_failed");
	}

	SUBCASE("Fails when there is no MultiplayerPeer configured") {
		scene_multiplayer->set_multiplayer_peer(nullptr);

		ERR_PRINT_OFF;
		CHECK_EQ(scene_multiplayer->send_auth(42, Vector<uint8_t>()), Error::ERR_UNCONFIGURED);
		ERR_PRINT_ON;
	}

	SUBCASE("Fails when the peer to send the auth is not pending") {
		ERR_PRINT_OFF;
		CHECK_EQ(scene_multiplayer->send_auth(42, String("It's me").to_ascii_buffer()), Error::ERR_INVALID_PARAMETER);
		ERR_PRINT_ON;
	}
}

TEST_CASE("[Multiplayer][SceneMultiplayer][SceneTree] Complete Authentication") {
	Ref<SceneMultiplayer> scene_multiplayer;
	scene_multiplayer.instantiate();
	SceneTree::get_singleton()->set_multiplayer(scene_multiplayer);
	scene_multiplayer->set_auth_callback(callable_mp_static(auth_callback));

	SUBCASE("Is properly completed") {
		Ref<MultiplayerPeer> multiplayer_peer = scene_multiplayer->get_multiplayer_peer();
		int peer_id = 42;
		multiplayer_peer->emit_signal(SNAME("peer_connected"), peer_id);
		CHECK_EQ(scene_multiplayer->send_auth(peer_id, String("It's me").to_ascii_buffer()), Error::OK);

		CHECK_EQ(scene_multiplayer->complete_auth(peer_id), Error::OK);
	}

	SUBCASE("Fails when there is no MultiplayerPeer configured") {
		scene_multiplayer->set_multiplayer_peer(nullptr);

		ERR_PRINT_OFF;
		CHECK_EQ(scene_multiplayer->complete_auth(42), Error::ERR_UNCONFIGURED);
		ERR_PRINT_ON;
	}

	SUBCASE("Fails when the peer to complete the auth is not pending") {
		ERR_PRINT_OFF;
		CHECK_EQ(scene_multiplayer->complete_auth(42), Error::ERR_INVALID_PARAMETER);
		ERR_PRINT_ON;
	}

	SUBCASE("Fails to send auth or completed for a second time") {
		Ref<MultiplayerPeer> multiplayer_peer = scene_multiplayer->get_multiplayer_peer();
		int peer_id = 42;
		multiplayer_peer->emit_signal(SNAME("peer_connected"), peer_id);
		CHECK_EQ(scene_multiplayer->send_auth(peer_id, String("It's me").to_ascii_buffer()), Error::OK);
		CHECK_EQ(scene_multiplayer->complete_auth(peer_id), Error::OK);

		ERR_PRINT_OFF;
		CHECK_EQ(scene_multiplayer->send_auth(peer_id, String("It's me").to_ascii_buffer()), Error::ERR_FILE_CANT_WRITE);
		CHECK_EQ(scene_multiplayer->complete_auth(peer_id), Error::ERR_FILE_CANT_WRITE);
		ERR_PRINT_ON;
	}
}

} // namespace TestSceneMultiplayer
