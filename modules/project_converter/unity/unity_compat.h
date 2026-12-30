/**************************************************************************/
/*  unity_compat.h                                                        */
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

#include "../import/import_report.h"

#include "core/string/ustring.h"

/// Writes the bundled UnityEngine compatibility layer and the Redot C#
/// project files (.csproj/.sln) into a baked Unity conversion.
///
/// The compatibility sources are embedded in the engine binary by
/// `tools/embed_compat.py` (see `compat_sources.h`) so converting a project
/// does not require the engine source tree at runtime.
namespace UnityCompat {
/// Writes all compatibility `.cs` files folded directly into
/// `<p_project_dir>/<p_scripts_folder>/...` alongside converted scripts.
Error write_sources(const String &p_project_dir, Ref<ProjectImportReport> p_report = Ref<ProjectImportReport>(), const String &p_scripts_folder = "Scripts");

/// Writes `<p_assembly_name>.csproj` and `.sln` into `p_project_dir`.
Error write_project_files(const String &p_project_dir, const String &p_assembly_name);

/// Returns a valid C# assembly name derived from a project name.
String make_assembly_name(const String &p_project_name);

/// Path (relative to the project root, using `/`) of the autoload script.
String autoload_script_path();
} // namespace UnityCompat
