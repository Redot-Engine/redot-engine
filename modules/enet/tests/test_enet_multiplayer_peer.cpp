/**************************************************************************/
/*  test_enet_multiplayer_peer.cpp                                        */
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

#include "tests/test_macros.h"

#include "../enet_multiplayer_peer.h"

#include "core/io/packet_peer_udp.h"
#include "core/object/message_queue.h"
#include "core/os/os.h"
#include "core/os/thread.h"
#include "tests/test_tools.h"

namespace TestENetMultiplayerPeer {

struct ENetTestWorld {
	Ref<ENetMultiplayerPeer> server;
	Vector<Ref<ENetMultiplayerPeer>> clients;
	Vector<int> client_ids;

	void poll_all() {
		server->poll();
		for (Ref<ENetMultiplayerPeer> &c : clients) {
			c->poll();
		}
		if (MessageQueue::get_singleton()) {
			MessageQueue::get_singleton()->flush();
		}
	}

	bool start(int p_clients) {
		server.instantiate();
		server->set_bind_ip(IPAddress("127.0.0.1"));
		int port = 0;
		for (int i = 0; i < 20; i++) {
			int candidate = 30000 + (int)(OS::get_singleton()->get_ticks_usec() % 20000) + i;
			if (server->create_server(candidate, p_clients) == OK) {
				port = candidate;
				break;
			}
		}
		if (port == 0) {
			return false;
		}
		for (int i = 0; i < p_clients; i++) {
			Ref<ENetMultiplayerPeer> c;
			c.instantiate();
			if (c->create_client("127.0.0.1", port) != OK) {
				return false;
			}
			clients.push_back(c);
			client_ids.push_back(c->get_unique_id());
		}
		uint64_t deadline = OS::get_singleton()->get_ticks_msec() + 5000;
		while (OS::get_singleton()->get_ticks_msec() < deadline) {
			poll_all();
			bool all = true;
			for (Ref<ENetMultiplayerPeer> &c : clients) {
				all = all && c->get_connection_status() == MultiplayerPeer::CONNECTION_CONNECTED;
			}
			if (all) {
				// Let the server finish processing the connect events.
				for (int i = 0; i < 10; i++) {
					poll_all();
					OS::get_singleton()->delay_usec(1000);
				}
				return true;
			}
			OS::get_singleton()->delay_usec(1000);
		}
		return false;
	}

	void stop() {
		for (Ref<ENetMultiplayerPeer> &c : clients) {
			c->close();
		}
		if (server.is_valid()) {
			server->close();
		}
		if (MessageQueue::get_singleton()) {
			MessageQueue::get_singleton()->flush();
		}
	}
};

static Vector<PackedByteArray> _receive(Ref<ENetMultiplayerPeer> p_peer, ENetTestWorld &p_world, int p_count) {
	Vector<PackedByteArray> out;
	uint64_t deadline = OS::get_singleton()->get_ticks_msec() + 2000;
	while (out.size() < p_count && OS::get_singleton()->get_ticks_msec() < deadline) {
		p_world.poll_all();
		while (p_peer->get_available_packet_count() > 0) {
			const uint8_t *buf = nullptr;
			int len = 0;
			p_peer->get_packet(&buf, len);
			PackedByteArray pkt;
			pkt.resize(len);
			memcpy(pkt.ptrw(), buf, len);
			out.push_back(pkt);
		}
		OS::get_singleton()->delay_usec(500);
	}
	return out;
}

static Error _put(Ref<ENetMultiplayerPeer> p_peer, const PackedByteArray &p_data) {
	return p_peer->put_packet(p_data.ptr(), p_data.size());
}

static PackedByteArray _make_packet(int p_tag, int p_size) {
	PackedByteArray p;
	p.resize(p_size);
	for (int i = 0; i < p_size; i++) {
		p.write[i] = (uint8_t)(p_tag + i);
	}
	return p;
}

void test_reliable_packets_arrive_in_order_both_ways() {
	ENetTestWorld w;
	REQUIRE(w.start(2));

	w.server->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	w.server->set_target_peer(w.client_ids[1]);
	for (int i = 0; i < 5; i++) {
		CHECK(_put(w.server, _make_packet(i, 64)) == OK);
	}
	w.clients[0]->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	w.clients[0]->set_target_peer(1);
	for (int i = 0; i < 3; i++) {
		CHECK(_put(w.clients[0], _make_packet(100 + i, 32)) == OK);
	}

	Vector<PackedByteArray> to_client = _receive(w.clients[1], w, 5);
	REQUIRE(to_client.size() == 5);
	for (int i = 0; i < 5; i++) {
		CHECK(to_client[i] == _make_packet(i, 64));
	}
	CHECK(w.clients[0]->get_available_packet_count() == 0);

	Vector<PackedByteArray> to_server = _receive(w.server, w, 3);
	REQUIRE(to_server.size() == 3);
	for (int i = 0; i < 3; i++) {
		CHECK(to_server[i] == _make_packet(100 + i, 32));
	}
	w.stop();
}

void test_broadcast_and_exclusion() {
	ENetTestWorld w;
	REQUIRE(w.start(3));

	w.server->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	w.server->set_target_peer(0);
	CHECK(_put(w.server, _make_packet(7, 16)) == OK);
	w.server->set_target_peer(-w.client_ids[2]);
	CHECK(_put(w.server, _make_packet(9, 16)) == OK);

	for (int i = 0; i < 2; i++) {
		Vector<PackedByteArray> got = _receive(w.clients[i], w, 2);
		REQUIRE(got.size() == 2);
		CHECK(got[0] == _make_packet(7, 16));
		CHECK(got[1] == _make_packet(9, 16));
	}
	Vector<PackedByteArray> excluded = _receive(w.clients[2], w, 2);
	REQUIRE(excluded.size() == 1);
	CHECK(excluded[0] == _make_packet(7, 16));
	w.stop();
}

void test_packets_sent_in_one_frame_share_datagrams() {
	ENetTestWorld w;
	REQUIRE(w.start(1));

	w.server->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_UNRELIABLE);
	w.server->set_target_peer(w.client_ids[0]);
	w.server->get_host()->pop_statistic(ENetConnection::HOST_TOTAL_SENT_PACKETS);
	for (int i = 0; i < 8; i++) {
		CHECK(_put(w.server, _make_packet(i, 40)) == OK);
	}
	MessageQueue::get_singleton()->flush();
	// One datagram for the batch; ENet may add one of its own (a ping or acknowledgment) on slow machines.
	const uint32_t datagrams = w.server->get_host()->pop_statistic(ENetConnection::HOST_TOTAL_SENT_PACKETS);
	CHECK_MESSAGE(datagrams >= 1, vformat("Sent %d datagrams.", datagrams));
	CHECK_MESSAGE(datagrams <= 2, vformat("Packets of one frame must share datagrams, sent %d.", datagrams));

	Vector<PackedByteArray> got = _receive(w.clients[0], w, 8);
	REQUIRE(got.size() == 8);
	for (int i = 0; i < 8; i++) {
		CHECK(got[i] == _make_packet(i, 40));
	}
	w.stop();
}

static int _start_server(Ref<ENetMultiplayerPeer> &r_server, int p_channels) {
	r_server.instantiate();
	r_server->set_bind_ip(IPAddress("127.0.0.1"));
	for (int i = 0; i < 20; i++) {
		int candidate = 30000 + (int)(OS::get_singleton()->get_ticks_usec() % 20000) + i;
		if (r_server->create_server(candidate, 4, p_channels) == OK) {
			return candidate;
		}
	}
	return 0;
}

static int _raw_connect_and_count(Ref<ENetMultiplayerPeer> p_server, int p_port, int p_channels, uint32_t p_id) {
	Ref<ENetConnection> client;
	client.instantiate();
	if (client->create_host(1, 0) != OK) {
		return -1;
	}
	client->connect_to_host("127.0.0.1", p_port, p_channels, p_id);
	for (int i = 0; i < 200; i++) {
		p_server->poll();
		ENetConnection::Event event;
		while (client->service(0, event) > ENetConnection::EVENT_NONE) {
			event = ENetConnection::Event();
		}
		OS::get_singleton()->delay_usec(1000);
	}
	p_server->poll();
	List<Ref<ENetPacketPeer>> peers;
	p_server->get_host()->get_peers(peers);
	client->destroy();
	return peers.size();
}

void test_server_applies_the_configured_channel_limit() {
	Ref<ENetMultiplayerPeer> server;
	REQUIRE(_start_server(server, 3) != 0);
	CHECK(server->get_host()->get_max_channels() == 5);
	server->close();
}

void test_server_rejects_invalid_peer_ids_and_too_few_channels() {
	Ref<ENetMultiplayerPeer> server;
	const int port = _start_server(server, 3);
	REQUIRE(port != 0);
	CHECK(_raw_connect_and_count(server, port, 0, 0x80000005u) == 0);
	CHECK(_raw_connect_and_count(server, port, 1, 12345) == 0);
	CHECK(_raw_connect_and_count(server, port, 2, 12346) == 1);
	CHECK(_raw_connect_and_count(server, port, 5, 12347) == 2); // The previous client has not timed out yet.
	server->close();

	Ref<ENetMultiplayerPeer> open_server;
	const int open_port = _start_server(open_server, 0);
	REQUIRE(open_port != 0);
	CHECK(_raw_connect_and_count(open_server, open_port, 1, 12348) == 0);
	CHECK(_raw_connect_and_count(open_server, open_port, 2, 12349) == 1);
	open_server->close();
}

static Ref<ENetMultiplayerPeer> disconnect_server;
static Vector<int> disconnect_targets;
static int disconnect_events = 0;

static void _send_to_remaining(int p_id) {
	disconnect_events++;
	disconnect_targets.erase(p_id);
	for (int id : disconnect_targets) {
		disconnect_server->set_target_peer(id);
		disconnect_server->put_packet(_make_packet(id, 8).ptr(), 8);
	}
}

void test_sending_to_peers_that_disconnected_in_the_same_poll_does_not_error() {
	ENetTestWorld w;
	REQUIRE(w.start(3));
	disconnect_server = w.server;
	disconnect_targets = w.client_ids;
	disconnect_events = 0;
	w.server->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	w.server->connect("peer_disconnected", callable_mp_static(&_send_to_remaining));
	w.clients[0]->close();
	w.clients[1]->close();
	OS::get_singleton()->delay_usec(200000);
	{
		ErrorDetector ed;
		w.server->poll();
		CHECK_FALSE(ed.has_error);
	}
	CHECK(disconnect_events == 2);
	int received = 0;
	for (int i = 0; i < 200 && received < 2; i++) {
		w.server->poll();
		w.clients[2]->poll();
		while (w.clients[2]->get_available_packet_count() > 0) {
			const uint8_t *buf = nullptr;
			int len = 0;
			w.clients[2]->get_packet(&buf, len);
			received++;
		}
		OS::get_singleton()->delay_usec(1000);
	}
	CHECK(received == 2);
	w.server->disconnect("peer_disconnected", callable_mp_static(&_send_to_remaining));
	disconnect_server.unref();
	w.stop();
}

void test_one_poll_drains_a_backlog_of_more_than_256_datagrams() {
	ENetTestWorld w;
	REQUIRE(w.start(1));
	Ref<ENetPacketPeer> to_server = w.clients[0]->get_peer(1);
	REQUIRE(to_server.is_valid());
	const int count = 300;
	uint8_t data[64] = {};
	for (int i = 0; i < count; i++) {
		ENetPacket *packet = enet_packet_create(data, sizeof(data), ENET_PACKET_FLAG_UNSEQUENCED);
		REQUIRE(to_server->send(1, packet) == 0); // Unreliable system channel.
		w.clients[0]->get_host()->flush();
	}
	OS::get_singleton()->delay_usec(200000);
	w.server->poll();
	CHECK(w.server->get_available_packet_count() == count);
	w.stop();
}

void test_server_send_cost_per_frame() {
	const int CLIENTS = 32;
	const int FRAMES = 300;
	const int PACKETS_PER_PEER = 4;
	ENetTestWorld w;
	REQUIRE(w.start(CLIENTS));

	PackedByteArray payload = _make_packet(1, 120);
	w.server->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_UNRELIABLE);
	w.server->get_host()->pop_statistic(ENetConnection::HOST_TOTAL_SENT_PACKETS);

	uint64_t send_usec = 0;
	double datagrams = 0;
	for (int f = 0; f < FRAMES; f++) {
		uint64_t t0 = OS::get_singleton()->get_ticks_usec();
		for (int c = 0; c < CLIENTS; c++) {
			w.server->set_target_peer(w.client_ids[c]);
			for (int p = 0; p < PACKETS_PER_PEER; p++) {
				_put(w.server, payload);
			}
		}
		MessageQueue::get_singleton()->flush();
		send_usec += OS::get_singleton()->get_ticks_usec() - t0;
		datagrams += w.server->get_host()->pop_statistic(ENetConnection::HOST_TOTAL_SENT_PACKETS);

		for (Ref<ENetMultiplayerPeer> &c : w.clients) {
			c->poll();
			while (c->get_available_packet_count() > 0) {
				const uint8_t *buf;
				int len;
				c->get_packet(&buf, len);
			}
		}
		w.server->poll();
		w.server->get_host()->pop_statistic(ENetConnection::HOST_TOTAL_SENT_PACKETS);
	}
	print_line(vformat("ENet send: %d clients x %d packets: %.1f usec/frame, %.1f datagrams/frame",
			CLIENTS, PACKETS_PER_PEER, (double)send_usec / FRAMES, datagrams / FRAMES));
	w.stop();
}

static bool _has_peer(Ref<ENetMultiplayerPeer> p_server, int p_id) {
	ERR_PRINT_OFF;
	const bool has = p_server->get_peer(p_id).is_valid();
	ERR_PRINT_ON;
	return has;
}

static bool _wait_connected(Ref<ENetMultiplayerPeer> p_server, Ref<ENetMultiplayerPeer> p_client) {
	for (int i = 0; i < 3000; i++) {
		p_server->poll();
		p_client->poll();
		if (MessageQueue::get_singleton()) {
			MessageQueue::get_singleton()->flush();
		}
		if (p_client->get_connection_status() == MultiplayerPeer::CONNECTION_CONNECTED && _has_peer(p_server, p_client->get_unique_id())) {
			return true;
		}
		OS::get_singleton()->delay_usec(1000);
	}
	return false;
}

void test_a_client_reusing_a_stale_peer_s_port_never_receives_its_traffic() {
	Ref<ENetMultiplayerPeer> server;
	const int port = _start_server(server, 0);
	REQUIRE(port != 0);
	int local_port = 0;
	int leaked = 0;
	int delivered = 0;
	for (int round = 0; round < 12; round++) {
		Ref<ENetMultiplayerPeer> old_client;
		old_client.instantiate();
		if (local_port == 0) {
			for (int i = 0; i < 20 && local_port == 0; i++) {
				const int candidate = 20000 + (int)(OS::get_singleton()->get_ticks_usec() % 9000) + i;
				if (old_client->create_client("127.0.0.1", port, 0, 0, 0, candidate) == OK) {
					local_port = candidate;
				}
			}
			REQUIRE(local_port != 0);
		} else {
			REQUIRE(old_client->create_client("127.0.0.1", port, 0, 0, 0, local_port) == OK);
		}
		REQUIRE(_wait_connected(server, old_client));
		const int old_id = old_client->get_unique_id();
		server->set_target_peer(old_id);
		for (int i = 0; i < 20; i++) {
			_put(server, _make_packet(0xA0, 8));
		}
		server->poll();
		MessageQueue::get_singleton()->flush();

		// The client times out on its own side and closes without telling the server.
		old_client->get_peer(1)->reset();
		old_client->close();

		Ref<ENetMultiplayerPeer> new_client;
		new_client.instantiate();
		REQUIRE(new_client->create_client("127.0.0.1", port, 0, 0, 0, local_port) == OK);
		REQUIRE(_wait_connected(server, new_client));
		const int new_id = new_client->get_unique_id();
		for (int i = 0; i < 40; i++) {
			if (_has_peer(server, old_id)) {
				server->set_target_peer(old_id);
				_put(server, _make_packet(0xA0, 8));
			}
			server->set_target_peer(new_id);
			_put(server, _make_packet(0xB0, 8));
			server->poll();
			new_client->poll();
			MessageQueue::get_singleton()->flush();
			while (new_client->get_available_packet_count() > 0) {
				const uint8_t *buf = nullptr;
				int len = 0;
				new_client->get_packet(&buf, len);
				if (len > 0 && buf[0] == 0xA0) {
					leaked++;
				} else if (len > 0 && buf[0] == 0xB0) {
					delivered++;
				}
			}
			OS::get_singleton()->delay_usec(1000);
		}
		new_client->close();
		CHECK_FALSE_MESSAGE(_has_peer(server, old_id), "The stale peer must be dropped when its address reconnects.");
		if (_has_peer(server, old_id)) {
			server->disconnect_peer(old_id, true);
		}
		for (int i = 0; i < 20; i++) {
			server->poll();
			OS::get_singleton()->delay_usec(500);
		}
	}
	server->close();
	CHECK_MESSAGE(leaked == 0, vformat("%d packets for the stale peer reached the new connection.", leaked));
	CHECK(delivered > 12 * 30);
}

void test_a_full_server_accepts_only_reconnecting_clients() {
	Ref<ENetMultiplayerPeer> server;
	server.instantiate();
	server->set_bind_ip(IPAddress("127.0.0.1"));
	int port = 0;
	for (int i = 0; i < 20 && port == 0; i++) {
		const int candidate = 30000 + (int)(OS::get_singleton()->get_ticks_usec() % 20000) + i;
		if (server->create_server(candidate, 1) == OK) {
			port = candidate;
		}
	}
	REQUIRE(port != 0);
	Ref<ENetMultiplayerPeer> old_client;
	old_client.instantiate();
	int local_port = 0;
	for (int i = 0; i < 20 && local_port == 0; i++) {
		const int candidate = 20000 + (int)(OS::get_singleton()->get_ticks_usec() % 9000) + i;
		if (old_client->create_client("127.0.0.1", port, 0, 0, 0, candidate) == OK) {
			local_port = candidate;
		}
	}
	REQUIRE(local_port != 0);
	REQUIRE(_wait_connected(server, old_client));
	const int old_id = old_client->get_unique_id();

	Ref<ENetMultiplayerPeer> other;
	other.instantiate();
	REQUIRE(other->create_client("127.0.0.1", port) == OK);
	for (int i = 0; i < 700; i++) {
		server->poll();
		old_client->poll();
		other->poll();
		MessageQueue::get_singleton()->flush();
		OS::get_singleton()->delay_usec(1000);
	}
	CHECK_MESSAGE(other->get_connection_status() == MultiplayerPeer::CONNECTION_CONNECTING, "New clients must not exceed the limit.");
	CHECK(_has_peer(server, old_id));
	other->close();

	old_client->get_peer(1)->reset();
	old_client->close();
	Ref<ENetMultiplayerPeer> new_client;
	new_client.instantiate();
	REQUIRE(new_client->create_client("127.0.0.1", port, 0, 0, 0, local_port) == OK);
	const uint64_t start = OS::get_singleton()->get_ticks_msec();
	CHECK(_wait_connected(server, new_client));
	CHECK_MESSAGE(OS::get_singleton()->get_ticks_msec() - start < 3000, "Reconnecting must not wait for the old connection to time out, which takes at least 5 seconds.");
	CHECK_FALSE(_has_peer(server, old_id));
	new_client->close();
	server->close();
}

void test_a_connect_that_enet_rejects_does_not_drop_the_live_peer_at_its_address() {
	ENetTestWorld w;
	REQUIRE(w.start(1));
	ENetProtocolConnect connect = {};
	connect.header.command = int(ENET_PROTOCOL_COMMAND_CONNECT) | int(ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE);
	connect.connectID = 0x5A5A5A5A; // channelCount stays 0.
	PackedByteArray datagram;
	datagram.resize(2 + sizeof(connect));
	datagram.write[0] = 0x0F; // Peer ID 0xFFF, no flags.
	datagram.write[1] = 0xFF;
	memcpy(datagram.ptrw() + 2, &connect, sizeof(connect));
	w.clients[0]->get_host()->socket_send("127.0.0.1", w.server->get_host()->get_local_port(), datagram);
	for (int i = 0; i < 50; i++) {
		w.poll_all();
		OS::get_singleton()->delay_usec(1000);
	}
	CHECK(_has_peer(w.server, w.client_ids[0]));
	CHECK(w.clients[0]->get_connection_status() == MultiplayerPeer::CONNECTION_CONNECTED);
	w.stop();
}

void test_an_unverified_connect_does_not_drop_the_live_peer_at_its_address() {
	ENetTestWorld w;
	REQUIRE(w.start(1));
	ENetProtocolConnect connect = {};
	connect.header.command = int(ENET_PROTOCOL_COMMAND_CONNECT) | int(ENET_PROTOCOL_COMMAND_FLAG_ACKNOWLEDGE);
	connect.header.channelID = 0xFF;
	connect.header.reliableSequenceNumber = ENET_HOST_TO_NET_16(1);
	connect.outgoingPeerID = ENET_HOST_TO_NET_16(7); // Nobody answers the server's reply.
	connect.incomingSessionID = connect.outgoingSessionID = 0xFF;
	connect.mtu = ENET_HOST_TO_NET_32(1400);
	connect.windowSize = ENET_HOST_TO_NET_32(65536);
	connect.channelCount = ENET_HOST_TO_NET_32(3);
	connect.data = ENET_HOST_TO_NET_32(4242);
	for (int n = 0; n < 5; n++) {
		connect.connectID = 0x5A5A5A5A + n;
		PackedByteArray datagram;
		datagram.resize(sizeof(ENetProtocolHeader) + sizeof(connect));
		datagram.fill(0);
		datagram.write[0] = 0x8F; // Peer ID 0xFFF with a sent time.
		datagram.write[1] = 0xFF;
		memcpy(datagram.ptrw() + sizeof(ENetProtocolHeader), &connect, sizeof(connect));
		w.clients[0]->get_host()->socket_send("127.0.0.1", w.server->get_host()->get_local_port(), datagram);
		for (int i = 0; i < 20; i++) {
			w.poll_all();
			OS::get_singleton()->delay_usec(1000);
		}
	}
	CHECK(_has_peer(w.server, w.client_ids[0]));
	CHECK(w.clients[0]->get_connection_status() == MultiplayerPeer::CONNECTION_CONNECTED);
	w.stop();
}

void test_packets_sent_right_before_a_disconnect_are_transmitted() {
	ENetTestWorld w;
	REQUIRE(w.start(1));
	w.server->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
	w.server->set_target_peer(w.client_ids[0]);
	w.server->get_host()->pop_statistic(ENetConnection::HOST_TOTAL_SENT_PACKETS);
	CHECK(_put(w.server, _make_packet(1, 40)) == OK);
	w.server->disconnect_peer(w.client_ids[0]);
	CHECK(w.server->get_host()->pop_statistic(ENetConnection::HOST_TOTAL_SENT_PACKETS) == 2);
	MessageQueue::get_singleton()->flush();
	w.stop();
}

static void _fuzz_enet_server(int p_datagrams, uint32_t p_seed) {
	ENetTestWorld w;
	REQUIRE(w.start(1));
	const int port = w.server->get_host()->get_local_port();
	Ref<PacketPeerUDP> attacker;
	attacker.instantiate();
	REQUIRE(attacker->connect_to_host(IPAddress("127.0.0.1"), port) == OK);
	uint32_t rng = p_seed * 2654435761u + 1;
	auto next = [&rng]() {
		rng ^= rng << 13;
		rng ^= rng >> 17;
		rng ^= rng << 5;
		return rng;
	};
	auto peer_count = [&w]() {
		List<Ref<ENetPacketPeer>> peers;
		w.server->get_host()->get_peers(peers);
		return int(peers.size());
	};
	const int peers_before = peer_count();
	uint8_t buf[1500];
	int received = 0;
	ERR_PRINT_OFF;
	for (int i = 0; i < p_datagrams; i++) {
		const int len = 1 + next() % 1400;
		for (int b = 0; b < len; b++) {
			buf[b] = uint8_t(next());
		}
		if (len >= 4 && next() % 2) {
			// ENet header: peer id and flags, session bits, sent time.
			buf[0] = uint8_t(next() % 3 == 0 ? 0xFF : next() & 0x0F);
			buf[1] = uint8_t(next() % 4 == 0 ? 0xFF : next() & 0x03);
			buf[4 % len] = uint8_t(1 + next() % 12);
		}
		attacker->put_packet(buf, len);
		if (i % 32 == 31) {
			w.server->poll();
			while (w.server->get_available_packet_count() > 0) {
				const uint8_t *pkt = nullptr;
				int pkt_len = 0;
				w.server->get_packet(&pkt, pkt_len);
			}
		}
		if (i % 256 == 255) {
			w.clients[0]->set_target_peer(1);
			w.clients[0]->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_RELIABLE);
			const PackedByteArray msg = _make_packet(i & 0xFF, 32);
			w.clients[0]->put_packet(msg.ptr(), msg.size());
			for (int k = 0; k < 50; k++) {
				w.poll_all();
				bool got = false;
				while (w.server->get_available_packet_count() > 0) {
					const uint8_t *pkt = nullptr;
					int pkt_len = 0;
					const int from = w.server->get_packet_peer();
					w.server->get_packet(&pkt, pkt_len);
					got = got || (from == w.client_ids[0] && pkt_len == msg.size() && memcmp(pkt, msg.ptr(), pkt_len) == 0);
				}
				if (got) {
					received++;
					break;
				}
				OS::get_singleton()->delay_usec(1000);
			}
		}
	}
	ERR_PRINT_ON;
	CHECK(w.clients[0]->get_connection_status() == MultiplayerPeer::CONNECTION_CONNECTED);
	CHECK_MESSAGE(received == p_datagrams / 256, vformat("The real client got %d of %d messages through.", received, p_datagrams / 256));
	CHECK_MESSAGE(peer_count() <= peers_before + 4, "Garbage datagrams created peers on the server.");
	w.stop();
}

void test_garbage_datagrams_do_not_disturb_a_server() {
	_fuzz_enet_server(8192, 1);
}

void test_deep_enet_datagram_fuzz() {
	for (uint32_t seed = 1; seed <= 8; seed++) {
		_fuzz_enet_server(200000, seed);
	}
}

#ifdef THREADS_ENABLED
static bool _connect_pair(Ref<ENetConnection> &r_a, Ref<ENetConnection> &r_b) {
	r_a.instantiate();
	r_b.instantiate();
	int port = 0;
	for (int i = 0; i < 20 && port == 0; i++) {
		const int candidate = 30000 + (int)(OS::get_singleton()->get_ticks_usec() % 20000) + i;
		if (r_a->create_host_bound(IPAddress("127.0.0.1"), candidate, 1) == OK) {
			port = candidate;
		}
	}
	if (port == 0 || r_b->create_host(1) != OK || r_b->connect_to_host("127.0.0.1", port, 0).is_null()) {
		return false;
	}
	const uint64_t deadline = OS::get_singleton()->get_ticks_msec() + 5000;
	while (OS::get_singleton()->get_ticks_msec() < deadline) {
		ENetConnection::Event event_a;
		ENetConnection::Event event_b;
		r_a->service(1, event_a);
		r_b->service(1, event_b);
		List<Ref<ENetPacketPeer>> a_peers;
		List<Ref<ENetPacketPeer>> b_peers;
		r_a->get_peers(a_peers);
		r_b->get_peers(b_peers);
		if (a_peers.size() == 1 && b_peers.size() == 1 && a_peers.front()->get()->get_state() == ENetPacketPeer::STATE_CONNECTED && b_peers.front()->get()->get_state() == ENetPacketPeer::STATE_CONNECTED) {
			return true;
		}
	}
	return false;
}

struct MeshBroadcastJob {
	Ref<ENetMultiplayerPeer> peer;
	PackedByteArray data;
	Error err = FAILED;
};

static void _mesh_broadcast(void *p_job) {
	MeshBroadcastJob *job = static_cast<MeshBroadcastJob *>(p_job);
	job->peer->set_target_peer(0);
	job->peer->set_transfer_mode(MultiplayerPeer::TRANSFER_MODE_UNRELIABLE);
	job->err = _put(job->peer, job->data);
}

void test_unreliable_mesh_broadcasts_from_a_thread_reach_every_peer() {
	const int count = 3;
	Ref<ENetMultiplayerPeer> mesh[count];
	for (int i = 0; i < count; i++) {
		mesh[i].instantiate();
		REQUIRE(mesh[i]->create_mesh(i + 1) == OK);
	}
	for (int i = 0; i < count; i++) {
		for (int j = i + 1; j < count; j++) {
			Ref<ENetConnection> a;
			Ref<ENetConnection> b;
			REQUIRE(_connect_pair(a, b));
			REQUIRE(mesh[i]->add_mesh_peer(j + 1, a) == OK);
			REQUIRE(mesh[j]->add_mesh_peer(i + 1, b) == OK);
		}
	}
	// Off the main thread each send is flushed right away, which releases sent unreliable packets.
	MeshBroadcastJob job;
	job.peer = mesh[0];
	job.data = _make_packet(7, 64);
	Thread thread;
	thread.start(_mesh_broadcast, &job);
	thread.wait_to_finish();
	CHECK(job.err == OK);
	for (int k = 1; k < count; k++) {
		PackedByteArray got;
		const uint64_t deadline = OS::get_singleton()->get_ticks_msec() + 2000;
		while (got.is_empty() && OS::get_singleton()->get_ticks_msec() < deadline) {
			for (int i = 0; i < count; i++) {
				mesh[i]->poll();
			}
			while (mesh[k]->get_available_packet_count() > 0) {
				const uint8_t *buf = nullptr;
				int len = 0;
				mesh[k]->get_packet(&buf, len);
				got.resize(len);
				memcpy(got.ptrw(), buf, len);
			}
			OS::get_singleton()->delay_usec(500);
		}
		CHECK_MESSAGE(got == job.data, vformat("Mesh peer %d must receive the broadcast intact.", k + 1));
	}
	for (int i = 0; i < count; i++) {
		mesh[i]->close();
	}
}
#endif // THREADS_ENABLED

} // namespace TestENetMultiplayerPeer
