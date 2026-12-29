/**************************************************************************/
/*  project_converter_plugin.cpp                                          */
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

#include "project_converter_plugin.h"

#ifdef TOOLS_ENABLED

#include "import/engine_importer.h"

#include "core/config/project_settings.h"
#include "core/os/os.h"
#include "core/string/print_string.h"
#include "editor/editor_node.h"

// ---------------------------------------------------------------------------
// Helper: make sure res://imported/<sub>/ exists and return its filesystem path.
// ---------------------------------------------------------------------------
static String _output_dir(const String &p_sub) {
	String res_dir = "res://imported/" + p_sub;
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_RESOURCES);
	if (da.is_valid()) {
		da->make_dir_recursive(res_dir.replace("res://", ""));
	}
	// Return absolute filesystem path for the converters which use ACCESS_FILESYSTEM.
	String abs = ProjectSettings::get_singleton()->globalize_path(res_dir);
	return abs;
}

// ---------------------------------------------------------------------------
// _notification
// ---------------------------------------------------------------------------
void ProjectConverterPlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			// --- Whole-project import (Unity, extensible via the registry) ---
			add_tool_menu_item(TTR("Import Project from Another Engine..."),
					callable_mp(this, &ProjectConverterPlugin::_show_project_dialog));

			project_dialog = memnew(EditorFileDialog);
			project_dialog->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_DIR);
			project_dialog->set_title(TTR("Select a Project Folder"));
			project_dialog->connect("dir_selected",
					callable_mp(this, &ProjectConverterPlugin::_on_project_selected));
			EditorNode::get_singleton()->call_deferred("add_child", project_dialog);

			project_choice_dialog = memnew(AcceptDialog);
			project_choice_dialog->set_title(TTR("Open or Convert Project"));
			project_choice_dialog->add_button(TTR("Open In Place"), true, "open_in_place");
			project_choice_dialog->add_button(TTR("Convert A Copy (C#)"), true, "convert_copy");
			project_choice_dialog->add_button(TTR("Convert A Copy as GDScript"), true, "convert_copy_gdscript");
			project_choice_dialog->connect("custom_action",
					callable_mp(this, &ProjectConverterPlugin::_on_project_choice));
			EditorNode::get_singleton()->call_deferred("add_child", project_choice_dialog);

			// --- Single-file import (dispatched by extension) ---
			add_tool_menu_item(TTR("Import Project or Asset File..."),
					callable_mp(this, &ProjectConverterPlugin::_show_asset_dialog));

			asset_dialog = memnew(EditorFileDialog);
			asset_dialog->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_FILE);
			asset_dialog->set_title(TTR("Select a Project or Asset File"));
			for (const String &extension : ProjectImportUtils::get_single_file_extensions()) {
				asset_dialog->add_filter("*." + extension, extension.to_upper() + TTR(" File"));
			}
			asset_dialog->connect("file_selected",
					callable_mp(this, &ProjectConverterPlugin::_on_asset_file_selected));
			EditorNode::get_singleton()->call_deferred("add_child", asset_dialog);
		} break;

		case NOTIFICATION_EXIT_TREE: {
			remove_tool_menu_item(TTR("Import Project from Another Engine..."));
			remove_tool_menu_item(TTR("Import Project or Asset File..."));
		} break;
	}
}

// ---------------------------------------------------------------------------
// Whole-project import
// ---------------------------------------------------------------------------
void ProjectConverterPlugin::_show_project_dialog() {
	project_dialog->popup_file_dialog();
}

void ProjectConverterPlugin::_on_project_selected(const String &p_path) {
	Ref<EngineImporter> importer = ProjectImportRegistry::get_singleton()->find_importer_for(p_path);
	if (importer.is_null()) {
		EditorNode::get_singleton()->show_warning(
				TTR("No importer recognizes this folder.\nSelect the root folder of a supported project."));
		return;
	}

	pending_project_path = p_path;
	if (importer->supports_direct_open()) {
		const Dictionary info = importer->get_project_info(p_path);
		project_choice_dialog->set_text(vformat(
				TTR("Redot can open this %s project directly, without converting it.\n\nThe original files are read in place and are never modified, so you can keep working in %s. Alternatively, convert a standalone copy into a new Redot project. Converted scripts target Redot C# by default; GDScript conversion is available as an explicit option.\n\nProject: %s\nPath: %s"),
				importer->get_engine_name(),
				importer->get_engine_name(),
				info.get("name", p_path.get_file()),
				p_path));
		project_choice_dialog->popup_centered();
		return;
	}

	_start_project_import(p_path);
}

void ProjectConverterPlugin::_on_project_choice(const StringName &p_action) {
	if (pending_project_path.is_empty()) {
		return;
	}

	if (p_action == SNAME("open_in_place")) {
		// Launch a second editor instance pointed at the original folder. The
		// core project settings detect the source engine and open it in place.
		List<String> args;
		args.push_back("--editor");
		args.push_back("--path");
		args.push_back(pending_project_path);
		const Error err = OS::get_singleton()->create_instance(args);
		if (err != OK) {
			EditorNode::get_singleton()->show_warning(TTR("Could not launch a new Redot instance for this project."));
		}
	} else if (p_action == SNAME("convert_copy")) {
		_start_project_import(pending_project_path);
	} else if (p_action == SNAME("convert_copy_gdscript")) {
		_start_project_import(pending_project_path, "gdscript");
	}
}

void ProjectConverterPlugin::_start_project_import(const String &p_path, const String &p_script_language) {
	Ref<EngineImporter> importer = ProjectImportRegistry::get_singleton()->find_importer_for(p_path);
	if (importer.is_null()) {
		return;
	}

	const Dictionary info = importer->get_project_info(p_path);
	const String project_name = info.get("name", p_path.get_file());

	// Bake next to the source project so the output is a real, self-contained
	// Redot project that the project manager can open (and not a nested
	// project inside the currently open one).
	String target = p_path.get_base_dir().path_join(project_name + "_redot");
	int suffix = 2;
	while (DirAccess::exists(target)) {
		target = p_path.get_base_dir().path_join(vformat("%s_redot%d", project_name, suffix++));
	}

	EditorNode::get_singleton()->show_warning(vformat(TTR("Converting %s project \"%s\".\nThe editor may be unresponsive while assets are converted."), importer->get_engine_name(), project_name));

	Dictionary options;
	options["script_language"] = p_script_language;
	const Dictionary result = importer->import_project(p_path, target, options);
	const int errors = result.get("errors", 0);
	const int converted = result.get("converted", 0);
	const int warnings = result.get("warnings", 0);

	if (errors > 0) {
		EditorNode::get_singleton()->show_warning(vformat(
				TTR("%s conversion finished with %d error(s).\nConverted: %d, warnings: %d.\nSee %s/import_report.md for details."),
				importer->get_engine_name(), errors, converted, warnings, target));
	} else {
		EditorNode::get_singleton()->show_warning(vformat(
				TTR("%s conversion finished.\nConverted: %d, warnings: %d.\nOutput project: %s\n\nOpen it from the project manager or with:\nredot --path \"%s\""),
				importer->get_engine_name(), converted, warnings, target, target));
	}
}

// ---------------------------------------------------------------------------
// Single-file import
// ---------------------------------------------------------------------------
void ProjectConverterPlugin::_show_asset_dialog() {
	asset_dialog->popup_file_dialog();
}

void ProjectConverterPlugin::_on_asset_file_selected(const String &p_path) {
	const String out = _output_dir("assets");
	const Error err = ProjectImportUtils::convert_file(p_path, out);
	if (err == OK) {
		EditorNode::get_singleton()->show_warning(
				TTR("File imported successfully.\nOutput: ") + out);
	} else {
		EditorNode::get_singleton()->show_warning(
				TTR("Import failed (error ") + itos(err) + TTR("). Check the Output panel for details."));
	}
}

#endif // TOOLS_ENABLED
