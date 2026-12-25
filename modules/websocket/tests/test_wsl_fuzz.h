/**************************************************************************/
/*  test_wsl_fuzz.h                                                       */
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

#include "test_wsl_peer.h"

#include "core/crypto/crypto_core.h"
#include "core/os/memory.h"

namespace TestWSLFuzz {

using namespace TestWSLPeer;

struct WSRng {
	uint64_t state;
	explicit WSRng(uint64_t p_seed) :
			state(p_seed * 0x9E3779B97F4A7C15ULL + 7) {}
	uint32_t next() {
		state ^= state << 13;
		state ^= state >> 7;
		state ^= state << 17;
		return uint32_t(state >> 16);
	}
	uint32_t below(uint32_t p_n) { return p_n ? next() % p_n : 0; }
};

static const char *WS_REQUEST = "GET /chat HTTP/1.1\r\nHost: localhost\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Key: dGhlIHNhbXBsZSBub25jZQ==\r\nSec-WebSocket-Version: 13\r\n\r\n";

static Vector<uint8_t> _random_frame(WSRng &p_rng, bool p_masked) {
	Vector<uint8_t> f;
	static const uint8_t opcodes[] = { 0x0, 0x1, 0x2, 0x8, 0x9, 0xA, 0x3, 0x7, 0xB, 0xF };
	uint8_t b0 = opcodes[p_rng.below(sizeof(opcodes))];
	if (p_rng.below(4)) {
		b0 |= 0x80;
	}
	if (p_rng.below(10) == 0) {
		b0 |= uint8_t((1 + p_rng.below(7)) << 4);
	}
	f.push_back(b0);
	const bool mask = p_rng.below(10) ? p_masked : !p_masked;
	uint64_t payload = p_rng.below(4) ? p_rng.below(126) : p_rng.below(70000);
	uint64_t claimed = payload;
	switch (p_rng.below(8)) {
		case 0:
			claimed = 0xFFFFFFFFFFFFFFFFULL;
			break;
		case 1:
			claimed = 0x7FFFFFFFFFFFFFFFULL;
			break;
		case 2:
			claimed = payload + 1 + p_rng.below(1000);
			break;
		default:
			break;
	}
	if (claimed < 126) {
		f.push_back((mask ? 0x80 : 0) | uint8_t(claimed));
	} else if (claimed < 65536 && p_rng.below(2)) {
		f.push_back((mask ? 0x80 : 0) | 126);
		f.push_back(uint8_t(claimed >> 8));
		f.push_back(uint8_t(claimed));
	} else {
		f.push_back((mask ? 0x80 : 0) | 127);
		for (int i = 7; i >= 0; i--) {
			f.push_back(uint8_t(claimed >> (8 * i)));
		}
	}
	if (mask) {
		for (int i = 0; i < 4; i++) {
			f.push_back(uint8_t(p_rng.next()));
		}
	}
	if ((b0 & 0x0F) == 0x8 && payload >= 2 && p_rng.below(2)) {
		static const uint16_t codes[] = { 0, 999, 1000, 1004, 1005, 1006, 1015, 2999, 3000, 4999, 5000, 0xFFFF };
		const uint16_t code = codes[p_rng.below(sizeof(codes) / sizeof(uint16_t))];
		f.push_back(uint8_t(code >> 8));
		f.push_back(uint8_t(code));
		payload -= 2;
	}
	for (uint64_t i = 0; i < payload; i++) {
		f.push_back(uint8_t(p_rng.next()));
	}
	return f;
}

static void _put_chunked(WSRng &p_rng, Ref<StreamPeerTCP> p_stream, const Vector<uint8_t> &p_data) {
	int ofs = 0;
	while (ofs < p_data.size()) {
		const int chunk = MIN(p_data.size() - ofs, 1 + int(p_rng.below(p_rng.below(4) ? 64 : 4096)));
		p_stream->put_data(p_data.ptr() + ofs, chunk);
		ofs += chunk;
	}
}

static void _drain(Ref<WebSocketPeer> p_peer) {
	while (p_peer->get_available_packet_count() > 0) {
		const uint8_t *buf = nullptr;
		int len = 0;
		if (p_peer->get_packet(&buf, len) != OK) {
			break;
		}
	}
}

static void _quick_pump(WSLTestPair &p_pair, int p_rounds) {
	for (int i = 0; i < p_rounds; i++) {
		p_pair.client->poll();
		p_pair.server->poll();
		_drain(p_pair.server);
		if (p_pair.client->get_status() == StreamPeerTCP::STATUS_CONNECTED) {
			const int available = p_pair.client->get_available_bytes();
			if (available > 0) {
				Vector<uint8_t> discard;
				discard.resize(available);
				int read = 0;
				p_pair.client->get_partial_data(discard.ptrw(), available, read);
			}
		}
		OS::get_singleton()->delay_usec(200);
	}
}

static void _run_ws_server_fuzz(int p_sessions, uint64_t p_seed) {
	WSRng rng(p_seed);
	const uint64_t mem_before = Memory::get_mem_usage();
	uint64_t slowest = 0;
	int opened = 0;
	for (int s = 0; s < p_sessions; s++) {
		WSLTestPair p;
		REQUIRE(p.start());
		ERR_PRINT_OFF;
		const uint64_t t0 = OS::get_singleton()->get_ticks_usec();
		Vector<uint8_t> request;
		const CharString req = String(WS_REQUEST).utf8();
		for (int i = 0; i < req.length(); i++) {
			request.push_back(uint8_t(req[i]));
		}
		if (s % 2 == 0) {
			const int edits = 1 + rng.below(6);
			for (int e = 0; e < edits && request.size(); e++) {
				switch (rng.below(5)) {
					case 0:
						request.write[rng.below(request.size())] = uint8_t(rng.next());
						break;
					case 1:
						request.resize(1 + rng.below(request.size()));
						break;
					case 2: {
						const int at = rng.below(request.size());
						const int n = 1 + rng.below(rng.below(4) ? 32 : 6000);
						for (int i = 0; i < n; i++) {
							request.insert(at, uint8_t(rng.below(3) ? 'a' + rng.below(26) : rng.next()));
						}
					} break;
					case 3:
						request.write[rng.below(request.size())] = rng.below(2) ? '\r' : '\n';
						break;
					default:
						request.write[rng.below(request.size())] = 0;
						break;
				}
			}
		}
		_put_chunked(rng, p.client, request);
		_quick_pump(p, 20);
		if (p.server->get_ready_state() == WebSocketPeer::STATE_OPEN) {
			opened++;
			const int frames = 10 + rng.below(60);
			for (int f = 0; f < frames; f++) {
				_put_chunked(rng, p.client, _random_frame(rng, true));
				if (rng.below(4) == 0) {
					_quick_pump(p, 2);
				}
			}
			_quick_pump(p, 20);
		}
		slowest = MAX(slowest, OS::get_singleton()->get_ticks_usec() - t0);
		ERR_PRINT_ON;
		const WebSocketPeer::State state = p.server->get_ready_state();
		CHECK((state == WebSocketPeer::STATE_OPEN || state == WebSocketPeer::STATE_CLOSING || state == WebSocketPeer::STATE_CLOSED || state == WebSocketPeer::STATE_CONNECTING));
		p.stop();
	}
	const uint64_t now = Memory::get_mem_usage();
	const uint64_t growth = now > mem_before ? now - mem_before : 0;
	MESSAGE(vformat("WebSocket server: %d sessions, %d upgraded, slowest %d us, memory growth %d KiB.", p_sessions, opened, slowest, growth / 1024));
	CHECK(opened > 0);
	CHECK_MESSAGE(growth < 64 * 1024 * 1024, "WebSocket fuzzing grew memory by more than 64 MiB.");
}

static void _run_ws_client_fuzz(int p_sessions, uint64_t p_seed) {
	WSRng rng(p_seed);
	const uint64_t mem_before = Memory::get_mem_usage();
	int opened = 0;
	for (int s = 0; s < p_sessions; s++) {
		Ref<TCPServer> listener;
		listener.instantiate();
		REQUIRE(listener->listen(0, IPAddress("127.0.0.1")) == OK);
		Ref<WebSocketPeer> ws = Ref<WebSocketPeer>(WebSocketPeer::create());
		REQUIRE(ws->connect_to_url(vformat("ws://127.0.0.1:%d/", listener->get_local_port())) == OK);
		Ref<StreamPeerTCP> conn;
		for (int i = 0; i < 500 && conn.is_null(); i++) {
			ws->poll();
			if (listener->is_connection_available()) {
				conn = listener->take_connection();
			}
			OS::get_singleton()->delay_usec(200);
		}
		REQUIRE(conn.is_valid());
		String key;
		for (int i = 0; i < 500 && key.is_empty(); i++) {
			ws->poll();
			conn->poll();
			const int available = conn->get_available_bytes();
			if (available > 0) {
				Vector<uint8_t> buf;
				buf.resize(available);
				int read = 0;
				conn->get_partial_data(buf.ptrw(), available, read);
				const String text = String::utf8((const char *)buf.ptr(), read);
				const int at = text.findn("Sec-WebSocket-Key:");
				if (at >= 0) {
					key = text.substr(at + 18).get_slicec('\r', 0).strip_edges();
				}
			}
			OS::get_singleton()->delay_usec(200);
		}
		ERR_PRINT_OFF;
		const String accept = CryptoCore::b64_encode_str(String(key + "258EAFA5-E914-47DA-95CA-C5AB0DC85B11").sha1_buffer().ptr(), 20);
		String response = "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: " + accept + "\r\n\r\n";
		Vector<uint8_t> bytes;
		const CharString cs = response.utf8();
		for (int i = 0; i < cs.length(); i++) {
			bytes.push_back(uint8_t(cs[i]));
		}
		if (s % 2 == 0) {
			const int edits = 1 + rng.below(4);
			for (int e = 0; e < edits; e++) {
				bytes.write[rng.below(bytes.size())] = uint8_t(rng.below(2) ? rng.next() : '\n');
			}
		}
		_put_chunked(rng, conn, bytes);
		for (int i = 0; i < 20; i++) {
			ws->poll();
			_drain(ws);
			OS::get_singleton()->delay_usec(200);
		}
		if (ws->get_ready_state() == WebSocketPeer::STATE_OPEN) {
			opened++;
			const int frames = 10 + rng.below(60);
			for (int f = 0; f < frames; f++) {
				_put_chunked(rng, conn, _random_frame(rng, false));
				ws->poll();
				_drain(ws);
			}
			for (int i = 0; i < 20; i++) {
				ws->poll();
				_drain(ws);
				OS::get_singleton()->delay_usec(200);
			}
		}
		ERR_PRINT_ON;
		ws->close(-1);
		conn->disconnect_from_host();
		listener->stop();
	}
	const uint64_t now = Memory::get_mem_usage();
	const uint64_t growth = now > mem_before ? now - mem_before : 0;
	MESSAGE(vformat("WebSocket client: %d sessions, %d upgraded, memory growth %d KiB.", p_sessions, opened, growth / 1024));
	CHECK(opened > 0);
	CHECK_MESSAGE(growth < 64 * 1024 * 1024, "WebSocket fuzzing grew memory by more than 64 MiB.");
}

TEST_CASE("[Network][WebSocket][Fuzz] Mutated handshakes and frames do not crash a server") {
	_run_ws_server_fuzz(120, 1);
}

TEST_CASE("[Network][WebSocket][Fuzz] Hostile servers do not crash a client") {
	_run_ws_client_fuzz(80, 2);
}

TEST_CASE("[Network][WebSocket][Fuzz][Benchmark] Deep WebSocket fuzz" * doctest::skip(true)) {
	for (uint64_t seed = 1; seed <= 6; seed++) {
		_run_ws_server_fuzz(2000, seed);
		_run_ws_client_fuzz(1000, seed + 100);
	}
}

} // namespace TestWSLFuzz

#endif // WEB_ENABLED
