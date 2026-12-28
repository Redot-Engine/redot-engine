/**************************************************************************/
/*  unity_csharp.h                                                        */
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

#include "core/string/ustring.h"
#include "core/templates/vector.h"

/// Default Unity script target. Converted scripts are emitted as Redot C#
/// against the bundled UnityEngine compatibility layer; GDScript remains an
/// explicit opt-in for projects that prefer it.
enum class UnityScriptTarget {
	CSHARP,
	GDSCRIPT,
};

/// Converts a Unity C# source file into a Redot C# script that runs against
/// the bundled UnityEngine compatibility layer.
///
/// The compatibility layer implements Unity's lifecycle and common APIs on top
/// of Godot nodes, so conversion mostly preserves the original source and only
/// applies the structural edits required by Godot's C# source generator (all
/// classes are made `partial`) and filters out editor-only scripts.
class UnityCSharpConverter {
public:
	struct Result {
		bool success = false;
		bool skipped = false;
		bool editor_script = false;
		bool is_behaviour = false;
		bool is_scriptable_object = false;
		String class_name;
		String base_name;
		String godot_base;
		String code;
		Vector<String> warnings;
	};

	/// Returns true when a source path lives inside an `Editor` folder.
	static bool is_editor_path(const String &p_path);

	/// Converts one C# source file. `p_expected_class` is the file basename
	/// from Unity and is used to pick the primary class when a file declares
	/// several types.
	static Result convert(const String &p_csharp, const String &p_expected_class = String());

	/// Returns true when `p_source` looks like an editor-only C# script (based
	/// on the folder or unconditional UnityEditor usage).
	static bool is_editor_script(const String &p_path, const String &p_source);
};
