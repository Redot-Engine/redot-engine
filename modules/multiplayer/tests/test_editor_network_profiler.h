/**************************************************************************/
/*  test_editor_network_profiler.h                                        */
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

#ifdef TOOLS_ENABLED

#include "../editor/editor_network_profiler.h"

#include "scene/main/scene_tree.h"
#include "scene/main/timer.h"
#include "scene/main/window.h"
#include "tests/test_macros.h"

namespace TestEditorNetworkProfiler {

TEST_CASE("[Multiplayer][SceneTree][Editor] Clearing the network profiler starts a full sample") {
	EditorNetworkProfiler *profiler = memnew(EditorNetworkProfiler);
	SceneTree::get_singleton()->get_root()->add_child(profiler);
	Button *activate = nullptr;
	Button *clear = nullptr;
	for (const Variant &n : profiler->find_children("*", "Button", true, false)) {
		Button *button = Object::cast_to<Button>(n);
		if (!activate) {
			activate = button;
		} else if (!clear) {
			clear = button;
		}
	}
	const TypedArray<Node> timers = profiler->find_children("*", "Timer", false, false);
	REQUIRE(clear);
	REQUIRE(timers.size() == 1);
	Timer *timer = Object::cast_to<Timer>(timers[0]);

	clear->emit_signal(SceneStringName(pressed));
	CHECK_MESSAGE(timer->is_stopped(), "Clearing must not start a stopped profiler.");

	profiler->set_profiling(true);
	activate->emit_signal(SceneStringName(pressed));
	SceneTree::get_singleton()->process(0.4);
	REQUIRE(timer->get_time_left() < 0.2);
	clear->emit_signal(SceneStringName(pressed));
	CHECK(timer->get_time_left() == doctest::Approx(timer->get_wait_time()));

	memdelete(profiler);
}

} // namespace TestEditorNetworkProfiler

#endif // TOOLS_ENABLED
