/**************************************************************************/
/*  mcp_server.cpp                                                        */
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
 * @file mcp_server.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "mcp_server.h"

#include "core/config/project_settings.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/io/resource_uid.h"
#include "core/object/script_language.h"
#include "core/os/os.h"
#include "core/os/thread.h"
#include "mcp_bridge.h"

#include <errno.h>
#include <fcntl.h>
#include <cstdio>

#ifndef WINDOWS_ENABLED
#include <poll.h>
#include <unistd.h>
#else
#include <windows.h>
#endif

MCPServer *MCPServer::singleton = nullptr;

// The text scene saver truncates the target file before querying the uid
// callback for its header uid (ResourceFormatSaverTextInstance::save opens
// with FileAccess::WRITE first), so the original uid cannot be recovered at
// that point — and headless mode has no EditorFileSystem scan to remember it.
// capture_resource_header_uid() stashes the existing uid before saving; the
// callback below returns it for the matching path instead of generating one.
static Mutex _mcp_captured_uid_mutex;
static String _mcp_captured_uid_path; ///< Localized absolute path, same form the saver passes to the callback.
static ResourceUID::ID _mcp_captured_uid = ResourceUID::INVALID_ID;

// Resource saver uid callback for MCP server mode, mirroring the editor's
// EditorFileSystem callback (minus its _find_file branch, since headless
// MCP mode has no EditorFileSystem). Without a registered callback,
// ResourceSaver::get_resource_id_for_path() returns INVALID_ID and saved
// .tscn files lose their uid= attributes on gd_scene headers and
// ext_resources. The fallback reads the uid straight from the file header
// via ResourceLoader::get_resource_uid(), which works without an editor.
static ResourceUID::ID _mcp_resource_saver_get_resource_id_for_path(const String &p_path, bool p_generate) {
	if (!p_path.is_resource_file() || p_path.begins_with(ProjectSettings::get_singleton()->get_project_data_path())) {
		return ResourceUID::INVALID_ID;
	}

	// The file being saved was truncated by the saver before this query, so
	// its header uid cannot be read back; return the uid captured just before
	// the save instead (see capture_resource_header_uid()). Dependencies that
	// are not themselves being saved fall through to the header read below.
	{
		MutexLock lock(_mcp_captured_uid_mutex);
		if (_mcp_captured_uid != ResourceUID::INVALID_ID && _mcp_captured_uid_path == p_path) {
			return _mcp_captured_uid;
		}
	}

	ResourceUID::ID fallback = ResourceLoader::get_resource_uid(p_path);
	if (fallback != ResourceUID::INVALID_ID) {
		return fallback;
	}

	if (p_generate) {
		return ResourceUID::get_singleton()->create_id_for_path(p_path);
	}

	return ResourceUID::INVALID_ID;
}

ResourceUID::ID MCPServer::capture_resource_header_uid(const String &p_res_path) {
	ResourceUID::ID uid = ResourceLoader::get_resource_uid(p_res_path);
	String local_path = ProjectSettings::get_singleton()->localize_path(p_res_path);

	MutexLock lock(_mcp_captured_uid_mutex);
	_mcp_captured_uid_path = local_path;
	_mcp_captured_uid = uid; // INVALID_ID when the file is missing or carries no uid header.
	return uid;
}

void MCPServer::register_generated_uid_after_save(const String &p_res_path, ResourceUID::ID p_captured_uid) {
	if (p_captured_uid != ResourceUID::INVALID_ID) {
		return; // Overwrite kept the file's original uid; nothing new was generated.
	}
	String local_path = ProjectSettings::get_singleton()->localize_path(p_res_path);
	ResourceUID::ID written = ResourceLoader::get_resource_uid(local_path);
	if (written == ResourceUID::INVALID_ID || ResourceUID::get_singleton()->has_id(written)) {
		return;
	}
	// create_id_for_path() allocates a uid without registering it, so the
	// registry's uniqueness check cannot see ids generated through MCP saves:
	// two paths that seed identically (e.g. differing only in case) would
	// receive the same uid. Register the uid actually written so the next
	// generation avoids it. Keyed on the localized res:// form, matching the
	// capture stash.
	ResourceUID::get_singleton()->add_id(written, local_path);
}

MCPServer::MCPServer() {
	singleton = this;
	protocol = memnew(MCPProtocol);
#ifndef WINDOWS_ENABLED
	if (pipe(wake_fds) != 0) {
		wake_fds[0] = -1;
		wake_fds[1] = -1;
	}
#else
	wake_event = CreateEventW(nullptr, TRUE, FALSE, nullptr);
#endif
}

MCPServer::~MCPServer() {
	if (is_game_running()) {
		Error err = stop_game_process();
		if (err != OK) {
			ERR_PRINT("Failed to stop the MCP-owned game process during server destruction: " + itos(err));
		}
	}
	stop();

	// Wait for server loop to exit to prevent use-after-free of protocol
	uint64_t start_time = OS::get_singleton()->get_ticks_msec();
	while (running) {
		if (OS::get_singleton()->get_ticks_msec() - start_time > 3000) { // 3s timeout
			fprintf(stderr, "[MCP] Server shutdown timed out\n");
			break;
		}
		OS::get_singleton()->delay_usec(1000);
	}

#ifndef WINDOWS_ENABLED
	if (wake_fds[0] != -1) {
		close(wake_fds[0]);
	}
	if (wake_fds[1] != -1) {
		close(wake_fds[1]);
	}
#else
	if (wake_event) {
		CloseHandle((HANDLE)wake_event);
		wake_event = nullptr;
	}
#endif

	if (protocol) {
		memdelete(protocol);
		protocol = nullptr;
	}
	singleton = nullptr;
}

void MCPServer::_bind_methods() {
	ClassDB::bind_method(D_METHOD("start"), &MCPServer::start);
	ClassDB::bind_method(D_METHOD("stop"), &MCPServer::stop);
	ClassDB::bind_method(D_METHOD("is_running"), &MCPServer::is_running);
}

String MCPServer::_read_line() {
#ifdef WINDOWS_ENABLED
	HANDLE stdin_handle = GetStdHandle(STD_INPUT_HANDLE);
	if (stdin_handle == INVALID_HANDLE_VALUE || stdin_handle == nullptr) {
		should_stop = true;
		return String();
	}

	HANDLE handles[2] = { stdin_handle, (HANDLE)wake_event };
	DWORD handle_count = wake_event ? 2 : 1;

	while (!should_stop) {
		int newline_pos = stdin_buffer.find("\n");
		if (newline_pos != -1) {
			String line = stdin_buffer.substr(0, newline_pos);
			stdin_buffer = stdin_buffer.substr(newline_pos + 1);
			return line.strip_edges();
		}

		DWORD wait_result = WaitForMultipleObjects(handle_count, handles, FALSE, 100);
		if (wait_result == WAIT_TIMEOUT) {
			continue;
		}
		if (wait_result == WAIT_FAILED) {
			should_stop = true;
			return String();
		}
		if (wake_event && wait_result == WAIT_OBJECT_0 + 1) {
			return String();
		}

		char buffer[4096];
		DWORD bytes_read = 0;
		if (!ReadFile(stdin_handle, buffer, sizeof(buffer), &bytes_read, nullptr) || bytes_read == 0) {
			should_stop = true;
			return String();
		}
		stdin_buffer += String::utf8(buffer, bytes_read);
	}
	return String();
#else
	while (!should_stop) {
		// 1. Check if we already have a complete line in the buffer
		int newline_pos = stdin_buffer.find("\n");
		if (newline_pos != -1) {
			String line = stdin_buffer.substr(0, newline_pos);
			stdin_buffer = stdin_buffer.substr(newline_pos + 1);
			return line.strip_edges();
		}

		// 2. No line? Wait for data using poll
		struct pollfd p_fds[2];
		p_fds[0].fd = STDIN_FILENO;
		p_fds[0].events = POLLIN;
		p_fds[1].fd = wake_fds[0];
		p_fds[1].events = POLLIN;

		int ret = poll(p_fds, 2, 100); // 100ms timeout for responsiveness
		if (ret < 0) {
			if (errno == EINTR) {
				continue;
			}
			should_stop = true;
			return String();
		}

		if (ret > 0) {
			if (p_fds[1].revents & POLLIN) {
				// Woken up by internal pipe
				char c;
				int r = read(wake_fds[0], &c, 1);
				(void)r;
				return String();
			}

			if (p_fds[0].revents & POLLIN) {
				// Raw read from stdin
				char buf[4096];
				ssize_t bytes = read(STDIN_FILENO, buf, sizeof(buf));
				if (bytes > 0) {
					stdin_buffer += String::utf8(buf, bytes);
					// Continue to loop to extract the line from buffer
				} else if (bytes == 0) {
					// EOF
					should_stop = true;
					return String();
				} else if (errno != EAGAIN && errno != EINTR) {
					should_stop = true;
					return String();
				}
			}
		}
	}
	return String();
#endif
}

void MCPServer::_write_line(const String &p_line) {
	CharString utf8 = p_line.utf8();
	fprintf(stdout, "%s\n", utf8.get_data());
	fflush(stdout);
}

void MCPServer::_bridge_thread_func(void *p_userdata) {
	MCPServer *ms = (MCPServer *)p_userdata;
	while (!ms->should_stop) {
		if (MCPBridge::get_singleton()) {
			MCPBridge::get_singleton()->update();
		}
		ms->_check_game_process();
		OS::get_singleton()->delay_usec(10000); // 10ms
	}
}

void MCPServer::_check_game_process() {
	MutexLock lock(process_mutex);
	if (game_pid != 0) {
		if (!OS::get_singleton()->is_process_running(game_pid)) {
			fprintf(stderr, "[MCP] Game process %d exited.\n", (int)game_pid);
			game_pid = 0;
		}
	}
}

Error MCPServer::start_game_process(const List<String> &p_args, const String &p_log_path) {
	if (is_game_running()) {
		Error err = stop_game_process();
		if (err != OK) {
			return err;
		}
	}

	MutexLock lock(process_mutex);
	game_log_path = p_log_path;
	Error err = OS::get_singleton()->create_process(OS::get_singleton()->get_executable_path(), p_args, &game_pid);
	if (err != OK) {
		game_pid = 0;
	}
	return err;
}

Error MCPServer::stop_game_process() {
	OS::ProcessID pid_to_kill = 0;
	{
		MutexLock lock(process_mutex);
		if (game_pid == 0) {
			return ERR_DOES_NOT_EXIST;
		}
		pid_to_kill = game_pid;
	}

	MCPBridge *bridge = MCPBridge::get_singleton();
	if (bridge && bridge->is_client_connected()) {
		bridge->send_command("quit", Dictionary(), /* p_wait_for_response = */ false);
		uint64_t start = OS::get_singleton()->get_ticks_msec();
		while (OS::get_singleton()->is_process_running(pid_to_kill) && OS::get_singleton()->get_ticks_msec() - start < 3000) {
			OS::get_singleton()->delay_usec(10000);
		}
	}

	if (OS::get_singleton()->is_process_running(pid_to_kill)) {
		Error err = OS::get_singleton()->kill(pid_to_kill);
		if (err != OK) {
			return err;
		}

		uint64_t start = OS::get_singleton()->get_ticks_msec();
		while (OS::get_singleton()->is_process_running(pid_to_kill) && OS::get_singleton()->get_ticks_msec() - start < 1000) {
			OS::get_singleton()->delay_usec(10000);
		}
	}

	if (OS::get_singleton()->is_process_running(pid_to_kill)) {
		return ERR_TIMEOUT;
	}
	if (bridge) {
		bridge->disconnect_peer();
	}

	MutexLock lock(process_mutex);
	if (game_pid == pid_to_kill) {
		game_pid = 0;
	}
	return OK;
}

bool MCPServer::is_game_running() const {
	MutexLock lock(process_mutex);
	if (game_pid == 0) {
		return false;
	}
	return OS::get_singleton()->is_process_running(game_pid);
}

String MCPServer::get_game_log_path() const {
	MutexLock lock(process_mutex);
	return game_log_path;
}

OS::ProcessID MCPServer::get_game_pid() const {
	MutexLock lock(process_mutex);
	return game_pid;
}

void MCPServer::_server_loop() {
	should_stop = false;
#ifdef WINDOWS_ENABLED
	if (wake_event) {
		ResetEvent((HANDLE)wake_event);
	}
#endif
	bridge_thread.start(_bridge_thread_func, this);
	fprintf(stderr, "[MCP] Redot MCP Server started\n");
	fflush(stderr);

	while (!should_stop) {
		String line = _read_line();
		if (line.is_empty()) {
			if (should_stop) {
				break;
			}
			continue;
		}
		line = line.strip_edges();
		if (line.is_empty()) {
			continue;
		}

		if (protocol && !should_stop) {
			String response = protocol->process_string(line);
			if (!response.is_empty()) {
				_write_line(response);
			}
		}
	}

	if (is_game_running()) {
		Error err = stop_game_process();
		if (err != OK) {
			ERR_PRINT("Failed to stop the MCP-owned game process during server shutdown: " + itos(err));
		}
	}
	should_stop = true;
	bridge_thread.wait_to_finish();
	fprintf(stderr, "[MCP] Redot MCP Server stopped\n");
	fflush(stderr);
}

void MCPServer::start() {
	bool expected = false;
	if (!running.compare_exchange_strong(expected, true)) {
		return;
	}

	// Preserve uid= attributes when scene tools save .tscn files.
	ResourceSaver::set_get_resource_id_for_path(_mcp_resource_saver_get_resource_id_for_path);

	_server_loop();
	running = false;

	ResourceSaver::set_get_resource_id_for_path(nullptr);
}

void MCPServer::stop() {
	if (!running) {
		return;
	}
	should_stop = true;
#ifndef WINDOWS_ENABLED
	if (wake_fds[1] != -1) {
		char c = 0;
		int r = write(wake_fds[1], &c, 1);
		(void)r;
	}
#else
	if (wake_event) {
		SetEvent((HANDLE)wake_event);
	}
#endif
}

void MCPServer::run_tests(const String &p_script_path) {
	fprintf(stderr, "[MCP] Running tests from: %s\n", p_script_path.utf8().get_data());
	Error err;
	Ref<Resource> res = ResourceLoader::load(p_script_path, "", ResourceFormatLoader::CACHE_MODE_REUSE, &err);
	if (err != OK || res.is_null()) {
		fprintf(stderr, "[MCP] Failed to load test script: %s (Error: %d)\n", p_script_path.utf8().get_data(), err);
		return;
	}
	Ref<Script> script = res;
	if (script.is_null()) {
		fprintf(stderr, "[MCP] Resource is not a script: %s\n", p_script_path.utf8().get_data());
		return;
	}
	Object *obj = ClassDB::instantiate(script->get_instance_base_type());
	if (!obj) {
		fprintf(stderr, "[MCP] Failed to instantiate base type: %s\n", String(script->get_instance_base_type()).utf8().get_data());
		return;
	}
	obj->set_script(script);
	ScriptInstance *si = obj->get_script_instance();
	if (si) {
		Callable::CallError ce;
		Variant ret = obj->callp("run", nullptr, 0, ce);
		if (ce.error == Callable::CallError::CALL_OK) {
			fprintf(stderr, "[MCP] Test finished. Return value: %s\n", ret.get_construct_string().utf8().get_data());
		} else if (ce.error == Callable::CallError::CALL_ERROR_INVALID_METHOD) {
			fprintf(stderr, "[MCP] Test script missing 'run()' method or script not fully initialized\n");
		} else {
			fprintf(stderr, "[MCP] Error calling 'run()': %d\n", ce.error);
		}
	} else {
		fprintf(stderr, "[MCP] Script instance could not be created for %s\n", p_script_path.utf8().get_data());
	}
	if (!Object::cast_to<RefCounted>(obj)) {
		memdelete(obj);
	}
}
