/**************************************************************************/
/*  test_wsl_peer.h                                                       */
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

#ifndef WEB_ENABLED

#include "tests/test_macros.h"

#include "../websocket_multiplayer_peer.h"
#include "../websocket_peer.h"

#include "core/io/stream_peer_tcp.h"
#include "core/io/tcp_server.h"
#include "core/os/os.h"

namespace TestWSLPeer {

struct WSLTestPair {
	Ref<TCPServer> listener;
	Ref<StreamPeerTCP> client;
	Ref<WebSocketPeer> server;

	bool start() {
		listener.instantiate();
		if (listener->listen(0, IPAddress("127.0.0.1")) != OK) {
			return false;
		}
		client.instantiate();
		if (client->connect_to_host(IPAddress("127.0.0.1"), listener->get_local_port()) != OK) {
			return false;
		}
		for (int i = 0; i < 1000 && !listener->is_connection_available(); i++) {
			client->poll();
			OS::get_singleton()->delay_usec(1000);
		}
		if (!listener->is_connection_available()) {
			return false;
		}
		server = Ref<WebSocketPeer>(WebSocketPeer::create());
		if (server->accept_stream(listener->take_connection()) != OK) {
			return false;
		}
		for (int i = 0; i < 1000 && client->get_status() != StreamPeerTCP::STATUS_CONNECTED; i++) {
			client->poll();
			OS::get_singleton()->delay_usec(1000);
		}
		return client->get_status() == StreamPeerTCP::STATUS_CONNECTED;
	}

	void send(const String &p_text) {
		CharString cs = p_text.utf8();
		client->put_data((const uint8_t *)cs.get_data(), cs.length());
	}

	void send_frame(bool p_fin, uint8_t p_opcode, const String &p_payload) {
		CharString cs = p_payload.utf8();
		Vector<uint8_t> frame;
		frame.push_back((p_fin ? 0x80 : 0) | p_opcode);
		frame.push_back(0x80 | (uint8_t)cs.length());
		for (int i = 0; i < 4; i++) {
			frame.push_back(0);
		}
		for (int i = 0; i < cs.length(); i++) {
			frame.push_back(cs[i]);
		}
		client->put_data(frame.ptr(), frame.size());
	}

	void pump(int p_rounds = 50) {
		for (int i = 0; i < p_rounds; i++) {
			client->poll();
			server->poll();
			int available = client->get_status() == StreamPeerTCP::STATUS_CONNECTED ? client->get_available_bytes() : 0;
			if (available > 0) {
				Vector<uint8_t> discard;
				discard.resize(available);
				int read = 0;
				client->get_partial_data(discard.ptrw(), available, read);
			}
			OS::get_singleton()->delay_usec(1000);
		}
	}

	void stop() {
		server->close(-1);
		client->disconnect_from_host();
		listener->stop();
	}
};

TEST_CASE("[Network][WebSocket] Server rejects a request line without an HTTP version") {
	WSLTestPair p;
	REQUIRE(p.start());
	ERR_PRINT_OFF;
	p.send("GET /\r\na:b\r\nc:d\r\ne:f\r\n\r\n");
	p.pump();
	ERR_PRINT_ON;
	CHECK(p.server->get_ready_state() == WebSocketPeer::STATE_CLOSED);
	p.stop();
}

TEST_CASE("[Network][WebSocket] Server closes on oversized handshake headers") {
	WSLTestPair p;
	REQUIRE(p.start());
	String big = "GET / HTTP/1.1\r\nx: ";
	for (int i = 0; i < 5000; i++) {
		big += "a";
	}
	p.send(big);
	p.pump();
	CHECK(p.server->get_ready_state() == WebSocketPeer::STATE_CLOSED);
	p.stop();
}

TEST_CASE("[Network][WebSocket] Control frames inside a fragmented message are not part of it") {
	WSLTestPair p;
	REQUIRE(p.start());
	p.send("GET /chat HTTP/1.1\r\nHost: localhost\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n");
	p.pump();
	REQUIRE(p.server->get_ready_state() == WebSocketPeer::STATE_OPEN);

	p.send_frame(false, 0x1, "ab");
	p.send_frame(true, 0x9, "ping");
	p.send_frame(true, 0x0, "cd");
	p.send_frame(true, 0x1, "ok");
	p.pump();
	REQUIRE(p.server->get_available_packet_count() == 2);
	const uint8_t *buf = nullptr;
	int len = 0;
	REQUIRE(p.server->get_packet(&buf, len) == OK);
	CHECK(String::utf8((const char *)buf, len) == "abcd");
	REQUIRE(p.server->get_packet(&buf, len) == OK);
	CHECK(String::utf8((const char *)buf, len) == "ok");
	p.stop();
}

TEST_CASE("[Network][WebSocket] Server only accepts allowed origins") {
	const String request = "GET /chat HTTP/1.1\r\nHost: localhost\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n";
	const String origins[] = { "Origin: https://evil.example\r\n", "Origin: https://good.example\r\n", "" };
	const WebSocketPeer::State expected[] = { WebSocketPeer::STATE_CLOSED, WebSocketPeer::STATE_OPEN, WebSocketPeer::STATE_OPEN };
	for (int i = 0; i < 3; i++) {
		WSLTestPair p;
		REQUIRE(p.start());
		Vector<String> allowed;
		allowed.push_back("https://good.example");
		p.server->set_allowed_origins(allowed);
		ERR_PRINT_OFF;
		p.send(request + origins[i] + "\r\n");
		p.pump();
		ERR_PRINT_ON;
		CHECK(p.server->get_ready_state() == expected[i]);
		p.stop();
	}
}

static int _start_ws_server(Ref<WebSocketMultiplayerPeer> &r_server) {
	r_server.instantiate();
	for (int i = 0; i < 20; i++) {
		const int candidate = 30000 + (int)(OS::get_singleton()->get_ticks_usec() % 20000) + i;
		if (r_server->create_server(candidate, IPAddress("127.0.0.1"), Ref<TLSOptions>()) == OK) {
			return candidate;
		}
	}
	return 0;
}

static void _pump_ws(Ref<WebSocketMultiplayerPeer> p_server, Vector<Ref<WebSocketPeer>> &p_clients, int p_rounds = 100) {
	for (int i = 0; i < p_rounds; i++) {
		p_server->poll();
		for (Ref<WebSocketPeer> &c : p_clients) {
			c->poll();
		}
		OS::get_singleton()->delay_usec(1000);
	}
}

static int _count_open(const Vector<Ref<WebSocketPeer>> &p_clients) {
	int open = 0;
	for (const Ref<WebSocketPeer> &c : p_clients) {
		open += c->get_ready_state() == WebSocketPeer::STATE_OPEN;
	}
	return open;
}

TEST_CASE("[Network][WebSocket] Server limits peers and pending handshakes") {
	Ref<WebSocketMultiplayerPeer> server;
	const int port = _start_ws_server(server);
	REQUIRE(port != 0);
	const String url = vformat("ws://127.0.0.1:%d", port);

	SUBCASE("Peers") {
		server->set_max_peers(2);
		Vector<Ref<WebSocketPeer>> clients;
		for (int i = 0; i < 3; i++) {
			Ref<WebSocketPeer> c = Ref<WebSocketPeer>(WebSocketPeer::create());
			REQUIRE(c->connect_to_url(url) == OK);
			clients.push_back(c);
		}
		_pump_ws(server, clients);
		CHECK(_count_open(clients) == 2);
		for (Ref<WebSocketPeer> &c : clients) {
			if (c->get_ready_state() == WebSocketPeer::STATE_OPEN) {
				c->close();
				break;
			}
		}
		_pump_ws(server, clients, 200);
		CHECK_MESSAGE(_count_open(clients) == 2, "A freed slot must admit the waiting peer.");
	}

	SUBCASE("Pending handshakes") {
		server->set_max_pending_handshakes(2);
		server->set_handshake_timeout(0.3);
		Vector<Ref<StreamPeerTCP>> idle;
		for (int i = 0; i < 2; i++) {
			Ref<StreamPeerTCP> t;
			t.instantiate();
			REQUIRE(t->connect_to_host(IPAddress("127.0.0.1"), port) == OK);
			idle.push_back(t);
		}
		Vector<Ref<WebSocketPeer>> none;
		_pump_ws(server, none, 20);
		Vector<Ref<WebSocketPeer>> clients;
		Ref<WebSocketPeer> c = Ref<WebSocketPeer>(WebSocketPeer::create());
		REQUIRE(c->connect_to_url(url) == OK);
		clients.push_back(c);
		_pump_ws(server, clients, 100);
		CHECK_MESSAGE(_count_open(clients) == 0, "Idle connections must hold every handshake slot.");
		_pump_ws(server, clients, 400);
		CHECK_MESSAGE(_count_open(clients) == 1, "The handshake must proceed once idle connections time out.");
	}
	server->close();
}

} // namespace TestWSLPeer

#endif // WEB_ENABLED
