/**************************************************************************/
/*  unity_script.h                                                        */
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

/// Converts a Unity `MonoBehaviour` C# script into a GDScript file.
///
/// The converter is intentionally conservative: it translates the structure
/// (fields, lifecycle methods, control flow, common Unity APIs) and leaves a
/// clear comment whenever a construct needs manual attention. It never
/// silently drops user code.
class UnityScriptConverter {
public:
	struct Result {
		bool success = false;
		String code;
		String class_name;
		String base_type;
		Vector<String> exports;
		Vector<String> warnings;
	};

	static Result convert(const String &p_csharp, const String &p_expected_class = String());

	/// Builds a minimal, syntactically safe version of a converted script:
	/// fields and method signatures are kept, but every method body is
	/// replaced with `pass` and the unconverted original logic is left in
	/// comments. Used when the full conversion does not compile.
	static String make_stub(const Result &p_result);

	/// Rewrites a conversion result so that it compiles in isolation:
	/// unknown base classes fall back to `Node3D` and, when `p_require_node`
	/// is set, the `class_name` declaration is dropped (direct-open scripts
	/// live outside `res://` and must not register global classes). Returns the
	/// final base type.
	static String sanitize(Result &r_result, bool p_require_node);

	/// Returns whether GDScript's parser and analyzer accept `p_code` as a
	/// script. Used to fall back to a compiling stub when a best-effort
	/// conversion hits an unsupported C# construct.
	static bool is_valid_gdscript(const String &p_code, String *r_error = nullptr);
};
