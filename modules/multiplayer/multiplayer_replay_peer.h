/**************************************************************************/
/*  multiplayer_replay_peer.h                                             */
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

#include "core/templates/local_vector.h"
#include "scene/main/multiplayer_peer.h"

class MultiplayerReplayPeer : public MultiplayerPeer {
	GDCLASS(MultiplayerReplayPeer, MultiplayerPeer);

public:
	static constexpr uint32_t FORMAT_MAGIC = 0x50524452; // "RDRP"
	static constexpr uint8_t FORMAT_VERSION = 1;

private:
	struct Entry {
		uint64_t usec = 0;
		int32_t sender = 0;
		uint8_t channel = 0;
		TransferMode mode = TRANSFER_MODE_RELIABLE;
		int offset = 0;
		int length = 0;
	};

	Vector<uint8_t> data;
	LocalVector<Entry> entries;
	LocalVector<uint32_t> ready;
	uint32_t ready_head = 0;
	uint32_t next_entry = 0;
	Vector<uint8_t> current;
	int recorder_id = 0;
	ConnectionStatus status = CONNECTION_DISCONNECTED;
	bool started = false;
	bool finished = false;
	bool restart_requested = false;
	bool seek_pending = false;
	bool seeking = false;
	bool paused = false;
	double speed = 1.0;
	double position_usec = 0;
	double seek_shift_ms = 0;
	uint64_t last_poll_usec = 0;
	uint64_t paused_since_usec = 0;
	uint64_t paused_total_usec = 0;
	double anchor_local_ms = 0;
	double anchor_replay_ms = 0;

	void _advance(uint64_t p_now);
	void _anchor(uint64_t p_now);
	void _rewrite_sender_time(uint8_t *p_packet, int p_len, uint64_t p_recv_usec) const;

protected:
	static void _bind_methods();

public:
	Error load(const PackedByteArray &p_data);
	double get_length() const;
	double get_position() const;
	void seek(double p_time);
	void set_speed(double p_speed);
	double get_speed() const { return speed; }
	void set_paused(bool p_paused);
	bool is_paused() const { return paused; }
	bool is_finished() const { return finished; }
	bool is_seeking() const { return seeking; }
	void end_delivery() { seeking = false; }
	bool consume_restart();
	double consume_seek_shift();
	uint64_t get_clock_usec(uint64_t p_now) const { return p_now - paused_total_usec - (paused ? p_now - paused_since_usec : 0); }

	virtual int get_available_packet_count() const override;
	virtual Error get_packet(const uint8_t **r_buffer, int &r_buffer_size) override;
	virtual Error put_packet(const uint8_t *p_buffer, int p_buffer_size) override { return OK; }
	virtual int get_max_packet_size() const override { return 1 << 24; }

	virtual void set_target_peer(int p_peer_id) override {}
	virtual int get_packet_peer() const override;
	virtual TransferMode get_packet_mode() const override;
	virtual int get_packet_channel() const override;
	virtual void disconnect_peer(int p_peer, bool p_force = false) override {}
	virtual bool is_server() const override { return false; }
	virtual bool is_server_relay_supported() const override { return true; }
	virtual void poll() override;
	virtual void close() override;
	virtual int get_unique_id() const override { return recorder_id; }
	virtual ConnectionStatus get_connection_status() const override { return status; }
};
