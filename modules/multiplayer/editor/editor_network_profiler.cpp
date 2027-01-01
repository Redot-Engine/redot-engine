/**************************************************************************/
/*  editor_network_profiler.cpp                                           */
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
 * @file editor_network_profiler.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "editor_network_profiler.h"

#include "core/os/os.h"
#include "editor/editor_string_names.h"
#include "editor/run/editor_run_bar.h"
#include "editor/settings/editor_settings.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/check_box.h"
#include "scene/gui/flow_container.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/tab_container.h"

void EditorNetworkProfiler::_bind_methods() {
	ADD_SIGNAL(MethodInfo("enable_profiling", PropertyInfo(Variant::BOOL, "enable")));
	ADD_SIGNAL(MethodInfo("open_request", PropertyInfo(Variant::STRING, "path")));
}

void EditorNetworkProfiler::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED: {
			if (activate->is_pressed()) {
				activate->set_button_icon(theme_cache.stop_icon);
			} else {
				activate->set_button_icon(theme_cache.play_icon);
			}
			clear_button->set_button_icon(theme_cache.clear_icon);

			incoming_bandwidth_text->set_right_icon(theme_cache.incoming_bandwidth_icon);
			outgoing_bandwidth_text->set_right_icon(theme_cache.outgoing_bandwidth_icon);

			// This needs to be done here to set the faded color when the profiler is first opened
			incoming_bandwidth_text->add_theme_color_override("font_uneditable_color", theme_cache.incoming_bandwidth_color * Color(1, 1, 1, 0.5));
			outgoing_bandwidth_text->add_theme_color_override("font_uneditable_color", theme_cache.outgoing_bandwidth_color * Color(1, 1, 1, 0.5));
		} break;
	}
}

void EditorNetworkProfiler::_update_theme_item_cache() {
	VBoxContainer::_update_theme_item_cache();

	theme_cache.node_icon = get_theme_icon(SNAME("Node"), EditorStringName(EditorIcons));
	theme_cache.stop_icon = get_theme_icon(SNAME("Stop"), EditorStringName(EditorIcons));
	theme_cache.play_icon = get_theme_icon(SNAME("Play"), EditorStringName(EditorIcons));
	theme_cache.clear_icon = get_theme_icon(SNAME("Clear"), EditorStringName(EditorIcons));

	theme_cache.multiplayer_synchronizer_icon = get_theme_icon("MultiplayerSynchronizer", EditorStringName(EditorIcons));
	theme_cache.instance_options_icon = get_theme_icon(SNAME("InstanceOptions"), EditorStringName(EditorIcons));

	theme_cache.incoming_bandwidth_icon = get_theme_icon(SNAME("ArrowDown"), EditorStringName(EditorIcons));
	theme_cache.outgoing_bandwidth_icon = get_theme_icon(SNAME("ArrowUp"), EditorStringName(EditorIcons));

	theme_cache.incoming_bandwidth_color = get_theme_color(SceneStringName(font_color), EditorStringName(Editor));
	theme_cache.outgoing_bandwidth_color = get_theme_color(SceneStringName(font_color), EditorStringName(Editor));
}

void NetworkGraph::set_series(const String &p_title, const PackedFloat32Array &p_out, const PackedFloat32Array &p_in) {
	title = p_title;
	out_series = p_out;
	in_series = p_in;
	set_tooltip_text(p_title);
	queue_redraw();
}

void NetworkGraph::_notification(int p_what) {
	if (p_what != NOTIFICATION_DRAW) {
		return;
	}
	const Ref<Font> font = get_theme_font(SceneStringName(font), SNAME("Label"));
	const int font_size = get_theme_font_size(SceneStringName(font_size), SNAME("Label"));
	const Color text_color = get_theme_color(SceneStringName(font_color), EditorStringName(Editor));
	const Color out_color = get_theme_color(SNAME("accent_color"), EditorStringName(Editor));
	const Color in_color = get_theme_color(SNAME("success_color"), EditorStringName(Editor));
	const Size2 size = get_size();
	draw_rect(Rect2(Point2(), size), text_color * Color(1, 1, 1, 0.05));
	const real_t line_h = font->get_height(font_size);
	if (title.is_empty()) {
		draw_string(font, Point2(4, line_h), TTR("Select a connection or synchronizer to graph it."), HORIZONTAL_ALIGNMENT_LEFT, size.x - 8, font_size, text_color * Color(1, 1, 1, 0.6));
		return;
	}
	float peak = 1;
	for (float v : out_series) {
		peak = MAX(peak, v);
	}
	for (float v : in_series) {
		peak = MAX(peak, v);
	}
	const float last_out = out_series.is_empty() ? 0 : out_series[out_series.size() - 1];
	const float last_in = in_series.is_empty() ? 0 : in_series[in_series.size() - 1];
	draw_string(font, Point2(4, line_h), title, HORIZONTAL_ALIGNMENT_LEFT, size.x - 8, font_size, text_color);
	draw_string(font, Point2(4, line_h * 2), vformat(TTR("Up %s/s"), String::humanize_size(uint64_t(last_out))), HORIZONTAL_ALIGNMENT_LEFT, size.x / 2, font_size, out_color);
	draw_string(font, Point2(size.x / 2, line_h * 2), vformat(TTR("Down %s/s"), String::humanize_size(uint64_t(last_in))), HORIZONTAL_ALIGNMENT_LEFT, size.x / 2 - 4, font_size, in_color);
	draw_string(font, Point2(4, size.y - 4), vformat(TTR("Peak %s/s"), String::humanize_size(uint64_t(peak))), HORIZONTAL_ALIGNMENT_LEFT, size.x - 8, font_size, text_color * Color(1, 1, 1, 0.6));
	const Rect2 area(Point2(4, line_h * 2 + 4), Size2(size.x - 8, size.y - line_h * 3 - 12));
	if (area.size.y <= 4) {
		return;
	}
	draw_line(area.position + Point2(0, area.size.y), area.position + area.size, text_color * Color(1, 1, 1, 0.3));
	const PackedFloat32Array *series[2] = { &in_series, &out_series };
	const Color colors[2] = { in_color, out_color };
	for (int s = 0; s < 2; s++) {
		const PackedFloat32Array &values = *series[s];
		if (values.size() < 2) {
			continue;
		}
		PackedVector2Array points;
		points.resize(values.size());
		const real_t step = area.size.x / (NETWORK_HISTORY_SIZE - 1);
		const real_t start = area.size.x - step * (values.size() - 1);
		for (int i = 0; i < values.size(); i++) {
			points.write[i] = area.position + Point2(start + step * i, area.size.y * (1.0 - values[i] / peak));
		}
		draw_polyline(points, colors[s], Math::round(EDSCALE));
	}
}

void EditorNetworkProfiler::History::push(float p_out, float p_in) {
	out.push_back(p_out);
	in.push_back(p_in);
	if (out.size() > NETWORK_HISTORY_SIZE) {
		out.remove_at(0);
		in.remove_at(0);
	}
}

void EditorNetworkProfiler::_refresh() {
	if (!dirty) {
		return;
	}
	dirty = false;
	_record_sync_history();
	refresh_rpc_data();
	refresh_replication_data();
	refresh_peer_data();
	refresh_prediction_data();
	_update_graph();
}

void EditorNetworkProfiler::_restart_sync_window() {
	sync_window.clear();
	last_sync_history_msec = OS::get_singleton()->get_ticks_msec();
}

void EditorNetworkProfiler::_record_sync_history() {
	const uint64_t now = OS::get_singleton()->get_ticks_msec();
	const float seconds = last_sync_history_msec ? (now - last_sync_history_msec) / 1000.0f : 0.5f;
	last_sync_history_msec = now;
	if (seconds <= 0) {
		return;
	}
	for (const KeyValue<ObjectID, SyncInfo> &E : sync_data) {
		const Vector2i *w = sync_window.getptr(E.key);
		sync_history[E.key].push(w ? w->y / seconds : 0, w ? w->x / seconds : 0);
	}
	sync_window.clear();
}

void EditorNetworkProfiler::_peer_selected() {
	TreeItem *item = peers_display->get_selected();
	if (!item || item->get_metadata(0).get_type() != Variant::STRING) {
		return;
	}
	graph_peer = item->get_metadata(0);
	graph_sync = ObjectID();
	_update_graph();
}

void EditorNetworkProfiler::_sync_selected() {
	TreeItem *item = replication_display->get_selected();
	if (!item) {
		return;
	}
	graph_sync = ObjectID(uint64_t(item->get_metadata(1)));
	graph_peer = String();
	_update_graph();
}

void EditorNetworkProfiler::_update_graph() {
	if (!graph_peer.is_empty() && peer_history.has(graph_peer)) {
		const History &h = peer_history[graph_peer];
		graph->set_series(vformat(TTR("Connection %s"), graph_peer), h.out, h.in);
	} else if (graph_sync.is_valid() && sync_history.has(graph_sync)) {
		const History &h = sync_history[graph_sync];
		const NodeInfo *info = node_data.getptr(graph_sync);
		graph->set_series(info ? info->path : String::num_uint64(uint64_t(graph_sync)), h.out, h.in);
	} else {
		graph->set_series(String(), PackedFloat32Array(), PackedFloat32Array());
	}
}

String EditorNetworkProfiler::_connection_key(const Dictionary &p_snapshot, int p_peer) {
	const String key = vformat("%d > %d", int(p_snapshot.get("id", 0)), p_peer);
	const String root_path = p_snapshot.get("root", String());
	return root_path.is_empty() ? key : root_path + ": " + key;
}

void EditorNetworkProfiler::set_peer_stats(const Array &p_snapshots) {
	peer_stats = p_snapshots;
	for (int i = 0; i < peer_stats.size(); i++) {
		const Dictionary snapshot = peer_stats[i];
		const Dictionary peers = snapshot.get("peers", Dictionary());
		for (const KeyValue<Variant, Variant> &E : peers) {
			const Dictionary st = E.value;
			peer_history[_connection_key(snapshot, int(E.key))].push(double(st.get("bytes_sent_per_second", 0.0)), double(st.get("bytes_received_per_second", 0.0)));
		}
	}
	dirty = true;
	clear_button->set_disabled(false);
}

void EditorNetworkProfiler::refresh_prediction_data() {
	prediction_display->clear();
	TreeItem *root = prediction_display->create_item();
	for (int i = 0; i < peer_stats.size(); i++) {
		const Dictionary snapshot = peer_stats[i];
		const Array predictions = snapshot.get("predictions", Array());
		const double seconds = MAX(double(snapshot.get("interval_msec", 250)), 1.0) / 1000.0;
		for (int j = 0; j < predictions.size(); j++) {
			const Dictionary p = predictions[j];
			TreeItem *item = prediction_display->create_item(root);
			const String path = p.get("path", String());
			item->set_text(0, path.get_file().is_empty() ? path : path.get_base_dir().get_file() + "/" + path.get_file());
			item->set_tooltip_text(0, path);
			item->set_text(1, itos(int64_t(Math::round(int(p.get("reconciles", 0)) / seconds))));
			item->set_text(2, itos(int64_t(Math::round(int(p.get("corrections", 0)) / seconds))));
			item->set_text(3, vformat("%.3f", double(p.get("error_avg", 0.0))));
			item->set_text(4, vformat("%.3f", double(p.get("error_max", 0.0))));
		}
	}
}

void EditorNetworkProfiler::refresh_peer_data() {
	peers_display->clear();
	TreeItem *root = peers_display->create_item();
	static const char *types[] = { "sync", "spawn", "rpc", "path", "raw", "relay", "system" };
	for (int i = 0; i < peer_stats.size(); i++) {
		const Dictionary snapshot = peer_stats[i];
		TreeItem *local = peers_display->create_item(root);
		String title = vformat(TTR("Peer %d"), int(snapshot.get("id", 0)));
		const String root_path = snapshot.get("root", String());
		if (!root_path.is_empty()) {
			title += " (" + root_path + ")";
		}
		if (bool(snapshot.get("replaying", false))) {
			title += " - " + TTR("Replaying");
		} else if (bool(snapshot.get("recording", false))) {
			title += " - " + TTR("Recording");
		}
		local->set_text(0, title);
		const Dictionary peers = snapshot.get("peers", Dictionary());
		for (const KeyValue<Variant, Variant> &E : peers) {
			const Dictionary st = E.value;
			if (int64_t(st.get("bytes_sent", 0)) == 0 && int64_t(st.get("bytes_received", 0)) == 0) {
				continue; // Relayed peer, no direct traffic.
			}
			TreeItem *item = peers_display->create_item(local);
			item->set_text(0, vformat(TTR("Peer %d"), int(E.key)));
			const String key = _connection_key(snapshot, int(E.key));
			item->set_metadata(0, key);
			if (key == graph_peer) {
				item->select(0);
			}
			const double rtt = st.get("rtt", -1.0);
			const double jitter = st.get("rtt_jitter", -1.0);
			const double loss = st.get("packet_loss", -1.0);
			item->set_text(1, rtt < 0 ? "-" : vformat("%.1f", rtt * 1000.0));
			item->set_text(2, jitter < 0 ? "-" : vformat("%.1f", jitter * 1000.0));
			item->set_text(3, loss < 0 ? "-" : vformat("%.1f%%", loss * 100.0));
			item->set_text(4, vformat(TTR("%s/s"), String::humanize_size(int64_t(double(st.get("bytes_received_per_second", 0.0))))));
			item->set_text(5, vformat(TTR("%s/s"), String::humanize_size(int64_t(double(st.get("bytes_sent_per_second", 0.0))))));
			const Dictionary by_type = st.get("bytes_sent_by_type", Dictionary());
			int64_t total = 0;
			for (const char *t : types) {
				total += int64_t(by_type.get(t, 0));
			}
			PackedStringArray parts;
			for (const char *t : types) {
				const int64_t v = by_type.get(t, 0);
				if (total > 0 && v * 100 >= total) {
					parts.push_back(vformat("%s %d%%", t, int(v * 100 / total)));
				}
			}
			item->set_text(6, String(", ").join(parts));
			item->set_tooltip_text(6, vformat(TTR("Sent %s in %d packets, received %s in %d packets."), String::humanize_size(st.get("bytes_sent", 0)), int64_t(st.get("packets_sent", 0)), String::humanize_size(st.get("bytes_received", 0)), int64_t(st.get("packets_received", 0))));
		}
	}
}

void EditorNetworkProfiler::refresh_rpc_data() {
	counters_display->clear();

	TreeItem *root = counters_display->create_item();
	int cols = counters_display->get_columns();

	for (const KeyValue<ObjectID, RPCNodeInfo> &E : rpc_data) {
		TreeItem *node = counters_display->create_item(root);

		for (int j = 0; j < cols; ++j) {
			node->set_text_alignment(j, j > 0 ? HORIZONTAL_ALIGNMENT_RIGHT : HORIZONTAL_ALIGNMENT_LEFT);
		}

		node->set_text(0, E.value.node_path);
		node->set_text(1, E.value.incoming_rpc == 0 ? "-" : vformat(TTR("%d (%s)"), E.value.incoming_rpc, String::humanize_size(E.value.incoming_size)));
		node->set_text(2, E.value.outgoing_rpc == 0 ? "-" : vformat(TTR("%d (%s)"), E.value.outgoing_rpc, String::humanize_size(E.value.outgoing_size)));
	}
}

void EditorNetworkProfiler::refresh_replication_data() {
	replication_display->clear();

	TreeItem *root = replication_display->create_item();

	for (const KeyValue<ObjectID, SyncInfo> &E : sync_data) {
		// Ensure the nodes have at least a temporary cache.
		ObjectID ids[3] = { E.value.synchronizer, E.value.config, E.value.root_node };
		for (uint32_t i = 0; i < 3; i++) {
			const ObjectID &id = ids[i];
			if (!node_data.has(id)) {
				missing_node_data.insert(id);
				node_data[id] = NodeInfo(id);
			}
		}

		TreeItem *node = replication_display->create_item(root);

		const NodeInfo &root_info = node_data[E.value.root_node];
		const NodeInfo &sync_info = node_data[E.value.synchronizer];
		const NodeInfo &cfg_info = node_data[E.value.config];

		node->set_text(0, root_info.path.get_file());
		node->set_icon(0, has_theme_icon(root_info.type, EditorStringName(EditorIcons)) ? get_theme_icon(root_info.type, EditorStringName(EditorIcons)) : theme_cache.node_icon);
		node->set_tooltip_text(0, root_info.path);

		node->set_text(1, sync_info.path.get_file());
		node->set_metadata(1, uint64_t(E.key));
		if (E.key == graph_sync) {
			node->select(0);
		}
		node->set_icon(1, theme_cache.multiplayer_synchronizer_icon);
		node->set_tooltip_text(1, sync_info.path);

		int cfg_idx = cfg_info.path.find("::");
		if (cfg_info.path.begins_with("res://") && ResourceLoader::exists(cfg_info.path) && cfg_idx > 0) {
			String res_idstr = cfg_info.path.substr(cfg_idx + 2).replace("SceneReplicationConfig_", "");
			String scene_path = cfg_info.path.substr(0, cfg_idx);
			node->set_text(2, vformat("%s (%s)", res_idstr, scene_path.get_file()));
			node->add_button(2, theme_cache.instance_options_icon);
			node->set_tooltip_text(2, cfg_info.path);
			node->set_metadata(2, scene_path);
		} else {
			node->set_text(2, cfg_info.path);
			node->set_metadata(2, "");
		}

		node->set_text(3, vformat("%d - %d", E.value.incoming_syncs, E.value.outgoing_syncs));
		node->set_text(4, vformat("%d - %d", E.value.incoming_size, E.value.outgoing_size));
	}
}

Array EditorNetworkProfiler::pop_missing_node_data() {
	Array out;
	for (const ObjectID &id : missing_node_data) {
		out.push_back(id);
	}
	missing_node_data.clear();
	return out;
}

void EditorNetworkProfiler::add_node_data(const NodeInfo &p_info) {
	ERR_FAIL_COND(!node_data.has(p_info.id));
	node_data[p_info.id] = p_info;
	dirty = true;
}

void EditorNetworkProfiler::_activate_pressed() {
	_update_button_text();

	if (activate->is_pressed()) {
		_restart_sync_window();
		refresh_timer->start();
	} else {
		refresh_timer->stop();
	}

	emit_signal(SNAME("enable_profiling"), activate->is_pressed());
}

void EditorNetworkProfiler::_update_button_text() {
	if (activate->is_pressed()) {
		activate->set_button_icon(theme_cache.stop_icon);
		activate->set_text(TTR("Stop"));
	} else {
		activate->set_button_icon(theme_cache.play_icon);
		activate->set_text(TTR("Start"));
	}
}

void EditorNetworkProfiler::started() {
	_clear_pressed();
	activate->set_disabled(false);

	if (EditorSettings::get_singleton()->get_project_metadata("debug_options", "autostart_network_profiler", false)) {
		set_profiling(true);
		refresh_timer->start();
	}
}

void EditorNetworkProfiler::stopped() {
	activate->set_disabled(true);
	set_profiling(false);
	refresh_timer->stop();
}

void EditorNetworkProfiler::set_profiling(bool p_pressed) {
	activate->set_pressed(p_pressed);
	_update_button_text();
	_restart_sync_window();
	emit_signal(SNAME("enable_profiling"), activate->is_pressed());
}

void EditorNetworkProfiler::_clear_pressed() {
	rpc_data.clear();
	sync_data.clear();
	node_data.clear();
	missing_node_data.clear();
	peer_stats.clear();
	peer_history.clear();
	sync_history.clear();
	_restart_sync_window();
	if (!refresh_timer->is_stopped()) {
		refresh_timer->start();
	}
	set_bandwidth(0, 0);
	refresh_rpc_data();
	refresh_replication_data();
	refresh_peer_data();
	refresh_prediction_data();
	_update_graph();
	clear_button->set_disabled(true);
}

void EditorNetworkProfiler::_autostart_toggled(bool p_toggled_on) {
	EditorSettings::get_singleton()->set_project_metadata("debug_options", "autostart_network_profiler", p_toggled_on);
	EditorRunBar::get_singleton()->update_profiler_autostart_indicator();
}

void EditorNetworkProfiler::_replication_button_clicked(TreeItem *p_item, int p_column, int p_idx, MouseButton p_button) {
	if (!p_item) {
		return;
	}
	String meta = p_item->get_metadata(p_column);
	if (meta.size() && ResourceLoader::exists(meta)) {
		emit_signal("open_request", meta);
	}
}

void EditorNetworkProfiler::add_rpc_frame_data(const RPCNodeInfo &p_frame) {
	if (clear_button->is_disabled()) {
		clear_button->set_disabled(false);
	}
	dirty = true;
	if (!rpc_data.has(p_frame.node)) {
		rpc_data.insert(p_frame.node, p_frame);
	} else {
		rpc_data[p_frame.node].incoming_rpc += p_frame.incoming_rpc;
		rpc_data[p_frame.node].outgoing_rpc += p_frame.outgoing_rpc;
	}
	if (p_frame.incoming_rpc) {
		rpc_data[p_frame.node].incoming_size = p_frame.incoming_size / p_frame.incoming_rpc;
	}
	if (p_frame.outgoing_rpc) {
		rpc_data[p_frame.node].outgoing_size = p_frame.outgoing_size / p_frame.outgoing_rpc;
	}
}

void EditorNetworkProfiler::add_sync_frame_data(const SyncInfo &p_frame) {
	if (clear_button->is_disabled()) {
		clear_button->set_disabled(false);
	}
	dirty = true;
	if (!sync_data.has(p_frame.synchronizer)) {
		sync_data[p_frame.synchronizer] = p_frame;
	} else {
		sync_data[p_frame.synchronizer].incoming_syncs += p_frame.incoming_syncs;
		sync_data[p_frame.synchronizer].outgoing_syncs += p_frame.outgoing_syncs;
	}
	Vector2i &sync_bytes = sync_window[p_frame.synchronizer];
	sync_bytes += Vector2i(p_frame.incoming_size, p_frame.outgoing_size);
	SyncInfo &info = sync_data[p_frame.synchronizer];
	if (p_frame.incoming_syncs) {
		info.incoming_size = p_frame.incoming_size / p_frame.incoming_syncs;
	}
	if (p_frame.outgoing_syncs) {
		info.outgoing_size = p_frame.outgoing_size / p_frame.outgoing_syncs;
	}
}

void EditorNetworkProfiler::set_bandwidth(int p_incoming, int p_outgoing) {
	incoming_bandwidth_text->set_text(vformat(TTR("%s/s"), String::humanize_size(p_incoming)));
	outgoing_bandwidth_text->set_text(vformat(TTR("%s/s"), String::humanize_size(p_outgoing)));

	// Make labels more prominent when the bandwidth is greater than 0 to attract user attention
	incoming_bandwidth_text->add_theme_color_override(
			"font_uneditable_color",
			theme_cache.incoming_bandwidth_color * Color(1, 1, 1, p_incoming > 0 ? 1 : 0.5));
	outgoing_bandwidth_text->add_theme_color_override(
			"font_uneditable_color",
			theme_cache.outgoing_bandwidth_color * Color(1, 1, 1, p_outgoing > 0 ? 1 : 0.5));
}

bool EditorNetworkProfiler::is_profiling() {
	return activate->is_pressed();
}

EditorNetworkProfiler::EditorNetworkProfiler() {
	FlowContainer *container = memnew(FlowContainer);
	container->add_theme_constant_override(SNAME("h_separation"), 8 * EDSCALE);
	container->add_theme_constant_override(SNAME("v_separation"), 2 * EDSCALE);
	add_child(container);

	activate = memnew(Button);
	activate->set_toggle_mode(true);
	activate->set_text(TTR("Start"));
	activate->set_disabled(true);
	activate->connect(SceneStringName(pressed), callable_mp(this, &EditorNetworkProfiler::_activate_pressed));
	container->add_child(activate);

	clear_button = memnew(Button);
	clear_button->set_text(TTR("Clear"));
	clear_button->set_disabled(true);
	clear_button->connect(SceneStringName(pressed), callable_mp(this, &EditorNetworkProfiler::_clear_pressed));
	container->add_child(clear_button);

	CheckBox *autostart_checkbox = memnew(CheckBox);
	autostart_checkbox->set_text(TTR("Autostart"));
	autostart_checkbox->set_pressed(EditorSettings::get_singleton()->get_project_metadata("debug_options", "autostart_network_profiler", false));
	autostart_checkbox->connect(SceneStringName(toggled), callable_mp(this, &EditorNetworkProfiler::_autostart_toggled));
	container->add_child(autostart_checkbox);

	Control *c = memnew(Control);
	c->set_h_size_flags(SIZE_EXPAND_FILL);
	container->add_child(c);

	HBoxContainer *hb = memnew(HBoxContainer);
	hb->add_theme_constant_override(SNAME("separation"), 8 * EDSCALE);
	container->add_child(hb);

	Label *lb = memnew(Label);
	// TRANSLATORS: This is the label for the network profiler's incoming bandwidth.
	lb->set_focus_mode(FOCUS_ACCESSIBILITY);
	lb->set_text(TTR("Down", "Network"));
	hb->add_child(lb);

	incoming_bandwidth_text = memnew(LineEdit);
	incoming_bandwidth_text->set_editable(false);
	incoming_bandwidth_text->set_custom_minimum_size(Size2(120, 0) * EDSCALE);
	incoming_bandwidth_text->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_RIGHT);
	incoming_bandwidth_text->set_accessibility_name(TTRC("Incoming Bandwidth"));
	hb->add_child(incoming_bandwidth_text);

	Control *down_up_spacer = memnew(Control);
	down_up_spacer->set_custom_minimum_size(Size2(30, 0) * EDSCALE);
	hb->add_child(down_up_spacer);

	lb = memnew(Label);
	// TRANSLATORS: This is the label for the network profiler's outgoing bandwidth.
	lb->set_focus_mode(FOCUS_ACCESSIBILITY);
	lb->set_text(TTR("Up", "Network"));
	hb->add_child(lb);

	outgoing_bandwidth_text = memnew(LineEdit);
	outgoing_bandwidth_text->set_editable(false);
	outgoing_bandwidth_text->set_custom_minimum_size(Size2(120, 0) * EDSCALE);
	outgoing_bandwidth_text->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_RIGHT);
	outgoing_bandwidth_text->set_accessibility_name(TTRC("Outgoing Bandwidth"));
	hb->add_child(outgoing_bandwidth_text);

	// Set initial texts in the incoming/outgoing bandwidth labels
	set_bandwidth(0, 0);

	VSplitContainer *vsc = memnew(VSplitContainer);
	vsc->set_v_size_flags(SIZE_EXPAND_FILL);
	vsc->set_h_size_flags(SIZE_EXPAND_FILL);
	add_child(vsc);

	HSplitContainer *sc = memnew(HSplitContainer);
	vsc->add_child(sc);
	sc->set_v_size_flags(SIZE_EXPAND_FILL);
	sc->set_h_size_flags(SIZE_EXPAND_FILL);
	sc->set_split_offset(100 * EDSCALE);

	// RPC
	counters_display = memnew(Tree);
	counters_display->set_custom_minimum_size(Size2(280, 0) * EDSCALE);
	counters_display->set_v_size_flags(SIZE_EXPAND_FILL);
	counters_display->set_h_size_flags(SIZE_EXPAND_FILL);
	counters_display->set_hide_folding(true);
	counters_display->set_hide_root(true);
	counters_display->set_columns(3);
	counters_display->set_column_titles_visible(true);
	counters_display->set_column_title(0, TTR("Node"));
	counters_display->set_column_expand(0, true);
	counters_display->set_column_clip_content(0, true);
	counters_display->set_column_custom_minimum_width(0, 60 * EDSCALE);
	counters_display->set_column_title(1, TTR("Incoming RPC"));
	counters_display->set_column_expand(1, false);
	counters_display->set_column_clip_content(1, true);
	counters_display->set_column_custom_minimum_width(1, 120 * EDSCALE);
	counters_display->set_column_title(2, TTR("Outgoing RPC"));
	counters_display->set_column_expand(2, false);
	counters_display->set_column_clip_content(2, true);
	counters_display->set_column_custom_minimum_width(2, 120 * EDSCALE);
	sc->add_child(counters_display);

	// Replication
	replication_display = memnew(Tree);
	replication_display->set_custom_minimum_size(Size2(280, 0) * EDSCALE);
	replication_display->set_v_size_flags(SIZE_EXPAND_FILL);
	replication_display->set_h_size_flags(SIZE_EXPAND_FILL);
	replication_display->set_hide_folding(true);
	replication_display->set_hide_root(true);
	replication_display->set_columns(5);
	replication_display->set_column_titles_visible(true);
	replication_display->set_column_title(0, TTR("Root"));
	replication_display->set_column_expand(0, true);
	replication_display->set_column_clip_content(0, true);
	replication_display->set_column_custom_minimum_width(0, 80 * EDSCALE);
	replication_display->set_column_title(1, TTR("Synchronizer"));
	replication_display->set_column_expand(1, true);
	replication_display->set_column_clip_content(1, true);
	replication_display->set_column_custom_minimum_width(1, 80 * EDSCALE);
	replication_display->set_column_title(2, TTR("Config"));
	replication_display->set_column_expand(2, true);
	replication_display->set_column_clip_content(2, true);
	replication_display->set_column_custom_minimum_width(2, 80 * EDSCALE);
	replication_display->set_column_title(3, TTR("Count"));
	replication_display->set_column_expand(3, false);
	replication_display->set_column_clip_content(3, true);
	replication_display->set_column_custom_minimum_width(3, 80 * EDSCALE);
	replication_display->set_column_title(4, TTR("Size"));
	replication_display->set_column_expand(4, false);
	replication_display->set_column_clip_content(4, true);
	replication_display->set_column_custom_minimum_width(4, 80 * EDSCALE);
	replication_display->connect("button_clicked", callable_mp(this, &EditorNetworkProfiler::_replication_button_clicked));
	sc->add_child(replication_display);

	// Peers
	peers_display = memnew(Tree);
	peers_display->set_custom_minimum_size(Size2(0, 100) * EDSCALE);
	peers_display->set_v_size_flags(SIZE_EXPAND_FILL);
	peers_display->set_hide_root(true);
	peers_display->set_columns(7);
	peers_display->set_column_titles_visible(true);
	const String peer_titles[7] = { TTR("Connection"), TTR("RTT (ms)"), TTR("Jitter (ms)"), TTR("Loss"), TTR("Down"), TTR("Up"), TTR("Up by Type") };
	const int peer_widths[7] = { 160, 80, 80, 70, 90, 90, 200 };
	for (int i = 0; i < 7; i++) {
		peers_display->set_column_title(i, peer_titles[i]);
		peers_display->set_column_expand(i, i == 0 || i == 6);
		peers_display->set_column_clip_content(i, true);
		peers_display->set_column_custom_minimum_width(i, peer_widths[i] * EDSCALE);
	}
	peers_display->set_name(TTR("Connections"));
	peers_display->connect("item_selected", callable_mp(this, &EditorNetworkProfiler::_peer_selected));
	replication_display->connect("item_selected", callable_mp(this, &EditorNetworkProfiler::_sync_selected));

	prediction_display = memnew(Tree);
	prediction_display->set_name(TTR("Prediction"));
	prediction_display->set_hide_root(true);
	prediction_display->set_columns(5);
	prediction_display->set_column_titles_visible(true);
	const String prediction_titles[5] = { TTR("Predicted Node"), TTR("Updates/s"), TTR("Corrections/s"), TTR("Avg Error"), TTR("Max Error") };
	for (int i = 0; i < 5; i++) {
		prediction_display->set_column_title(i, prediction_titles[i]);
		prediction_display->set_column_expand(i, i == 0);
		prediction_display->set_column_clip_content(i, true);
		prediction_display->set_column_custom_minimum_width(i, (i == 0 ? 160 : 100) * EDSCALE);
	}

	TabContainer *tabs = memnew(TabContainer);
	tabs->set_h_size_flags(SIZE_EXPAND_FILL);
	tabs->add_child(peers_display);
	tabs->add_child(prediction_display);

	graph = memnew(NetworkGraph);
	graph->set_custom_minimum_size(Size2(280, 120) * EDSCALE);

	HSplitContainer *bottom = memnew(HSplitContainer);
	bottom->set_v_size_flags(SIZE_EXPAND_FILL);
	bottom->add_child(tabs);
	bottom->add_child(graph);
	vsc->add_child(bottom);

	refresh_timer = memnew(Timer);
	refresh_timer->set_wait_time(0.5);
	refresh_timer->connect("timeout", callable_mp(this, &EditorNetworkProfiler::_refresh));
	add_child(refresh_timer);
}
