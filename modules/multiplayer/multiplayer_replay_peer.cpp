/**************************************************************************/
/*  multiplayer_replay_peer.cpp                                           */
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

#include "multiplayer_replay_peer.h"

#include "scene_multiplayer.h"

#include "core/io/marshalls.h"
#include "core/os/os.h"

static bool _read_varint(const uint8_t *p_data, int p_size, int &r_ofs, uint64_t &r_value) {
	r_value = 0;
	for (int shift = 0; shift < 64; shift += 7) {
		if (r_ofs >= p_size) {
			return false;
		}
		const uint8_t b = p_data[r_ofs++];
		r_value |= uint64_t(b & 0x7F) << shift;
		if (!(b & 0x80)) {
			return true;
		}
	}
	return false;
}

Error MultiplayerReplayPeer::load(const PackedByteArray &p_data) {
	// The multiplayer never sees this peer disconnect, so it must reset the previous replay's state.
	const bool restart = started || restart_requested;
	close();
	restart_requested = restart;
	const int size = p_data.size();
	const uint8_t *ptr = p_data.ptr();
	ERR_FAIL_COND_V_MSG(size < 9 || decode_uint32(ptr) != FORMAT_MAGIC, ERR_FILE_UNRECOGNIZED, "Not a multiplayer replay.");
	ERR_FAIL_COND_V_MSG(ptr[4] != FORMAT_VERSION, ERR_FILE_UNRECOGNIZED, vformat("Unsupported replay version %d.", ptr[4]));
	const int id = int32_t(decode_uint32(&ptr[5]));
	ERR_FAIL_COND_V_MSG(id < 2, ERR_FILE_CORRUPT, "Invalid replay recorder ID.");
	LocalVector<Entry> parsed;
	uint64_t usec = 0;
	int ofs = 9;
	while (ofs < size) {
		uint64_t delta = 0;
		uint64_t len = 0;
		ERR_FAIL_COND_V(!_read_varint(ptr, size, ofs, delta) || ofs + 6 > size, ERR_FILE_CORRUPT);
		ERR_FAIL_COND_V(delta > UINT64_MAX - usec, ERR_FILE_CORRUPT);
		Entry e;
		usec += delta;
		e.usec = usec;
		e.sender = int32_t(decode_uint32(&ptr[ofs]));
		e.channel = ptr[ofs + 4];
		ERR_FAIL_COND_V(ptr[ofs + 5] > TRANSFER_MODE_RELIABLE, ERR_FILE_CORRUPT);
		e.mode = TransferMode(ptr[ofs + 5]);
		ofs += 6;
		ERR_FAIL_COND_V(!_read_varint(ptr, size, ofs, len) || len == 0 || len > uint64_t(size - ofs), ERR_FILE_CORRUPT);
		e.offset = ofs;
		e.length = int(len);
		ofs += int(len);
		parsed.push_back(e);
	}
	data = p_data;
	entries = parsed;
	recorder_id = id;
	status = CONNECTION_CONNECTING;
	return OK;
}

double MultiplayerReplayPeer::get_length() const {
	return entries.is_empty() ? 0.0 : entries[entries.size() - 1].usec / 1000000.0;
}

double MultiplayerReplayPeer::get_position() const {
	return position_usec / 1000000.0;
}

void MultiplayerReplayPeer::_advance(uint64_t p_now) {
	if (started && !paused) {
		position_usec += double(p_now - last_poll_usec) * speed;
	}
	last_poll_usec = p_now;
}

void MultiplayerReplayPeer::_anchor(uint64_t p_now) {
	anchor_local_ms = get_clock_usec(p_now) / 1000.0;
	anchor_replay_ms = position_usec / 1000.0;
}

void MultiplayerReplayPeer::seek(double p_time) {
	ERR_FAIL_COND_MSG(status == CONNECTION_DISCONNECTED, "No replay loaded.");
	ERR_FAIL_COND_MSG(Math::is_nan(p_time), "Seek time must be a number.");
	// Seeking to the end lands exactly on the last entry, converting the length back can round below it.
	const double target = p_time >= get_length() ? (entries.is_empty() ? 0.0 : double(entries[entries.size() - 1].usec)) : MAX(p_time, 0.0) * 1000000.0;
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	_advance(now);
	seek_pending = true;
	if (target < position_usec) {
		// The multiplayer resets the replicated state, then everything up to the target is delivered again.
		restart_requested = true;
		started = false;
		finished = false;
		next_entry = 0;
		ready.clear();
		ready_head = 0;
		seek_shift_ms = 0;
	} else {
		// The skipped time makes everything received so far that much older on the playback clock.
		seek_shift_ms += (position_usec - target) / 1000.0 / speed;
	}
	position_usec = target;
	_anchor(now);
}

double MultiplayerReplayPeer::consume_seek_shift() {
	const double shift = seek_shift_ms;
	seek_shift_ms = 0;
	return shift;
}

bool MultiplayerReplayPeer::consume_restart() {
	const bool restart = restart_requested;
	restart_requested = false;
	return restart;
}

void MultiplayerReplayPeer::set_speed(double p_speed) {
	ERR_FAIL_COND_MSG(!(p_speed > 0.0) || p_speed > 1000.0, "Replay speed must be greater than 0 and at most 1000.");
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	_advance(now);
	speed = p_speed;
	_anchor(now);
}

void MultiplayerReplayPeer::set_paused(bool p_paused) {
	if (paused == p_paused) {
		return;
	}
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	_advance(now);
	if (p_paused) {
		paused_since_usec = now;
	} else {
		paused_total_usec += now - paused_since_usec;
	}
	paused = p_paused;
	_anchor(now);
}

void MultiplayerReplayPeer::poll() {
	if (status == CONNECTION_DISCONNECTED) {
		return;
	}
	const uint64_t now = OS::get_singleton()->get_ticks_usec();
	if (!started) {
		started = true;
		last_poll_usec = now;
		_anchor(now);
		status = CONNECTION_CONNECTED;
		emit_signal(SNAME("peer_connected"), TARGET_PEER_SERVER);
		if (!started) {
			return; // Closed or restarted by a signal handler.
		}
	}
	// Read again, signal handlers may have changed the speed or position.
	_advance(OS::get_singleton()->get_ticks_usec());
	if (ready_head == ready.size()) {
		ready.clear();
		ready_head = 0;
	}
	while (next_entry < entries.size() && entries[next_entry].usec <= position_usec) {
		ready.push_back(next_entry++);
	}
	seeking = seek_pending;
	seek_pending = false;
	if (!finished && next_entry == entries.size() && ready_head == ready.size()) {
		finished = true;
		emit_signal(SNAME("finished"));
	}
}

void MultiplayerReplayPeer::_rewrite_sender_time(uint8_t *p_packet, int p_len, uint64_t p_recv_usec) const {
	if (p_len > SceneMultiplayer::SYS_CMD_SIZE && (p_packet[0] & SceneMultiplayer::CMD_MASK) == SceneMultiplayer::NETWORK_COMMAND_SYS && p_packet[1] == SceneMultiplayer::SYS_COMMAND_RELAY) {
		p_packet += SceneMultiplayer::SYS_CMD_SIZE;
		p_len -= SceneMultiplayer::SYS_CMD_SIZE;
	}
	const uint8_t cmd = p_packet[0];
	if ((cmd & SceneMultiplayer::CMD_MASK) != SceneMultiplayer::NETWORK_COMMAND_SYNC || p_len < 7) {
		return;
	}
	if ((cmd & (1 << SceneMultiplayer::CMD_FLAG_3_SHIFT)) || (cmd & (1 << SceneMultiplayer::CMD_FLAG_0_SHIFT)) || !(cmd & (1 << SceneMultiplayer::CMD_FLAG_1_SHIFT))) {
		return;
	}
	// Map the recorded receive time to the playback clock, so interpolation follows pauses and speed changes.
	const double recv_ms = p_recv_usec / 1000.0;
	const double local_ms = anchor_local_ms + (recv_ms - anchor_replay_ms) / speed;
	const uint32_t sender_ms = decode_uint32(&p_packet[3]);
	encode_uint32(sender_ms + uint32_t(int64_t(Math::round(local_ms - recv_ms))), &p_packet[3]);
}

int MultiplayerReplayPeer::get_available_packet_count() const {
	return ready.size() - ready_head;
}

Error MultiplayerReplayPeer::get_packet(const uint8_t **r_buffer, int &r_buffer_size) {
	ERR_FAIL_COND_V(ready_head >= ready.size(), ERR_UNAVAILABLE);
	const Entry &e = entries[ready[ready_head++]];
	current.resize(e.length);
	memcpy(current.ptrw(), data.ptr() + e.offset, e.length);
	_rewrite_sender_time(current.ptrw(), e.length, e.usec);
	*r_buffer = current.ptr();
	r_buffer_size = e.length;
	return OK;
}

int MultiplayerReplayPeer::get_packet_peer() const {
	ERR_FAIL_COND_V(ready_head >= ready.size(), 0);
	return entries[ready[ready_head]].sender;
}

MultiplayerPeer::TransferMode MultiplayerReplayPeer::get_packet_mode() const {
	ERR_FAIL_COND_V(ready_head >= ready.size(), TRANSFER_MODE_RELIABLE);
	return entries[ready[ready_head]].mode;
}

int MultiplayerReplayPeer::get_packet_channel() const {
	ERR_FAIL_COND_V(ready_head >= ready.size(), 0);
	return entries[ready[ready_head]].channel;
}

void MultiplayerReplayPeer::close() {
	data.clear();
	entries.clear();
	ready.clear();
	ready_head = 0;
	next_entry = 0;
	current.clear();
	recorder_id = 0;
	status = CONNECTION_DISCONNECTED;
	started = false;
	finished = false;
	restart_requested = false;
	seek_pending = false;
	seeking = false;
	seek_shift_ms = 0;
	position_usec = 0;
}

void MultiplayerReplayPeer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("load", "data"), &MultiplayerReplayPeer::load);
	ClassDB::bind_method(D_METHOD("get_length"), &MultiplayerReplayPeer::get_length);
	ClassDB::bind_method(D_METHOD("get_position"), &MultiplayerReplayPeer::get_position);
	ClassDB::bind_method(D_METHOD("seek", "time"), &MultiplayerReplayPeer::seek);
	ClassDB::bind_method(D_METHOD("set_speed", "speed"), &MultiplayerReplayPeer::set_speed);
	ClassDB::bind_method(D_METHOD("get_speed"), &MultiplayerReplayPeer::get_speed);
	ClassDB::bind_method(D_METHOD("set_paused", "paused"), &MultiplayerReplayPeer::set_paused);
	ClassDB::bind_method(D_METHOD("is_paused"), &MultiplayerReplayPeer::is_paused);
	ClassDB::bind_method(D_METHOD("is_finished"), &MultiplayerReplayPeer::is_finished);
	ClassDB::bind_method(D_METHOD("is_seeking"), &MultiplayerReplayPeer::is_seeking);

	ADD_PROPERTY(PropertyInfo(Variant::FLOAT, "speed", PROPERTY_HINT_RANGE, "0.01,16,0.01,or_greater"), "set_speed", "get_speed");
	ADD_PROPERTY(PropertyInfo(Variant::BOOL, "paused"), "set_paused", "is_paused");

	ADD_SIGNAL(MethodInfo("finished"));
}
