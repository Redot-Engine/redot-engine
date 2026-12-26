/**************************************************************************/
/*  engine_importer.cpp                                                   */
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

#include "engine_importer.h"

#include "block_script_converter.h"
#include "event_sheet_converter.h"
#include "keyvalue_asset_converter.h"
#include "text_level_converter.h"

#include "../unity/unity_importer.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/object/class_db.h"

void EngineImporter::_bind_methods() {
}

Dictionary EngineImporter::get_project_info(const String &p_source_dir) const {
	Dictionary info;
	info["engine"] = get_engine_id();
	info["engine_name"] = get_engine_name();
	info["path"] = p_source_dir;
	info["name"] = p_source_dir.get_file();
	info["direct_open"] = supports_direct_open();
	return info;
}

ProjectImportRegistry *ProjectImportRegistry::singleton = nullptr;

ProjectImportRegistry *ProjectImportRegistry::get_singleton() {
	static ProjectImportRegistry registry;
	return &registry;
}

void ProjectImportRegistry::add_importer(const Ref<EngineImporter> &p_importer) {
	ERR_FAIL_COND(p_importer.is_null());
	for (const Ref<EngineImporter> &existing : importers) {
		if (existing.is_valid() && existing->get_engine_id() == p_importer->get_engine_id()) {
			return;
		}
	}
	importers.push_back(p_importer);
}

Ref<EngineImporter> ProjectImportRegistry::find_importer_for(const String &p_source_dir) const {
	for (const Ref<EngineImporter> &importer : importers) {
		if (importer.is_valid() && importer->can_import(p_source_dir)) {
			return importer;
		}
	}
	return Ref<EngineImporter>();
}

Ref<EngineImporter> ProjectImportRegistry::get_importer(const String &p_engine_id) const {
	for (const Ref<EngineImporter> &importer : importers) {
		if (importer.is_valid() && importer->get_engine_id() == p_engine_id) {
			return importer;
		}
	}
	return Ref<EngineImporter>();
}

namespace ProjectImportUtils {

Error ensure_dir(const String &p_path) {
	if (p_path.is_empty()) {
		return OK;
	}
	Ref<DirAccess> d = DirAccess::create_for_path(p_path);
	ERR_FAIL_COND_V_MSG(d.is_null(), ERR_CANT_CREATE, vformat("Cannot create directory access for '%s'.", p_path));
	return d->make_dir_recursive(p_path);
}

Error write_text(const String &p_path, const String &p_text) {
	Error err = ensure_dir(p_path.get_base_dir());
	ERR_FAIL_COND_V(err != OK, err);
	Ref<FileAccess> f = FileAccess::open(p_path, FileAccess::WRITE, &err);
	ERR_FAIL_COND_V_MSG(f.is_null(), err != OK ? err : ERR_CANT_CREATE, vformat("Cannot write '%s'.", p_path));
	f->store_string(p_text);
	return OK;
}

Error copy_file(const String &p_from, const String &p_to) {
	Error err = ensure_dir(p_to.get_base_dir());
	ERR_FAIL_COND_V(err != OK, err);

	Ref<FileAccess> src = FileAccess::open(p_from, FileAccess::READ, &err);
	ERR_FAIL_COND_V_MSG(src.is_null(), err != OK ? err : ERR_FILE_CANT_OPEN, vformat("Cannot read '%s'.", p_from));

	Ref<FileAccess> dst = FileAccess::open(p_to, FileAccess::WRITE, &err);
	ERR_FAIL_COND_V_MSG(dst.is_null(), err != OK ? err : ERR_FILE_CANT_WRITE, vformat("Cannot write '%s'.", p_to));

	const uint64_t chunk = 1 << 16;
	uint64_t remaining = src->get_length();
	while (remaining > 0) {
		PackedByteArray buffer = src->get_buffer(MIN(remaining, chunk));
		if (buffer.is_empty()) {
			break;
		}
		dst->store_buffer(buffer);
		remaining -= buffer.size();
	}
	return OK;
}

String sanitize_identifier(const String &p_name) {
	String out;
	for (int i = 0; i < p_name.length(); i++) {
		const char32_t c = p_name[i];
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_') {
			out += c;
		} else {
			out += '_';
		}
	}
	if (out.is_empty()) {
		out = "Imported";
	}
	if (out[0] >= '0' && out[0] <= '9') {
		out = "_" + out;
	}
	return out;
}

String sanitize_node_name(const String &p_name) {
	String out = p_name.strip_edges();
	if (out.is_empty()) {
		return "Node";
	}
	static const String invalid = ".:@/\"%";
	for (int i = 0; i < invalid.length(); i++) {
		out = out.replace(invalid.substr(i, 1), "_");
	}
	return out;
}

String res_path_join(const String &p_base, const String &p_relative) {
	String base = p_base;
	if (!base.ends_with("/")) {
		base += "/";
	}
	return base + p_relative.replace_char('\\', '/');
}

String relative_path(const String &p_root, const String &p_path) {
	String root = p_root.replace_char('\\', '/');
	String path = p_path.replace_char('\\', '/');
	if (!root.ends_with("/")) {
		root += "/";
	}
	if (path.begins_with(root)) {
		return path.substr(root.length());
	}
	return path;
}

bool is_ignored_directory(const String &p_name) {
	static const char *ignored[] = {
		"Library", "Temp", "Logs", "obj", "obj.meta", "Build", "Builds", "UserSettings",
		".git", ".vs", ".idea", ".vscode", "node_modules", "PackageCache", "Recordings"
	};
	for (const char *name : ignored) {
		if (p_name == name) {
			return true;
		}
	}
	return p_name.begins_with(".");
}

bool is_text_yaml(const String &p_path) {
	Ref<FileAccess> f = FileAccess::open(p_path, FileAccess::READ);
	if (f.is_null()) {
		return false;
	}
	const Vector<uint8_t> head_bytes = f->get_buffer(8);
	const String head = String::utf8((const char *)head_bytes.ptr(), head_bytes.size());
	return head.begins_with("%YAML") || head.begins_with("---");
}

bool is_single_file_format(const String &p_path) {
	const String extension = p_path.get_extension().to_lower();
	const Vector<String> extensions = get_single_file_extensions();
	return extensions.has(extension);
}

Vector<String> get_single_file_extensions() {
	Vector<String> extensions;
	extensions.push_back("gdg");
	extensions.push_back("json");
	extensions.push_back("sb3");
	extensions.push_back("vmf");
	extensions.push_back("vmt");
	extensions.push_back("vmat");
	extensions.push_back("smd");
	extensions.push_back("t3d");
	extensions.push_back("uproject");
	extensions.push_back("unity");
	extensions.push_back("prefab");
	extensions.push_back("mat");
	extensions.push_back("shader");
	extensions.push_back("anim");
	extensions.push_back("controller");
	extensions.push_back("cs");
	extensions.push_back("asset");
	extensions.push_back("unitypackage");
	return extensions;
}

Error convert_file(const String &p_path, const String &p_output_dir) {
	ERR_FAIL_COND_V(!FileAccess::exists(p_path), ERR_FILE_NOT_FOUND);
#ifdef TOOLS_ENABLED
	const String extension = p_path.get_extension().to_lower();
	if (extension == "gdg" || extension == "json") {
		return EventSheetConverter::convert(p_path, p_output_dir.path_join("scripts"));
	}
	if (extension == "sb3") {
		return BlockScriptConverter::convert(p_path, p_output_dir.path_join("scripts"));
	}
	if (extension == "vmf") {
		return KeyValueAssetConverter::convert_vmf(p_path, p_output_dir.path_join("levels"));
	}
	if (extension == "vmt" || extension == "vmat") {
		return KeyValueAssetConverter::convert_vmt(p_path, p_output_dir.path_join("materials"));
	}
	if (extension == "smd") {
		return KeyValueAssetConverter::convert_smd(p_path, p_output_dir.path_join("meshes"));
	}
	if (extension == "t3d") {
		return TextLevelConverter::convert_t3d(p_path, p_output_dir.path_join("levels"));
	}
	if (extension == "uproject") {
		return TextLevelConverter::convert_uproject(p_path, p_output_dir.path_join("projects"));
	}
	if (extension == "unity" || extension == "prefab" || extension == "mat" || extension == "shader" ||
			extension == "anim" || extension == "controller" || extension == "cs" || extension == "asset" ||
			extension == "unitypackage") {
		return UnityImporter::convert_file(p_path, p_output_dir);
	}
	return ERR_FILE_UNRECOGNIZED;
#else
	return ERR_UNAVAILABLE;
#endif
}

} // namespace ProjectImportUtils

void ProjectImport::_bind_methods() {
	ClassDB::bind_static_method("ProjectImport", D_METHOD("get_project_info", "source"), &ProjectImport::get_project_info);
	ClassDB::bind_static_method("ProjectImport", D_METHOD("convert", "source", "target", "options"), &ProjectImport::convert, DEFVAL(Dictionary()));
	ClassDB::bind_static_method("ProjectImport", D_METHOD("convert_file", "source", "target"), &ProjectImport::convert_file);
}

Dictionary ProjectImport::get_project_info(const String &p_source_dir) {
	Dictionary info;
	Ref<EngineImporter> importer = ProjectImportRegistry::get_singleton()->find_importer_for(p_source_dir);
	if (importer.is_valid()) {
		info = importer->get_project_info(p_source_dir);
	}
	return info;
}

Dictionary ProjectImport::convert(const String &p_source_dir, const String &p_target_dir, const Dictionary &p_options) {
	Dictionary result;
	Ref<EngineImporter> importer = ProjectImportRegistry::get_singleton()->find_importer_for(p_source_dir);
	if (importer.is_null()) {
		result["ok"] = false;
		result["errors"] = 1;
		result["error"] = "No importer recognizes this project folder.";
		return result;
	}
	result = importer->import_project(p_source_dir, p_target_dir, p_options);
	result["ok"] = (int)result.get("errors", 0) == 0;
	result["engine"] = importer->get_engine_id();
	return result;
}

Dictionary ProjectImport::convert_file(const String &p_source_path, const String &p_target_dir) {
	Dictionary result;
	result["source_path"] = p_source_path;
	result["target_path"] = p_target_dir;
	const Error err = ProjectImportUtils::convert_file(p_source_path, p_target_dir);
	result["ok"] = err == OK;
	result["error"] = err == OK ? String() : vformat("Could not convert '%s' (error %d).", p_source_path, (int)err);
	return result;
}
