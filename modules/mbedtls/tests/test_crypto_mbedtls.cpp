/**************************************************************************/
/*  test_crypto_mbedtls.cpp                                               */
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
 * @file test_crypto_mbedtls.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "test_crypto_mbedtls.h"

#include "../crypto_mbedtls.h"

#include "core/io/dtls_server.h"
#include "core/io/udp_server.h"
#include "core/os/os.h"

#include "tests/test_macros.h"
#include "tests/test_utils.h"

namespace TestCryptoMbedTLS {

void hmac_digest_test(HashingContext::HashType ht, String expected_hex) {
	CryptoMbedTLS crypto;
	PackedByteArray key = String("supersecretkey").to_utf8_buffer();
	PackedByteArray msg = String("Return of the MAC!").to_utf8_buffer();
	PackedByteArray digest = crypto.hmac_digest(ht, key, msg);
	String hex = String::hex_encode_buffer(digest.ptr(), digest.size());
	CHECK(hex == expected_hex);
}

void hmac_context_digest_test(HashingContext::HashType ht, String expected_hex) {
	HMACContextMbedTLS ctx;
	PackedByteArray key = String("supersecretkey").to_utf8_buffer();
	PackedByteArray msg1 = String("Return of ").to_utf8_buffer();
	PackedByteArray msg2 = String("the MAC!").to_utf8_buffer();
	Error err = ctx.start(ht, key);
	CHECK(err == OK);
	err = ctx.update(msg1);
	CHECK(err == OK);
	err = ctx.update(msg2);
	CHECK(err == OK);
	PackedByteArray digest = ctx.finish();
	String hex = String::hex_encode_buffer(digest.ptr(), digest.size());
	CHECK(hex == expected_hex);
}

Ref<CryptoKey> create_crypto_key(const String &p_key_path, bool p_public_only) {
	Ref<CryptoKey> crypto_key = Ref<CryptoKey>(CryptoKey::create());
	crypto_key->load(p_key_path, p_public_only);
	return crypto_key;
}

String read_file_s(const String &p_file_path) {
	Ref<FileAccess> file_access = FileAccess::open(p_file_path, FileAccess::READ);
	REQUIRE(file_access.is_valid());
	return file_access->get_as_utf8_string();
}

bool files_equal(const String &p_in_path, const String &p_out_path) {
	const String s_in = read_file_s(p_in_path);
	const String s_out = read_file_s(p_out_path);
	return s_in == s_out;
}

void crypto_key_public_only_test(const String &p_key_path, bool p_public_only) {
	Ref<CryptoKey> crypto_key = create_crypto_key(p_key_path, p_public_only);
	bool is_equal = crypto_key->is_public_only() == p_public_only;
	CHECK(is_equal);
}

void crypto_key_save_test(const String &p_in_path, const String &p_out_path, bool p_public_only) {
	Ref<CryptoKey> crypto_key = create_crypto_key(p_in_path, p_public_only);
	crypto_key->save(p_out_path, p_public_only);
	bool is_equal = files_equal(p_in_path, p_out_path);
	CHECK(is_equal);
}

void crypto_key_save_public_only_test(const String &p_in_priv_path, const String &p_in_pub_path, const String &p_out_path) {
	Ref<CryptoKey> crypto_key = create_crypto_key(p_in_priv_path, false);
	crypto_key->save(p_out_path, true);
	bool is_equal = files_equal(p_in_pub_path, p_out_path);
	CHECK(is_equal);
}

static Ref<TLSOptions> create_server_options() {
	Ref<Crypto> crypto = Ref<Crypto>(Crypto::create());
	Ref<CryptoKey> key = crypto->generate_rsa(2048);
	return TLSOptions::server(key, crypto->generate_self_signed_certificate(key, "CN=localhost", "20140101000000", "20340101000000"));
}

void dtls_empty_datagram_test() {
	Ref<DTLSServer> dtls_server = Ref<DTLSServer>(DTLSServer::create());
	const Ref<TLSOptions> options = create_server_options();
	REQUIRE(dtls_server->setup(options) == OK);
	const IPAddress localhost("127.0.0.1");
	Ref<UDPServer> udp_server;
	udp_server.instantiate();
	REQUIRE(udp_server->listen(0, localhost) == OK);

	Ref<PacketPeerUDP> udp_client;
	udp_client.instantiate();
	REQUIRE(udp_client->connect_to_host(localhost, udp_server->get_local_port()) == OK);
	Ref<PacketPeerDTLS> client = Ref<PacketPeerDTLS>(PacketPeerDTLS::create());
	REQUIRE(client->connect_to_peer(udp_client, "localhost", TLSOptions::client_unsafe(options->get_own_certificate())) == OK);

	// Sent below the DTLS layer, like spoofed packets would be.
	const uint8_t data[] = { 1, 2, 3 };
	Ref<PacketPeerDTLS> server;
	for (int i = 0; i < 2000; i++) {
		udp_server->poll();
		if (udp_server->is_connection_available()) {
			// The first attempt only sends the client its cookie.
			server = dtls_server->take_connection(udp_server->take_connection());
		} else if (server.is_valid()) {
			server->poll();
		}
		client->poll();
		udp_client->put_packet(data, 0);
		if (server.is_valid() && server->get_status() == PacketPeerDTLS::STATUS_CONNECTED && client->get_status() == PacketPeerDTLS::STATUS_CONNECTED) {
			break;
		}
		OS::get_singleton()->delay_usec(1000);
	}
	const bool connected = server.is_valid() && server->get_status() == PacketPeerDTLS::STATUS_CONNECTED && client->get_status() == PacketPeerDTLS::STATUS_CONNECTED;
	CHECK(connected);
	if (!connected) {
		return;
	}

	REQUIRE(udp_client->put_packet(data, 0) == OK);
	REQUIRE(client->put_packet(data, sizeof(data)) == OK);
	for (int i = 0; i < 5000 && server->get_status() == PacketPeerDTLS::STATUS_CONNECTED && server->get_available_packet_count() == 0; i++) {
		udp_server->poll();
		server->poll();
		OS::get_singleton()->delay_usec(1000);
	}
	REQUIRE(server->get_status() == PacketPeerDTLS::STATUS_CONNECTED);
	const uint8_t *received = nullptr;
	int size = 0;
	REQUIRE(server->get_packet(&received, size) == OK);
	REQUIRE(size == sizeof(data));
	CHECK(memcmp(received, data, size) == 0);
}

void dtls_server_restart_test() {
	const Ref<TLSOptions> options = create_server_options();
	Ref<DTLSServer> server = Ref<DTLSServer>(DTLSServer::create());
	REQUIRE(server->setup(options) == OK);
	server->stop();
	CHECK(server->setup(options) == OK);
}

} // namespace TestCryptoMbedTLS
