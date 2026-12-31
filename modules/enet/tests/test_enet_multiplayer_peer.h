/**************************************************************************/
/*  test_enet_multiplayer_peer.h                                          */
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

// The tests live in the .cpp, which the ENet module compiles: ENet headers include platform
// headers (winsock2.h on Windows) that must not leak into tests/test_main.cpp.

#include "tests/test_macros.h"

namespace TestENetMultiplayerPeer {

void test_reliable_packets_arrive_in_order_both_ways();

TEST_CASE("[Network][ENet][SceneTree] Reliable packets arrive in order both ways") {
	test_reliable_packets_arrive_in_order_both_ways();
}

void test_broadcast_and_exclusion();

TEST_CASE("[Network][ENet][SceneTree] Broadcast and exclusion") {
	test_broadcast_and_exclusion();
}

void test_packets_sent_in_one_frame_share_datagrams();

TEST_CASE("[Network][ENet][SceneTree] Packets sent in one frame share datagrams") {
	test_packets_sent_in_one_frame_share_datagrams();
}

void test_server_applies_the_configured_channel_limit();

TEST_CASE("[Network][ENet][SceneTree] Server applies the configured channel limit") {
	test_server_applies_the_configured_channel_limit();
}

void test_server_rejects_invalid_peer_ids_and_too_few_channels();

TEST_CASE("[Network][ENet][SceneTree] Server rejects invalid peer ids and too few channels") {
	test_server_rejects_invalid_peer_ids_and_too_few_channels();
}

void test_sending_to_peers_that_disconnected_in_the_same_poll_does_not_error();

TEST_CASE("[Network][ENet][SceneTree] Sending to peers that disconnected in the same poll does not error") {
	test_sending_to_peers_that_disconnected_in_the_same_poll_does_not_error();
}

void test_one_poll_drains_a_backlog_of_more_than_256_datagrams();

TEST_CASE("[Network][ENet][SceneTree] One poll drains a backlog of more than 256 datagrams") {
	test_one_poll_drains_a_backlog_of_more_than_256_datagrams();
}

void test_server_send_cost_per_frame();

TEST_CASE("[Network][ENet][SceneTree][Benchmark] Server send cost per frame" * doctest::skip(true)) {
	test_server_send_cost_per_frame();
}

void test_a_client_reusing_a_stale_peer_s_port_never_receives_its_traffic();

TEST_CASE("[Network][ENet][SceneTree] A client reusing a stale peer's port never receives its traffic") {
	test_a_client_reusing_a_stale_peer_s_port_never_receives_its_traffic();
}

void test_a_full_server_accepts_only_reconnecting_clients();

TEST_CASE("[Network][ENet][SceneTree] A full server accepts only reconnecting clients") {
	test_a_full_server_accepts_only_reconnecting_clients();
}

void test_a_connect_that_enet_rejects_does_not_drop_the_live_peer_at_its_address();

TEST_CASE("[Network][ENet][SceneTree] A CONNECT that ENet rejects does not drop the live peer at its address") {
	test_a_connect_that_enet_rejects_does_not_drop_the_live_peer_at_its_address();
}

void test_an_unverified_connect_does_not_drop_the_live_peer_at_its_address();

TEST_CASE("[Network][ENet][SceneTree] An unverified CONNECT does not drop the live peer at its address") {
	test_an_unverified_connect_does_not_drop_the_live_peer_at_its_address();
}

void test_packets_sent_right_before_a_disconnect_are_transmitted();

TEST_CASE("[Network][ENet][SceneTree] Packets sent right before a disconnect are transmitted") {
	test_packets_sent_right_before_a_disconnect_are_transmitted();
}

void test_garbage_datagrams_do_not_disturb_a_server();

TEST_CASE("[Network][ENet][SceneTree][Fuzz] Garbage datagrams do not disturb a server") {
	test_garbage_datagrams_do_not_disturb_a_server();
}

void test_deep_enet_datagram_fuzz();

TEST_CASE("[Network][ENet][SceneTree][Fuzz][Benchmark] Deep ENet datagram fuzz" * doctest::skip(true)) {
	test_deep_enet_datagram_fuzz();
}

#ifdef THREADS_ENABLED
void test_unreliable_mesh_broadcasts_from_a_thread_reach_every_peer();

TEST_CASE("[Network][ENet][SceneTree] Unreliable mesh broadcasts from a thread reach every peer") {
	test_unreliable_mesh_broadcasts_from_a_thread_reach_every_peer();
}
#endif // THREADS_ENABLED

} // namespace TestENetMultiplayerPeer
