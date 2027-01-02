/**************************************************************************/
/*  test_editor_settings.h                                                */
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

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "editor/settings/editor_settings.h"
#include "tests/test_macros.h"
#include "tests/test_utils.h"

namespace TestEditorSettings {

TEST_CASE("[EditorSettings] Find the newest compatible settings across calendar years") {
	const String dir = TestUtils::get_temp_path("editor_settings");
	REQUIRE_EQ(DirAccess::make_dir_absolute(dir), OK);

	auto add_settings = [&](const String &p_version) {
		const String path = dir.path_join("editor_settings-" + p_version + ".tres");
		REQUIRE(FileAccess::open(path, FileAccess::WRITE).is_valid());
	};

	CHECK(EditorSettings::find_settings_file(dir, 27, 1).is_empty());
	add_settings("4");
	add_settings("25.4");
	add_settings("26.0");
	add_settings("27.2");
	CHECK(EditorSettings::find_settings_file(dir, 27, 1).is_empty());
	CHECK_EQ(EditorSettings::find_settings_file(dir, 4, 3), dir.path_join("editor_settings-4.tres"));

	add_settings("26.1");
	CHECK_EQ(EditorSettings::find_settings_file(dir, 27, 1), dir.path_join("editor_settings-26.1.tres"));
	add_settings("26.4");
	CHECK_EQ(EditorSettings::find_settings_file(dir, 27, 1), dir.path_join("editor_settings-26.4.tres"));
	add_settings("27.0");
	CHECK_EQ(EditorSettings::find_settings_file(dir, 27, 1), dir.path_join("editor_settings-27.0.tres"));
	add_settings("27.1");
	CHECK_EQ(EditorSettings::find_settings_file(dir, 27, 1), dir.path_join("editor_settings-27.1.tres"));

	add_settings("27.4");
	CHECK_EQ(EditorSettings::find_settings_file(dir, 28, 1), dir.path_join("editor_settings-27.4.tres"));
	CHECK_EQ(EditorSettings::find_settings_file(dir, 29, 1), dir.path_join("editor_settings-27.4.tres"));
}

} // namespace TestEditorSettings
