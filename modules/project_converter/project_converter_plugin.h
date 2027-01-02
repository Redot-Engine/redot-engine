/**************************************************************************/
/*  project_converter_plugin.h                                            */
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

#include "editor/gui/editor_file_dialog.h"
#include "editor/plugins/editor_plugin.h"
#include "scene/gui/dialogs.h"

// Single umbrella EditorPlugin for project and asset import. Whole-project
// importers are discovered through ProjectImportRegistry; supported single
// files are dispatched by extension through ProjectImportUtils.
class ProjectConverterPlugin : public EditorPlugin {
	GDCLASS(ProjectConverterPlugin, EditorPlugin);

	// Whole-project import.
	EditorFileDialog *project_dialog = nullptr;
	AcceptDialog *project_choice_dialog = nullptr;
	String pending_project_path;
	void _show_project_dialog();
	void _on_project_selected(const String &p_path);
	void _start_project_import(const String &p_path, const String &p_script_language = "csharp");
	void _on_project_choice(const StringName &p_action);

	// Single-file import.
	EditorFileDialog *asset_dialog = nullptr;
	void _show_asset_dialog();
	void _on_asset_file_selected(const String &p_path);

protected:
	void _notification(int p_what);
	static void _bind_methods() {}

public:
	ProjectConverterPlugin() = default;
	~ProjectConverterPlugin() override = default;
};

#endif // TOOLS_ENABLED
