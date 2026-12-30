/**************************************************************************/
/*  unity_importer.cpp                                                    */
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

#include "unity_importer.h"

#include "core/config/project_settings.h"
#include "core/input/input_event.h"
#include "core/io/compression.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/resource_saver.h"
#include "core/os/os.h"
#include "core/templates/hash_set.h"
#include "core/variant/variant_parser.h"
#include "core/variant/variant_utility.h"
#include "core/version.h"
#include "scene/animation/animation_player.h"
#include "scene/animation/animation_tree.h"
#include "scene/resources/animation_library.h"
#include "scene/resources/packed_scene.h"

#include "unity_animation.h"
#include "unity_compat.h"
#include "unity_csharp.h"
#include "unity_csharp_script.h"
#include "unity_material.h"
#include "unity_project.h"
#include "unity_scene.h"
#include "unity_script.h"
#include "unity_yaml.h"

#include "modules/modules_enabled.gen.h" // For MODULE_GDSCRIPT_ENABLED.

#ifdef MODULE_GDSCRIPT_ENABLED
#include "modules/gdscript/gdscript.h"
#endif

namespace {

// Unity-only source formats that cannot be opened by Redot as-is. C# scripts
// are converted into the destination project's Scripts/ folder (against the
// bundled UnityEngine compatibility layer by default, or GDScript when
// requested), and managed plugin DLLs are copied so they can be referenced.
const char *const UNITY_ONLY_EXTENSIONS[] = {
	"js", "unity", "prefab", "mat", "shader", "cginc", "hlsl", "shadergraph",
	"shadersubgraph", "asset", "controller", "anim", "overridecontroller", "physicmaterial",
	"physicsmaterial2d", "guiskin", "fontsettings", "preset", "signal", "mixer", "playable",
	"mask", "spriteatlas", "lightingsettings", "lightingdata", "flare", "cubemap",
	"rendertexture", "terrainlayer", "brush", "shadervariants", "meta"
};

bool _is_unity_only(const String &p_extension) {
	for (const char *extension : UNITY_ONLY_EXTENSIONS) {
		if (p_extension == extension) {
			return true;
		}
	}
	return false;
}

// Extensions for which this importer produces converted Redot output (scenes,
// prefabs, materials, shaders). They intentionally stay out of the "manual
// conversion" summary because they are already handled.
bool _is_converted_extension(const String &p_extension) {
	return p_extension == "unity" || p_extension == "prefab" || p_extension == "mat" ||
			p_extension == "shader" || p_extension == "anim" || p_extension == "meta" ||
			p_extension == "controller" || p_extension == "asset";
}

String _unique_output(HashMap<String, int> &r_used, const String &p_dir, const String &p_name, const String &p_extension) {
	int count = r_used.has(p_name) ? r_used[p_name] : 0;
	r_used[p_name] = count + 1;
	const String file_name = count == 0 ? p_name : vformat("%s_%d", p_name, count + 1);
	return p_dir.path_join(file_name + "." + p_extension);
}

void _copy_assets(Ref<UnityProject> p_project, const String &p_target, Ref<ProjectImportReport> p_report) {
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();
	for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
		const UnityProject::AssetInfo &asset = entry.value;
		if (asset.absolute_path.is_empty()) {
			continue;
		}
		const String relative = asset.relative_path.replace_char('\\', '/');
		const String destination = p_target.path_join(relative);

		if (asset.is_folder) {
			ProjectImportUtils::ensure_dir(destination);
			continue;
		}

		const String extension = asset.absolute_path.get_extension().to_lower();
		if (_is_unity_only(extension)) {
			continue;
		}
		// Original C# scripts and assembly definitions are replaced by the
		// converted scripts under Scripts/; copying them would compile the
		// unmodified Unity sources a second time.
		if (extension == "cs" || extension == "asmdef" || extension == "asmref") {
			continue;
		}
		if (ProjectImportUtils::copy_file(asset.absolute_path, destination) == OK) {
			p_report->add_converted();
		} else {
			p_report->warning(vformat("Could not copy asset '%s'.", relative), asset.absolute_path);
		}
	}
}

static String _finalize_script_code(UnityScriptConverter::Result &r_converted, bool p_require_node, const String &p_source_path, const String &p_output_path, Ref<ProjectImportReport> p_report) {
	(void)UnityScriptConverter::sanitize(r_converted, p_require_node);
	String error;
	if (UnityScriptConverter::is_valid_gdscript(r_converted.code, &error)) {
		return r_converted.code;
	}
	if (OS::get_singleton()->has_environment("REDOT_UNITY_DUMP_RAW")) {
		ProjectImportUtils::ensure_dir(p_output_path.get_base_dir());
		Ref<FileAccess> raw = FileAccess::open(p_output_path + ".raw", FileAccess::WRITE);
		if (raw.is_valid()) {
			raw->store_string(r_converted.code);
		}
	}
	const String first_error = error;
	String stub = UnityScriptConverter::make_stub(r_converted);
	String stub_error;
	if (!UnityScriptConverter::is_valid_gdscript(stub, &stub_error)) {
		String base = r_converted.base_type.is_empty() ? String("Node3D") : r_converted.base_type;
		if (!ClassDB::class_exists(base)) {
			base = "Node3D";
		}
		stub = vformat("# Auto-converted from Unity C# by the Redot Unity importer.\nextends %s\n\nfunc _ready():\n\tpass\n", base);
	}
	if (p_report.is_valid()) {
		p_report->warning(vformat("Converted script '%s' did not compile (%s); a compiling stub was written instead. Port the original C# logic manually.", p_output_path.get_file(), first_error), p_source_path);
	}
	return stub;
}

UnityScriptTarget _script_target_from_options(const Dictionary &p_options, Ref<ProjectImportReport> p_report) {
	const Variant raw = p_options.get("script_language", Variant());
	if (raw.get_type() == Variant::NIL || String(raw).strip_edges().is_empty()) {
		return UnityScriptTarget::CSHARP;
	}
	const String language = String(raw).strip_edges().to_lower();
	if (language == "gdscript" || language == "gd" || language == "gds") {
		return UnityScriptTarget::GDSCRIPT;
	}
	if (language == "csharp" || language == "c#" || language == "cs" || language == "dotnet") {
		return UnityScriptTarget::CSHARP;
	}
	if (p_report.is_valid()) {
		p_report->warning(vformat("Unknown script_language option '%s'; using C#.", language));
	}
	return UnityScriptTarget::CSHARP;
}

String _script_relative_path(const String &p_assets_relative) {
	String relative = p_assets_relative.replace_char('\\', '/');
	if (relative.begins_with("Assets/")) {
		relative = relative.substr(7);
	}
	if (relative.begins_with("Scripts/")) {
		relative = relative.substr(8);
	}
	return relative;
}

void _convert_scripts(Ref<UnityProject> p_project, const String &p_scripts_dir, UnityScriptTarget p_target, HashMap<String, UnityScriptInfo> &r_csharp_scripts, Ref<ProjectImportReport> p_report) {
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();

	if (p_target == UnityScriptTarget::CSHARP) {
		struct ScriptEntry {
			String guid;
			const UnityProject::AssetInfo *asset = nullptr;
		};
		Vector<ScriptEntry> scripts;
		for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
			if (entry.value.absolute_path.get_extension().to_lower() == "cs") {
				ScriptEntry script_entry;
				script_entry.guid = entry.key;
				script_entry.asset = &entry.value;
				scripts.push_back(script_entry);
			}
		}
		for (int i = 1; i < scripts.size(); i++) {
			const ScriptEntry entry = scripts[i];
			int j = i - 1;
			while (j >= 0 && scripts[j].asset->relative_path > entry.asset->relative_path) {
				scripts.write[j + 1] = scripts[j];
				j--;
			}
			scripts.write[j + 1] = entry;
		}

		struct ConvertedScript {
			String guid;
			const UnityProject::AssetInfo *asset = nullptr;
			UnityCSharpConverter::Result converted;
		};
		Vector<ConvertedScript> converted_scripts;
		for (const ScriptEntry &entry : scripts) {
			const UnityProject::AssetInfo &asset = *entry.asset;
			if (UnityCSharpConverter::is_editor_path(asset.relative_path)) {
				p_report->info(vformat("Skipped editor-only C# script '%s'.", asset.relative_path.replace_char('\\', '/')), asset.absolute_path);
				p_report->add_skipped();
				continue;
			}
			Error err = OK;
			const String source = FileAccess::get_file_as_string(asset.absolute_path, &err);
			if (err != OK) {
				p_report->warning("Could not read C# script.", asset.absolute_path);
				continue;
			}
			UnityCSharpConverter::Result converted = UnityCSharpConverter::convert(source, asset.absolute_path.get_file().get_basename());
			if (converted.editor_script || converted.skipped) {
				for (const String &warning : converted.warnings) {
					p_report->info(warning, asset.absolute_path);
				}
				p_report->info(vformat("Skipped editor-only C# script '%s'.", asset.relative_path.replace_char('\\', '/')), asset.absolute_path);
				p_report->add_skipped();
				continue;
			}
			if (!converted.success || converted.class_name.is_empty()) {
				for (const String &warning : converted.warnings) {
					p_report->warning(warning, asset.absolute_path);
				}
				p_report->warning("C# script could not be converted and was skipped.", asset.absolute_path);
				p_report->add_skipped();
				continue;
			}
			ConvertedScript converted_script;
			converted_script.guid = entry.guid;
			converted_script.asset = &asset;
			converted_script.converted = converted;
			converted_scripts.push_back(converted_script);
		}

		// Ensure a script whose source file already matches its primary class
		// claims the canonical <Class>.cs name before companion files (for
		// example partial class files) fall back to their source file names.
		for (int i = 1; i < converted_scripts.size(); i++) {
			const ConvertedScript entry = converted_scripts[i];
			const bool entry_matches = entry.asset->absolute_path.get_file().get_basename() == entry.converted.class_name;
			int j = i - 1;
			while (j >= 0) {
				const ConvertedScript &previous = converted_scripts[j];
				const bool previous_matches = previous.asset->absolute_path.get_file().get_basename() == previous.converted.class_name;
				if (previous_matches == entry_matches) {
					if (previous.asset->relative_path <= entry.asset->relative_path) {
						break;
					}
				} else if (!previous_matches) {
					break;
				}
				converted_scripts.write[j + 1] = previous;
				j--;
			}
			converted_scripts.write[j + 1] = entry;
		}

		HashSet<String> written_files;
		for (const ConvertedScript &entry : converted_scripts) {
			const UnityProject::AssetInfo &asset = *entry.asset;
			const UnityCSharpConverter::Result &converted = entry.converted;

			const String relative = _script_relative_path(asset.relative_path);
			String directory = relative.get_base_dir();
			if (directory == "." || directory == "/") {
				directory = String();
			}
			String output_dir = p_scripts_dir;
			String output_res_dir = "res://Scripts";
			if (!directory.is_empty()) {
				output_dir = output_dir.path_join(directory);
				output_res_dir += "/" + directory;
			}
			// Godot's C# integration requires the file basename to match the
			// primary class name, so rename when Unity's file name differs.
			const String file_name = converted.class_name.validate_filename() + ".cs";
			String output_path = output_dir.path_join(file_name);
			String output_res_path = output_res_dir + "/" + file_name;
			if (written_files.has(output_res_path.to_lower())) {
				// Preserve companion files (for example partial classes split
				// across files) instead of overwriting the first script.
				const String fallback_base = asset.absolute_path.get_file().get_basename().validate_filename();
				String fallback_name = fallback_base + ".cs";
				String fallback_path = output_dir.path_join(fallback_name);
				String fallback_res_path = output_res_dir + "/" + fallback_name;
				int suffix = 2;
				while (written_files.has(fallback_res_path.to_lower())) {
					fallback_name = fallback_base + "_" + itos(suffix++) + ".cs";
					fallback_path = output_dir.path_join(fallback_name);
					fallback_res_path = output_res_dir + "/" + fallback_name;
				}
				output_path = fallback_path;
				output_res_path = fallback_res_path;
				p_report->warning(vformat("Another C# script already generated '%s'; kept '%s' under its source file name.", file_name, fallback_name), asset.absolute_path);
			}
			written_files.insert(output_res_path.to_lower());

			if (ProjectImportUtils::write_text(output_path, converted.code) != OK) {
				p_report->warning("Could not write converted C# script.", asset.absolute_path);
				continue;
			}
			p_report->add_converted();
			for (const String &warning : converted.warnings) {
				p_report->warning(warning, asset.absolute_path);
			}

			UnityScriptInfo info;
			info.class_name = converted.class_name;
			info.base_type = converted.is_scriptable_object ? "Resource" : "Node";
			info.godot_base = converted.godot_base;
			info.res_path = output_res_path;
			info.absolute_path = output_path;
			info.source_path = asset.absolute_path;
			info.editor_script = false;
			r_csharp_scripts[entry.guid] = info;
		}
		return;
	}

	for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
		const UnityProject::AssetInfo &asset = entry.value;
		if (asset.absolute_path.get_extension().to_lower() != "cs") {
			continue;
		}
		Error err = OK;
		const String source = FileAccess::get_file_as_string(asset.absolute_path, &err);
		if (err != OK) {
			p_report->warning("Could not read C# script.", asset.absolute_path);
			continue;
		}
		UnityScriptConverter::Result converted = UnityScriptConverter::convert(source, asset.absolute_path.get_file().get_basename());
		const String file_name = vformat("%s_%s.gd", converted.class_name, entry.key.substr(0, MIN(8, entry.key.length())));
		const String script_path = p_scripts_dir.path_join(file_name);
		const String script_code = _finalize_script_code(converted, false, asset.absolute_path, script_path, p_report);
		if (ProjectImportUtils::write_text(script_path, script_code) == OK) {
			p_report->add_converted();
			for (const String &warning : converted.warnings) {
				p_report->warning(warning, asset.absolute_path);
			}
		} else {
			p_report->warning("Could not write converted script.", asset.absolute_path);
		}
	}
}

void _convert_shaders(Ref<UnityProject> p_project, const String &p_shaders_dir, Ref<ProjectImportReport> p_report) {
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();
	for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
		const UnityProject::AssetInfo &asset = entry.value;
		if (asset.absolute_path.get_extension().to_lower() != "shader") {
			continue;
		}
		String code;
		if (UnityMaterialBuilder::convert_shader(p_project, asset.absolute_path, code) != OK) {
			p_report->warning("ShaderLab conversion failed; the shader was skipped.", asset.absolute_path);
			continue;
		}
		const String file_name = vformat("%s_%s.gdshader", asset.absolute_path.get_file().get_basename(), entry.key.substr(0, MIN(8, entry.key.length())));
		if (ProjectImportUtils::write_text(p_shaders_dir.path_join(file_name), code) == OK) {
			p_report->add_converted();
		} else {
			p_report->warning("Could not write converted shader.", asset.absolute_path);
		}
	}
}

// Converts Unity animation clips into standalone `Animation` resources. Clips
// are self contained, so they are converted even when no scene references them
// yet; the report points out anything the clip animates that was not mapped.
void _convert_animations(Ref<UnityProject> p_project, const String &p_animations_dir, Ref<ProjectImportReport> p_report) {
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();
	for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
		const UnityProject::AssetInfo &asset = entry.value;
		if (asset.absolute_path.get_extension().to_lower() != "anim") {
			continue;
		}
		const UnityAnimationConverter::Result converted = UnityAnimationConverter::convert_clip(asset.absolute_path);
		for (const String &warning : converted.warnings) {
			p_report->warning(warning, asset.absolute_path);
		}
		if (converted.animation.is_null() || converted.track_count == 0) {
			continue;
		}
		const String file_name = vformat("%s_%s.tres", converted.name.validate_filename().to_lower(), entry.key.substr(0, MIN(8, entry.key.length())));
		if (ResourceSaver::save(converted.animation, p_animations_dir.path_join(file_name)) == OK) {
			p_report->add_converted();
		} else {
			p_report->warning("Could not write the converted animation clip.", asset.absolute_path);
		}
	}
}

Variant _convert_scriptable_value(const Variant &p_value) {
	switch (p_value.get_type()) {
		case Variant::DICTIONARY: {
			const Dictionary d = p_value;
			if (d.has("fileID") && d.has("guid")) {
				// External asset reference; resolved once the destination
				// project has imported its assets.
				return Variant();
			}
			if (d.has("r") && d.has("g") && d.has("b")) {
				return Color(d.get("r", 0.0), d.get("g", 0.0), d.get("b", 0.0), d.get("a", 1.0));
			}
			if (d.has("w")) {
				return Quaternion(d.get("x", 0.0), d.get("y", 0.0), d.get("z", 0.0), d.get("w", 0.0));
			}
			if (d.has("z")) {
				return Vector3(d.get("x", 0.0), d.get("y", 0.0), d.get("z", 0.0));
			}
			if (d.has("y")) {
				return Vector2(d.get("x", 0.0), d.get("y", 0.0));
			}
			if (d.has("fileID")) {
				return Variant();
			}
			Dictionary converted;
			const Array keys = d.keys();
			for (int i = 0; i < keys.size(); i++) {
				converted[keys[i]] = _convert_scriptable_value(d[keys[i]]);
			}
			return converted;
		}
		case Variant::ARRAY: {
			const Array array = p_value;
			Array converted;
			for (int i = 0; i < array.size(); i++) {
				converted.push_back(_convert_scriptable_value(array[i]));
			}
			return converted;
		}
		default:
			return p_value;
	}
}

// Converts a ScriptableObject `.asset` when C# is the script target: the
// serialized values are stored as `unity_fields` metadata and the resource is
// attached to a lightweight CSharpScript proxy pointing at the converted script.
bool _convert_scriptable_object_csharp(Ref<UnityProject> p_project, const String &p_asset_path, const String &p_guid, const String &p_scripts_dir, const String &p_scripts_res_dir, const String &p_resources_dir, HashMap<String, UnityScriptInfo> &r_scripts, Ref<ProjectImportReport> p_report, String *r_output_path = nullptr) {
	Vector<UnityYamlDocument> documents;
	if (p_project->load_documents(p_asset_path, documents) != OK) {
		return false;
	}
	const UnityYamlDocument *object_doc = nullptr;
	for (const UnityYamlDocument &document : documents) {
		if (document.class_id == 114) {
			object_doc = &document;
			break;
		}
	}
	if (!object_doc) {
		return false;
	}
	const Dictionary body = object_doc->body;
	const String script_guid = UnityYaml::ref_guid(body.get("m_Script", Variant()));
	if (script_guid.is_empty()) {
		p_report->warning("ScriptableObject has no script reference; the asset was skipped.", p_asset_path);
		return false;
	}

	const UnityScriptInfo *info = r_scripts.getptr(script_guid);
	if (!info) {
		// Single-file conversion does not run the project-wide script pass, so
		// convert the backing script on demand when it belongs to a scanned
		// Unity project.
		const UnityProject::AssetInfo script_asset = p_project->get_asset(script_guid);
		if (script_asset.absolute_path.get_extension().to_lower() != "cs") {
			p_report->warning("ScriptableObject has no convertible C# script; the asset was skipped.", p_asset_path);
			return false;
		}
		if (UnityCSharpConverter::is_editor_path(script_asset.relative_path)) {
			p_report->warning("ScriptableObject is backed by an editor-only C# script; the asset was skipped.", script_asset.absolute_path);
			return false;
		}
		Error read_error = OK;
		const String source = FileAccess::get_file_as_string(script_asset.absolute_path, &read_error);
		if (read_error != OK) {
			p_report->warning("Could not read the C# script backing a ScriptableObject.", script_asset.absolute_path);
			return false;
		}
		const UnityCSharpConverter::Result converted = UnityCSharpConverter::convert(source, script_asset.absolute_path.get_file().get_basename());
		if (!converted.success || converted.editor_script || converted.skipped || converted.class_name.is_empty() || !converted.is_scriptable_object) {
			p_report->warning("The C# script backing a ScriptableObject could not be converted; the asset was skipped.", script_asset.absolute_path);
			return false;
		}
		ProjectImportUtils::ensure_dir(p_scripts_dir);
		const String file_name = converted.class_name.validate_filename() + ".cs";
		const String script_path = p_scripts_dir.path_join(file_name);
		if (ProjectImportUtils::write_text(script_path, converted.code) != OK) {
			p_report->warning("Could not write the converted C# ScriptableObject script.", script_asset.absolute_path);
			return false;
		}
		UnityScriptInfo built;
		built.class_name = converted.class_name;
		built.base_type = "Resource";
		built.godot_base = converted.godot_base;
		built.res_path = p_scripts_res_dir.path_join(file_name);
		built.absolute_path = script_path;
		built.source_path = script_asset.absolute_path;
		built.editor_script = false;
		r_scripts[script_guid] = built;
		info = r_scripts.getptr(script_guid);
	}
	if (!info || info->class_name.is_empty() || info->editor_script || info->res_path.is_empty()) {
		p_report->warning("ScriptableObject script is unavailable; the asset was skipped.", p_asset_path);
		return false;
	}
	if (info->base_type != "Resource") {
		p_report->warning("ScriptableObject class does not derive from ScriptableObject; the asset was skipped.", p_asset_path);
		return false;
	}

	Ref<UnityCSharpScriptProxy> proxy;
	proxy.instantiate();
	proxy->configure(info->class_name, "Resource");
	proxy->set_path(info->res_path);

	Ref<Resource> resource;
	resource.instantiate();
	resource->set_script(proxy);

	Dictionary fields;
	const Array keys = body.keys();
	for (int i = 0; i < keys.size(); i++) {
		const String key = keys[i];
		if (key.is_empty() || key.begins_with("m_") || key == "serializedVersion") {
			continue;
		}
		fields[key] = _convert_scriptable_value(body[key]);
	}
	if (!fields.is_empty()) {
		resource->set_meta("unity_fields", fields);
	}

	const String resource_name = vformat("%s_%s.tres", String(body.get("m_Name", p_asset_path.get_file().get_basename())).validate_filename().to_lower(), p_guid.substr(0, MIN(8, p_guid.length())));
	const String output_path = p_resources_dir.path_join(resource_name);
	if (ResourceSaver::save(resource, output_path) == OK) {
		p_report->add_converted();
		if (r_output_path) {
			*r_output_path = output_path;
		}
		return true;
	}
	p_report->warning("Could not write the converted ScriptableObject.", p_asset_path);
	return false;
}

#ifdef MODULE_GDSCRIPT_ENABLED
// Unity ScriptableObjects are a C# class plus serialized field values. The
// script pass always maps ScriptableObject subclasses to `Resource`, so the
// asset itself only needs to become a `.tres` that carries those values.
bool _convert_scriptable_object_file(Ref<UnityProject> p_project, const String &p_asset_path, const String &p_guid, const String &p_scripts_dir, const String &p_scripts_res_dir, const String &p_resources_dir, Ref<ProjectImportReport> p_report, String *r_output_path = nullptr) {
	Vector<UnityYamlDocument> documents;
	if (p_project->load_documents(p_asset_path, documents) != OK) {
		return false;
	}
	const UnityYamlDocument *object_doc = nullptr;
	for (const UnityYamlDocument &document : documents) {
		if (document.class_id == 114) {
			object_doc = &document;
			break;
		}
	}
	if (!object_doc) {
		return false;
	}
	const String script_guid = UnityYaml::ref_guid(object_doc->body.get("m_Script", Variant()));
	const UnityProject::AssetInfo script_asset = script_guid.is_empty() ? UnityProject::AssetInfo() : p_project->get_asset(script_guid);
	if (script_asset.absolute_path.get_extension().to_lower() != "cs") {
		p_report->warning("ScriptableObject has no convertible C# script; the asset was skipped.", p_asset_path);
		return false;
	}
	Error read_error = OK;
	const String source = FileAccess::get_file_as_string(script_asset.absolute_path, &read_error);
	if (read_error != OK) {
		p_report->warning("Could not read the C# script backing a ScriptableObject.", script_asset.absolute_path);
		return false;
	}
	UnityScriptConverter::Result converted = UnityScriptConverter::convert(source, script_asset.absolute_path.get_file().get_basename());
	const String file_name = vformat("%s_%s.gd", converted.class_name, script_guid.substr(0, MIN(8, script_guid.length())));
	const String script_path = p_scripts_dir.path_join(file_name);
	const String script_code = _finalize_script_code(converted, false, script_asset.absolute_path, script_path, p_report);
	if (!FileAccess::exists(script_path)) {
		(void)ProjectImportUtils::write_text(script_path, script_code);
	}
	const String script_res_path = p_scripts_res_dir.path_join(file_name);
	Ref<GDScript> script;
	if (ResourceCache::has(script_res_path)) {
		script = ResourceCache::get_ref(script_res_path);
	} else {
		script.instantiate();
		script->set_path(script_res_path);
		script->set_source_code(script_code);
		if (script->reload(true) != OK) {
			p_report->warning(vformat("ScriptableObject script '%s' did not compile; the asset was skipped.", script_res_path), p_asset_path);
			return false;
		}
	}
	if (script.is_null()) {
		return false;
	}
	Ref<Resource> resource;
	resource.instantiate();
	resource->set_script(script);

	HashMap<String, int> property_types;
	List<PropertyInfo> properties;
	script->get_script_property_list(&properties);
	for (const PropertyInfo &info : properties) {
		property_types[String(info.name)] = info.type;
	}

	const Dictionary body = object_doc->body;
	const Array keys = body.keys();
	for (int i = 0; i < keys.size(); i++) {
		const String key = keys[i];
		// Unity metadata fields (`m_ObjectHideFlags`, `m_Script`, ...) are
		// engine bookkeeping, not authored data.
		if (key.is_empty() || key.begins_with("m_")) {
			continue;
		}
		Variant value = body[key];
		if (property_types.has(key)) {
			const int type = property_types[key];
			if (type == Variant::BOOL && value.get_type() == Variant::INT) {
				value = (int)value != 0;
			} else if (type == Variant::FLOAT && value.get_type() == Variant::INT) {
				value = double((int)value);
			} else if (type == Variant::INT && value.get_type() == Variant::FLOAT) {
				value = int64_t((double)value);
			}
		}
		resource->set(key, value);
	}

	const String resource_name = vformat("%s_%s.tres", String(object_doc->body.get("m_Name", p_asset_path.get_file().get_basename())).validate_filename().to_lower(), p_guid.substr(0, MIN(8, p_guid.length())));
	const String output_path = p_resources_dir.path_join(resource_name);
	if (ResourceSaver::save(resource, output_path) == OK) {
		p_report->add_converted();
		if (r_output_path) {
			*r_output_path = output_path;
		}
		return true;
	}
	p_report->warning("Could not write the converted ScriptableObject.", p_asset_path);
	return false;
}
#endif // MODULE_GDSCRIPT_ENABLED

void _convert_scriptable_objects(Ref<UnityProject> p_project, UnityScriptTarget p_target, const String &p_scripts_dir, const String &p_scripts_res_dir, const String &p_resources_dir, HashMap<String, UnityScriptInfo> &r_csharp_scripts, Ref<ProjectImportReport> p_report) {
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();
	for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
		const UnityProject::AssetInfo &asset = entry.value;
		if (asset.absolute_path.get_extension().to_lower() != "asset") {
			continue;
		}
		if (p_target == UnityScriptTarget::CSHARP) {
			_convert_scriptable_object_csharp(p_project, asset.absolute_path, entry.key, p_scripts_dir, p_scripts_res_dir, p_resources_dir, r_csharp_scripts, p_report);
		} else {
#ifdef MODULE_GDSCRIPT_ENABLED
			_convert_scriptable_object_file(p_project, asset.absolute_path, entry.key, p_scripts_dir, p_scripts_res_dir, p_resources_dir, p_report);
#endif
		}
	}
}

bool _load_yaml_document_body(const String &p_path, const String &p_type, Dictionary &r_body) {
	if (!FileAccess::exists(p_path)) {
		return false;
	}
	Vector<UnityYamlDocument> documents;
	if (UnityYaml::parse_file(p_path, documents) != OK) {
		return false;
	}
	for (const UnityYamlDocument &document : documents) {
		if (document.type_name == p_type) {
			r_body = document.body;
			return true;
		}
	}
	if (!documents.is_empty() && p_type.is_empty()) {
		r_body = documents[0].body;
		return true;
	}
	// Some custom settings assets use a different top-level type name; fall
	// back to the first document with a body.
	if (!documents.is_empty() && !documents[0].body.is_empty()) {
		r_body = documents[0].body;
		return true;
	}
	return false;
}

String _encode_config_key(const String &p_name) {
	bool simple = !p_name.is_empty();
	for (int i = 0; i < p_name.length() && simple; i++) {
		const char32_t c = p_name[i];
		simple = (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-' || c == '.';
	}
	if (simple) {
		return p_name;
	}
	return "\"" + p_name.c_escape() + "\"";
}

String _quoted_config_string(const String &p_value) {
	return "\"" + p_value.replace("\\", "\\\\").replace("\"", "\\\"") + "\"";
}

String _as_text(const Variant &p_value) {
	if (p_value.get_type() == Variant::NIL) {
		return String();
	}
	if (p_value.get_type() == Variant::STRING) {
		return String(p_value);
	}
	return String(p_value);
}

// Translates a Unity key/button token (from InputManager.asset) into a Redot
// `Key`. Returns Key::NONE for tokens that have no keyboard equivalent.
Key _unity_key_from_name(const String &p_name) {
	const String name = p_name.strip_edges().to_lower();
	if (name.length() == 1) {
		const char32_t c = name[0];
		if (c >= 'a' && c <= 'z') {
			return Key(int(Key::A) + (c - 'a'));
		}
		if (c >= '0' && c <= '9') {
			return Key(int(Key::KEY_0) + (c - '0'));
		}
	}
	if (name == "space") {
		return Key::SPACE;
	}
	if (name == "return" || name == "enter") {
		return Key::ENTER;
	}
	if (name == "escape") {
		return Key::ESCAPE;
	}
	if (name == "tab") {
		return Key::TAB;
	}
	if (name == "backspace") {
		return Key::BACKSPACE;
	}
	if (name == "delete") {
		return Key::KEY_DELETE;
	}
	if (name == "insert") {
		return Key::INSERT;
	}
	if (name == "home") {
		return Key::HOME;
	}
	if (name == "end") {
		return Key::END;
	}
	if (name == "page up") {
		return Key::PAGEUP;
	}
	if (name == "page down") {
		return Key::PAGEDOWN;
	}
	if (name == "up" || name == "up arrow") {
		return Key::UP;
	}
	if (name == "down" || name == "down arrow") {
		return Key::DOWN;
	}
	if (name == "left" || name == "left arrow") {
		return Key::LEFT;
	}
	if (name == "right" || name == "right arrow") {
		return Key::RIGHT;
	}
	if (name == "left shift" || name == "right shift" || name == "shift") {
		return Key::SHIFT;
	}
	if (name == "left ctrl" || name == "right ctrl" || name == "left control" || name == "right control" || name == "ctrl" || name == "control") {
		return Key::CTRL;
	}
	if (name == "left alt" || name == "right alt" || name == "alt") {
		return Key::ALT;
	}
	if (name == "left command" || name == "right command" || name == "command" || name == "meta") {
		return Key::META;
	}
	if (name == "caps lock") {
		return Key::CAPSLOCK;
	}
	if (name == "num lock") {
		return Key::NUMLOCK;
	}
	if (name == "scroll lock") {
		return Key::SCROLLLOCK;
	}
	if (name == "print screen" || name == "print") {
		return Key::PRINT;
	}
	if (name == "pause") {
		return Key::PAUSE;
	}
	if (name == "." || name == "period") {
		return Key::PERIOD;
	}
	if (name == "," || name == "comma") {
		return Key::COMMA;
	}
	if (name == "-" || name == "minus") {
		return Key::MINUS;
	}
	if (name == "=" || name == "equals") {
		return Key::EQUAL;
	}
	if (name == "/" || name == "slash") {
		return Key::SLASH;
	}
	if (name == "\\" || name == "backslash") {
		return Key::BACKSLASH;
	}
	if (name == ";" || name == "semicolon") {
		return Key::SEMICOLON;
	}
	if (name == "'" || name == "quote") {
		return Key::APOSTROPHE;
	}
	if (name == "[" || name == "left bracket") {
		return Key::BRACKETLEFT;
	}
	if (name == "]" || name == "right bracket") {
		return Key::BRACKETRIGHT;
	}
	if (name == "`" || name == "back quote" || name == "backquote") {
		return Key::QUOTELEFT;
	}
	if (name == "keypad enter" || name == "keypad enter key") {
		return Key::KP_ENTER;
	}
	if (name == "keypad plus" || name == "keypad add") {
		return Key::KP_ADD;
	}
	if (name == "keypad minus" || name == "keypad subtract") {
		return Key::KP_SUBTRACT;
	}
	if (name == "keypad multiply" || name == "keypad *") {
		return Key::KP_MULTIPLY;
	}
	if (name == "keypad divide" || name == "keypad /") {
		return Key::KP_DIVIDE;
	}
	if (name == "keypad period" || name == "keypad .") {
		return Key::KP_PERIOD;
	}
	for (int digit = 0; digit <= 9; digit++) {
		if (name == vformat("keypad %d", digit) || name == vformat("keypad [%d]", digit)) {
			return Key(int(Key::KP_0) + digit);
		}
	}
	for (int f = 1; f <= 24; f++) {
		if (name == vformat("f%d", f)) {
			return Key(int(Key::F1) + (f - 1));
		}
	}
	return Key::NONE;
}

struct ProjectConfigBuilder {
	String application;
	String autoload;
	String display;
	String dotnet;
	String input;
	String layers;
	String physics;
	String rendering;

	String to_text() const {
		String text;
		text += "; Engine configuration file.\n";
		text += "; Generated by the Redot Unity importer.\n";
		text += vformat("config_version=%d\n\n", ProjectSettings::CONFIG_VERSION);
		text += application;
		if (!autoload.is_empty()) {
			text += "\n[autoload]\n\n" + autoload;
		}
		if (!display.is_empty()) {
			text += "\n[display]\n\n" + display;
		}
		if (!dotnet.is_empty()) {
			text += "\n[dotnet]\n\n" + dotnet;
		}
		if (!input.is_empty()) {
			text += "\n[input]\n\n" + input;
		}
		if (!layers.is_empty()) {
			text += "\n[layer_names]\n\n" + layers;
		}
		if (!physics.is_empty()) {
			text += "\n[physics]\n\n" + physics;
		}
		if (!rendering.is_empty()) {
			text += "\n[rendering]\n\n" + rendering;
		}
		return text;
	}
};

void _append_input_section(const String &p_settings_dir, ProjectConfigBuilder &r_config, Ref<ProjectImportReport> p_report) {
	Dictionary body;
	if (!_load_yaml_document_body(p_settings_dir.path_join("InputManager.asset"), "InputManager", body)) {
		return;
	}
	const Variant axes_value = body.get("m_Axes", Variant());
	if (axes_value.get_type() != Variant::ARRAY) {
		return;
	}
	const Array axes = axes_value;
	HashMap<String, Array> action_events;
	HashMap<String, double> action_deadzones;
	HashMap<String, HashSet<String>> seen_events;
	int skipped_motion_axes = 0;
	int skipped_buttons = 0;
	for (int i = 0; i < axes.size(); i++) {
		if (axes[i].get_type() != Variant::DICTIONARY) {
			continue;
		}
		const Dictionary axis = axes[i];
		const String action = _as_text(axis.get("m_Name", Variant())).strip_edges();
		if (action.is_empty()) {
			continue;
		}
		const int axis_type = (int)UnityYaml::get_int(axis, "type", 0);
		if (axis_type != 0) {
			// Mouse movement (1) and joystick axes (2) have no direct
			// button-based action equivalent.
			skipped_motion_axes++;
			continue;
		}
		const double dead = UnityYaml::get_number(axis, "dead", 0.001);
		const double deadzone = CLAMP(dead < 0.05 ? 0.2 : dead, 0.05, 1.0);
		if (!action_deadzones.has(action)) {
			action_deadzones[action] = deadzone;
		}

		auto add_event = [&](const Variant &p_event) {
			const String class_name = p_event.get_type() == Variant::OBJECT ? String(Object::cast_to<Object>(p_event)->get_class()) : String();
			String serialized_event;
			VariantWriter::write_to_string(p_event, serialized_event, nullptr, nullptr, true, true);
			const String signature = class_name + ":" + serialized_event;
			if (seen_events.has(action) && seen_events[action].has(signature)) {
				return;
			}
			seen_events[action].insert(signature);
			if (!action_events.has(action)) {
				Array events;
				action_events[action] = events;
			}
			Array &events = action_events[action];
			events.push_back(p_event);
		};

		for (const char *field : { "positiveButton", "negativeButton", "altPositiveButton", "altNegativeButton" }) {
			const String button = _as_text(axis.get(field, Variant())).strip_edges();
			if (button.is_empty()) {
				continue;
			}
			const String lower = button.to_lower();
			if (lower.begins_with("mouse ")) {
				const int mouse_index = lower.substr(6).to_int();
				MouseButton mouse_button = MouseButton::NONE;
				switch (mouse_index) {
					case 0:
						mouse_button = MouseButton::LEFT;
						break;
					case 1:
						mouse_button = MouseButton::RIGHT;
						break;
					case 2:
						mouse_button = MouseButton::MIDDLE;
						break;
					case 3:
						mouse_button = MouseButton::MB_XBUTTON1;
						break;
					case 4:
						mouse_button = MouseButton::MB_XBUTTON2;
						break;
					default:
						break;
				}
				if (mouse_button != MouseButton::NONE) {
					Ref<InputEventMouseButton> event;
					event.instantiate();
					event->set_device(-1);
					event->set_button_index(mouse_button);
					add_event(event);
				} else {
					skipped_buttons++;
				}
				continue;
			}
			if (lower.begins_with("joystick button ")) {
				static const int unity_to_redot[] = {
					(int)JoyButton::A, (int)JoyButton::B, (int)JoyButton::X, (int)JoyButton::Y,
					(int)JoyButton::LEFT_SHOULDER, (int)JoyButton::RIGHT_SHOULDER,
					(int)JoyButton::BACK, (int)JoyButton::START,
					(int)JoyButton::LEFT_STICK, (int)JoyButton::RIGHT_STICK
				};
				const int index = lower.substr(16).to_int();
				if (index >= 0 && index < (int)(sizeof(unity_to_redot) / sizeof(unity_to_redot[0]))) {
					Ref<InputEventJoypadButton> event;
					event.instantiate();
					event->set_device(-1);
					event->set_button_index((JoyButton)unity_to_redot[index]);
					add_event(event);
				} else {
					skipped_buttons++;
				}
				continue;
			}
			const Key key = _unity_key_from_name(button);
			if (key == Key::NONE) {
				skipped_buttons++;
				continue;
			}
			Ref<InputEventKey> event;
			event.instantiate();
			event->set_device(-1);
			event->set_physical_keycode(key);
			add_event(event);
		}
	}

	if (action_events.is_empty()) {
		if (skipped_motion_axes > 0 || skipped_buttons > 0) {
			p_report->info("Unity input axes could not be mapped to Redot actions.");
		}
		return;
	}

	Vector<String> action_names;
	for (const KeyValue<String, Array> &entry : action_events) {
		action_names.push_back(entry.key);
	}
	action_names.sort();

	for (const String &action : action_names) {
		Dictionary action_dict;
		action_dict["deadzone"] = action_deadzones.has(action) ? action_deadzones[action] : 0.5;
		action_dict["events"] = action_events[action];
		String serialized;
		Error err = VariantWriter::write_to_string(action_dict, serialized, nullptr, nullptr, true, true);
		if (err != OK) {
			continue;
		}
		r_config.input += _encode_config_key(action) + "=" + serialized + "\n";
	}

	p_report->info(vformat("Translated %d Unity input actions to Redot's InputMap.", action_names.size()));
	if (skipped_motion_axes > 0) {
		p_report->warning(vformat("%d Unity mouse/joystick movement axes were skipped; bind them in Redot's Input Map manually.", skipped_motion_axes));
	}
	if (skipped_buttons > 0) {
		p_report->warning(vformat("%d Unity input buttons did not map to a Redot key and were skipped.", skipped_buttons));
	}
}

void _append_layer_section(const String &p_settings_dir, ProjectConfigBuilder &r_config, Ref<ProjectImportReport> p_report) {
	Dictionary body;
	if (!_load_yaml_document_body(p_settings_dir.path_join("TagManager.asset"), "TagManager", body)) {
		return;
	}
	String layers_text;
	int layer_count = 0;

	const Variant layers_value = body.get("layers", Variant());
	if (layers_value.get_type() == Variant::ARRAY) {
		const Array layers = layers_value;
		for (int i = 0; i < layers.size() && i < 32; i++) {
			const String name = _as_text(layers[i]).strip_edges();
			if (name.is_empty() || name.begins_with("User Layer ") || name == "Default") {
				continue;
			}
			layers_text += vformat("3d_render/layer_%d=%s\n", i + 1, _quoted_config_string(name));
			layers_text += vformat("3d_physics/layer_%d=%s\n", i + 1, _quoted_config_string(name));
			layer_count++;
		}
	}

	const Variant sorting_value = body.get("m_SortingLayers", Variant());
	if (sorting_value.get_type() == Variant::ARRAY) {
		const Array sorting_layers = sorting_value;
		int sort_index = 0;
		for (int i = 0; i < sorting_layers.size() && sort_index < 20; i++) {
			if (sorting_layers[i].get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Dictionary layer = sorting_layers[i];
			const String name = _as_text(layer.get("name", Variant())).strip_edges();
			if (name.is_empty() || name == "Default") {
				continue;
			}
			layers_text += vformat("2d_render/layer_%d=%s\n", sort_index + 1, _quoted_config_string(name));
			sort_index++;
		}
	}

	if (layers_text.is_empty()) {
		return;
	}
	r_config.layers += layers_text;
	p_report->info(vformat("Translated %d Unity named layers to Redot layer names.", layer_count));
}

void _append_settings_file_sections(const String &p_settings_dir, ProjectConfigBuilder &r_config, Ref<ProjectImportReport> p_report) {
	// Physics gravity (DynamicsManager.asset).
	Dictionary dynamics;
	if (_load_yaml_document_body(p_settings_dir.path_join("DynamicsManager.asset"), "DynamicsManager", dynamics)) {
		const Vector3 gravity = UnityYaml::get_vector3(dynamics, "m_Gravity", Vector3(0, -9.81f, 0));
		const double magnitude = gravity.length();
		if (magnitude > 0.0001) {
			r_config.physics += vformat("3d/default_gravity=%.4f\n", magnitude);
			const Vector3 direction = gravity / magnitude;
			r_config.physics += vformat("3d/default_gravity_vector=Vector3(%s, %s, %s)\n", rtos(direction.x), rtos(direction.y), rtos(direction.z));
			p_report->info("Translated Unity physics gravity into Redot project settings.");
		}
	}

	// Fixed timestep (TimeManager.asset).
	Dictionary time_manager;
	if (_load_yaml_document_body(p_settings_dir.path_join("TimeManager.asset"), "TimeManager", time_manager)) {
		const double fixed_timestep = UnityYaml::get_number(time_manager, "Fixed Timestep", 0.0);
		if (fixed_timestep > 0.0001) {
			const int ticks = CLAMP((int)Math::round(1.0 / fixed_timestep), 1, 1000);
			r_config.physics += vformat("common/physics_ticks_per_second=%d\n", ticks);
			const double max_timestep = UnityYaml::get_number(time_manager, "Maximum Allowed Timestep", 0.0);
			if (max_timestep > 0.0) {
				const int steps = CLAMP((int)Math::round(max_timestep / fixed_timestep), 1, 120);
				r_config.physics += vformat("common/max_physics_steps_per_frame=%d\n", steps);
			}
		}
	}

	// Quality settings (QualitySettings.asset): vsync and MSAA of the active level.
	Dictionary quality;
	if (_load_yaml_document_body(p_settings_dir.path_join("QualitySettings.asset"), "QualitySettings", quality)) {
		const Variant levels_value = quality.get("m_QualitySettings", Variant());
		if (levels_value.get_type() == Variant::ARRAY) {
			const Array levels = levels_value;
			int current = (int)UnityYaml::get_int(quality, "m_CurrentQuality", 0);
			if (current < 0 || current >= levels.size()) {
				current = 0;
			}
			if (current < levels.size() && levels[current].get_type() == Variant::DICTIONARY) {
				const Dictionary active = levels[current];
				const int vsync = (int)UnityYaml::get_int(active, "vSyncCount", -1);
				if (vsync >= 0) {
					r_config.display += vformat("window/vsync/vsync_mode=%d\n", vsync > 0 ? 1 : 0);
				}
				const int msaa = (int)UnityYaml::get_int(active, "antiAliasing", 0);
				if (msaa > 0) {
					int redot_msaa = 0;
					if (msaa >= 8) {
						redot_msaa = 3;
					} else if (msaa >= 4) {
						redot_msaa = 2;
					} else if (msaa >= 2) {
						redot_msaa = 1;
					}
					if (redot_msaa > 0) {
						r_config.rendering += vformat("anti_aliasing/quality/msaa_3d=%d\n", redot_msaa);
					}
				}
			}
		}
	}

	// Custom render pipelines (URP/HDRP) cannot be converted automatically.
	Dictionary graphics;
	if (_load_yaml_document_body(p_settings_dir.path_join("GraphicsSettings.asset"), "GraphicsSettings", graphics)) {
		const Variant pipeline = graphics.get("m_CustomRenderPipeline", Variant());
		if (pipeline.get_type() == Variant::DICTIONARY) {
			const Dictionary pipeline_dict = pipeline;
			if ((int64_t)pipeline_dict.get("fileID", 0) != 0) {
				p_report->warning("The project uses a Scriptable Render Pipeline (URP/HDRP). Materials are converted as StandardMaterial3D approximations.", "ProjectSettings/GraphicsSettings.asset");
			}
		}
	}
}

String _project_file_text(Ref<UnityProject> p_project, const String &p_main_scene, UnityScriptTarget p_script_target, Ref<ProjectImportReport> p_report, const String &p_name_override = String()) {
	const String settings_dir = p_project->get_root().path_join("ProjectSettings");

	String project_name = p_name_override.is_empty() ? p_project->get_project_name() : p_name_override;
	String version;
	int viewport_width = 0;
	int viewport_height = 0;
	int window_mode = -1;
	int color_space = -1;
	Dictionary player_settings;
	if (_load_yaml_document_body(settings_dir.path_join("ProjectSettings.asset"), "PlayerSettings", player_settings)) {
		const String product_name = _as_text(player_settings.get("productName", Variant())).strip_edges();
		if (p_name_override.is_empty() && !product_name.is_empty()) {
			project_name = product_name;
		}
		version = _as_text(player_settings.get("bundleVersion", Variant())).strip_edges();
		viewport_width = (int)UnityYaml::get_int(player_settings, "defaultScreenWidth", 0);
		viewport_height = (int)UnityYaml::get_int(player_settings, "defaultScreenHeight", 0);
		const int fullscreen_mode = (int)UnityYaml::get_int(player_settings, "fullscreenMode", -1);
		switch (fullscreen_mode) {
			case 0:
				window_mode = 4;
				break; // Exclusive fullscreen.
			case 1:
				window_mode = 3;
				break; // Borderless fullscreen.
			case 2:
				window_mode = 2;
				break; // Maximized window.
			case 3:
				window_mode = 0;
				break; // Windowed.
			default:
				break;
		}
		color_space = (int)UnityYaml::get_int(player_settings, "m_ActiveColorSpace", -1);
	}

	ProjectConfigBuilder builder;
	builder.application += "[application]\n\n";
	builder.application += vformat("config/name=%s\n", _quoted_config_string(project_name));
	if (!version.is_empty()) {
		builder.application += vformat("config/version=%s\n", _quoted_config_string(version));
	}
	builder.application += vformat("config/features=PackedStringArray(\"%d.%d\", \"Forward Plus\")\n", VERSION_MAJOR, VERSION_MINOR);
	if (!p_main_scene.is_empty()) {
		builder.application += vformat("run/main_scene=\"%s\"\n", p_main_scene);
	}
	builder.rendering += "renderer/rendering_method=\"forward_plus\"\n";
	if (p_script_target == UnityScriptTarget::CSHARP) {
		builder.autoload += vformat("UnityEngineAutoLoad=\"*%s\"\n", UnityCompat::autoload_script_path());
		builder.dotnet += vformat("project/assembly_name=%s\n", _quoted_config_string(UnityCompat::make_assembly_name(project_name)));
	}

	if (viewport_width > 0 && viewport_height > 0) {
		builder.display += vformat("window/size/viewport_width=%d\n", viewport_width);
		builder.display += vformat("window/size/viewport_height=%d\n", viewport_height);
		p_report->info(vformat("Translated Unity player resolution %dx%d into Redot display settings.", viewport_width, viewport_height));
	}
	if (window_mode >= 0) {
		builder.display += vformat("window/size/mode=%d\n", window_mode);
	}

	if (color_space == 0) {
		p_report->info("Unity project uses Gamma color space; Redot renders in linear space, so lighting may look slightly different.");
	}

	_append_settings_file_sections(settings_dir, builder, p_report);
	_append_layer_section(settings_dir, builder, p_report);
	_append_input_section(settings_dir, builder, p_report);
	return builder.to_text();
}

String _unhandled_extension_name(const String &p_extension) {
	if (p_extension == "asset") {
		return "ScriptableObjects / scene-baked assets";
	}
	if (p_extension == "anim") {
		return "animation clips";
	}
	if (p_extension == "controller" || p_extension == "overridecontroller") {
		return "animation controllers";
	}
	if (p_extension == "shadergraph" || p_extension == "shadersubgraph") {
		return "Shader Graph assets";
	}
	if (p_extension == "physicmaterial" || p_extension == "physicsmaterial2d") {
		return "physics materials";
	}
	if (p_extension == "guiskin" || p_extension == "fontsettings") {
		return "legacy GUI skins / font settings";
	}
	if (p_extension == "mixer" || p_extension == "playable" || p_extension == "signal") {
		return "audio mixers / timelines";
	}
	if (p_extension == "terrainlayer" || p_extension == "brush") {
		return "terrain data";
	}
	if (p_extension == "cubemap" || p_extension == "rendertexture" || p_extension == "flare") {
		return "render resources";
	}
	if (p_extension == "js") {
		return "UnityScript / JavaScript sources";
	}
	return "runtime-only assets";
}

// Summarizes source formats this converter intentionally leaves untouched so
// the report explains what still needs manual attention instead of silently
// dropping data.
void _report_unhandled_assets(Ref<UnityProject> p_project, const String &p_source_dir, UnityScriptTarget p_script_target, Ref<ProjectImportReport> p_report) {
	HashMap<String, int> counts;
	int csharp_sources = 0;
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();
	for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
		const UnityProject::AssetInfo &asset = entry.value;
		if (asset.is_folder || asset.absolute_path.is_empty()) {
			continue;
		}
		const String extension = asset.absolute_path.get_extension().to_lower();
		if (extension == "cs") {
			csharp_sources++;
		}
		if (!_is_unity_only(extension) || _is_converted_extension(extension)) {
			continue;
		}
		counts[extension] = counts.has(extension) ? counts[extension] + 1 : 1;
	}

	if (csharp_sources > 0) {
		if (p_script_target == UnityScriptTarget::CSHARP) {
			p_report->info(vformat("%d C# source files were processed; converted scripts live under Scripts/ and build against the bundled UnityEngine compatibility layer.", csharp_sources));
		} else {
			p_report->info(vformat("%d C# source files were converted to GDScript under Scripts/.", csharp_sources));
		}
	}

	// Unity packages are declared in Packages/manifest.json and fetched on
	// demand from the Unity registry, so they are never present as plain files.
	const String manifest = p_source_dir.path_join("Packages").path_join("manifest.json");
	if (FileAccess::exists(manifest)) {
		p_report->info("Unity packages were detected in Packages/manifest.json; re-add the equivalents through Redot's asset library or .NET package manager.");
	}

	if (counts.is_empty()) {
		return;
	}
	Vector<String> parts;
	for (const KeyValue<String, int> &entry : counts) {
		parts.push_back(vformat("%d %s (`.%s`)", entry.value, _unhandled_extension_name(entry.key), entry.key));
	}
	parts.sort();
	p_report->info("Kept for manual conversion: " + String(", ").join(parts) + ".");
}

} // namespace

bool UnityImporter::can_import(const String &p_source_dir) const {
	String engine;
	return ProjectSettings::detect_foreign_project(p_source_dir, &engine) && engine == "unity";
}

Dictionary UnityImporter::get_project_info(const String &p_source_dir) const {
	Dictionary info = EngineImporter::get_project_info(p_source_dir);
	Ref<UnityProject> project;
	project.instantiate();
	if (project->scan(p_source_dir) == OK) {
		info["name"] = project->get_project_name();
		info["version"] = project->get_unity_version();
		info["scene_count"] = project->get_scenes().size();
		info["prefab_count"] = project->get_prefabs().size();
		info["asset_count"] = project->get_assets().size();
		info["serialization"] = project->get_serialization_mode();
	}
	return info;
}

Dictionary UnityImporter::import_project(const String &p_source_dir, const String &p_target_dir, const Dictionary &p_options) {
	Ref<ProjectImportReport> report;
	report.instantiate();
	report->set_engine("unity");
	report->set_source_path(p_source_dir);
	report->set_target_path(p_target_dir);

	Ref<UnityProject> project;
	project.instantiate();
	if (project->scan(p_source_dir) != OK) {
		report->error("The Unity project could not be scanned.", p_source_dir);
		return report->to_dictionary();
	}

	if (p_target_dir == p_source_dir || p_target_dir.begins_with(p_source_dir + "/")) {
		report->error("The destination must be outside the Unity project folder.", p_target_dir);
		return report->to_dictionary();
	}
	if (ProjectImportUtils::ensure_dir(p_target_dir) != OK) {
		report->error("The destination folder could not be created.", p_target_dir);
		return report->to_dictionary();
	}

	const String scripts_dir = p_target_dir.path_join("Scripts");
	const String shaders_dir = p_target_dir.path_join("Shaders");
	const String scenes_dir = p_target_dir.path_join("Scenes");
	const String prefabs_dir = p_target_dir.path_join("Prefabs");
	const String animations_dir = p_target_dir.path_join("Animations");
	const String resources_dir = p_target_dir.path_join("Resources");
	ProjectImportUtils::ensure_dir(scripts_dir);
	ProjectImportUtils::ensure_dir(shaders_dir);
	ProjectImportUtils::ensure_dir(scenes_dir);
	ProjectImportUtils::ensure_dir(prefabs_dir);
	ProjectImportUtils::ensure_dir(animations_dir);
	ProjectImportUtils::ensure_dir(resources_dir);

	report->info(vformat("Unity %s project with %d scenes and %d prefabs.", project->get_unity_version(), project->get_scenes().size(), project->get_prefabs().size()));

	const UnityScriptTarget script_target = _script_target_from_options(p_options, report);
	HashMap<String, UnityScriptInfo> csharp_scripts;

	_copy_assets(project, p_target_dir, report);
	_convert_scripts(project, scripts_dir, script_target, csharp_scripts, report);
	_convert_shaders(project, shaders_dir, report);
	_convert_animations(project, animations_dir, report);
	_convert_scriptable_objects(project, script_target, scripts_dir, "res://Scripts", resources_dir, csharp_scripts, report);

	if (script_target == UnityScriptTarget::CSHARP) {
		UnityCompat::write_sources(p_target_dir, report);
		String assembly_source = p_options.get("project_name", String());
		if (assembly_source.is_empty()) {
			assembly_source = project->get_project_name();
		}
		UnityCompat::write_project_files(p_target_dir, UnityCompat::make_assembly_name(assembly_source));
	}

	UnitySceneOptions options;
	options.target_prefix = "res://";
	options.script_dir = scripts_dir;
	options.script_res_dir = "res://Scripts";
	options.convert_scripts = true;
	options.script_target = script_target;
	options.csharp_scripts = csharp_scripts;

	HashMap<String, int> used_scene_names;
	HashMap<String, int> used_prefab_names;
	HashMap<String, String> scene_outputs; // Absolute source path -> res:// path.

	auto convert_asset = [&](const String &p_path, const String &p_output_dir, const String &p_res_dir, const String &p_extension) {
		UnitySceneResult result;
		if (UnitySceneBuilder::build(project, p_path, options, result) != OK || result.scene.is_null()) {
			report->warning("Could not convert the asset.", p_path);
			return String();
		}
		HashMap<String, int> &used = p_output_dir == scenes_dir ? used_scene_names : used_prefab_names;
		const String output = _unique_output(used, p_output_dir, p_path.get_file().get_basename(), p_extension);
		const Error save_error = ResourceSaver::save(result.scene, output);
		if (save_error != OK) {
			report->warning(vformat("Could not save '%s' (error %d).", output, save_error), p_path);
			return String();
		}
		for (const String &warning : result.warnings) {
			report->warning(warning, p_path);
		}
		report->add_converted();
		report->info(vformat("Converted %d nodes (%d scripts).", result.node_count, result.script_count), p_path);
		return p_res_dir.path_join(output.get_file());
	};

	for (const String &scene_path : project->get_scenes()) {
		const String output = convert_asset(scene_path, scenes_dir, "res://Scenes", "tscn");
		if (!output.is_empty()) {
			scene_outputs[scene_path] = output;
		}
	}

	for (const String &prefab_path : project->get_prefabs()) {
		(void)convert_asset(prefab_path, prefabs_dir, "res://Prefabs", "tscn");
	}

	String main_scene;
	for (const String &build_scene : project->get_build_scenes()) {
		if (scene_outputs.has(build_scene)) {
			main_scene = scene_outputs[build_scene];
			break;
		}
	}
	if (main_scene.is_empty() && !scene_outputs.is_empty()) {
		for (const KeyValue<String, String> &entry : scene_outputs) {
			main_scene = entry.value;
			break;
		}
	}

	const String project_file = p_target_dir.path_join("project.godot");
	if (ProjectImportUtils::write_text(project_file, _project_file_text(project, main_scene, script_target, report, p_options.get("project_name", String()))) != OK) {
		report->error("Could not write project.godot.", project_file);
	}

	report->info("Import finished.");
	_report_unhandled_assets(project, p_source_dir, script_target, report);

	report->write_markdown(p_target_dir.path_join("import_report.md"));
	report->write_json(p_target_dir.path_join("import_report.json"));
	return report->to_dictionary();
}

namespace {

bool _remove_tree(const String &p_path) {
	Ref<DirAccess> dir = DirAccess::open(p_path);
	if (dir.is_null()) {
		return false;
	}
	dir->list_dir_begin();
	String name = dir->get_next();
	while (!name.is_empty()) {
		if (name != "." && name != "..") {
			const String child = p_path.path_join(name);
			if (dir->current_is_dir()) {
				_remove_tree(child);
			} else {
				DirAccess::remove_absolute(child);
			}
		}
		name = dir->get_next();
	}
	dir->list_dir_end();
	return DirAccess::remove_absolute(p_path) == OK;
}

String _res_dir_for_absolute_dir(const String &p_abs_dir) {
	const String root = ProjectSettings::get_singleton()->globalize_path("res://").replace_char('\\', '/').trim_suffix("/");
	String dir = p_abs_dir.replace_char('\\', '/').trim_suffix("/");
	if (dir == root) {
		return "res://";
	}
	if (dir.begins_with(root + "/")) {
		return "res://" + dir.substr(root.length() + 1);
	}
	return "res://imported/assets";
}

String _find_unity_root(const String &p_absolute_path) {
	String directory = p_absolute_path.get_base_dir();
	const String normalized_source = p_absolute_path.replace_char('\\', '/');
	for (int depth = 0; depth < 64; depth++) {
		String engine;
		if (ProjectSettings::detect_foreign_project(directory, &engine) && engine == "unity") {
			const String root = directory.replace_char('\\', '/').trim_suffix("/");
			if (normalized_source.begins_with(root + "/")) {
				return root;
			}
			break;
		}
		const String parent = directory.get_base_dir();
		if (parent == directory || parent.is_empty()) {
			break;
		}
		directory = parent;
	}
	return String();
}

struct _PackageEntry {
	Vector<uint8_t> asset;
	Vector<uint8_t> meta;
	String pathname;
	bool has_asset = false;
	bool has_meta = false;
};

int64_t _parse_tar_octal(const uint8_t *p_bytes, int p_length) {
	int64_t value = 0;
	int i = 0;
	while (i < p_length && (p_bytes[i] == ' ' || p_bytes[i] == 0)) {
		i++;
	}
	for (; i < p_length && p_bytes[i] >= '0' && p_bytes[i] <= '7'; i++) {
		value = value * 8 + (p_bytes[i] - '0');
	}
	return value;
}

Error _extract_unitypackage(const String &p_package_path, const String &p_temp_root) {
	Error read_error = OK;
	Ref<FileAccess> file = FileAccess::open(p_package_path, FileAccess::READ, &read_error);
	ERR_FAIL_COND_V_MSG(file.is_null(), read_error != OK ? read_error : ERR_FILE_CANT_OPEN, vformat("Cannot open Unity package '%s'.", p_package_path));
	const Vector<uint8_t> compressed = file->get_buffer(file->get_length());
	ERR_FAIL_COND_V(compressed.is_empty(), ERR_FILE_CORRUPT);

	Vector<uint8_t> tar;
	const int inflate_result = Compression::decompress_dynamic(&tar, 512LL * 1024 * 1024, compressed.ptr(), compressed.size(), Compression::MODE_GZIP);
	ERR_FAIL_COND_V_MSG(inflate_result != 0 || tar.is_empty(), ERR_FILE_CORRUPT, vformat("Unity package '%s' is not a valid gzipped archive.", p_package_path));

	HashMap<String, _PackageEntry> entries;
	int offset = 0;
	while (offset + 512 <= tar.size()) {
		const uint8_t *header = tar.ptr() + offset;
		bool all_zero = true;
		for (int i = 0; i < 512; i++) {
			if (header[i] != 0) {
				all_zero = false;
				break;
			}
		}
		if (all_zero) {
			break;
		}
		String name;
		for (int i = 0; i < 100 && header[i] != 0; i++) {
			name += char(header[i]);
		}
		String prefix;
		for (int i = 345; i < 500 && header[i] != 0; i++) {
			prefix += char(header[i]);
		}
		if (!prefix.is_empty()) {
			name = prefix + "/" + name;
		}
		const int64_t size = _parse_tar_octal(header + 124, 12);
		const char type_flag = char(header[156]);
		offset += 512;
		if (size < 0 || offset + size > tar.size()) {
			break;
		}
		if (type_flag == '0' || type_flag == 0) {
			const int separator = name.find("/");
			if (separator > 0) {
				const String guid = name.substr(0, separator);
				const String field = name.substr(separator + 1);
				_PackageEntry &entry = entries[guid];
				const uint8_t *data = tar.ptr() + offset;
				if (field == "asset" || field == "asset.meta") {
					Vector<uint8_t> bytes;
					bytes.resize(size);
					if (size > 0) {
						memcpy(bytes.ptrw(), data, size);
					}
					if (field == "asset") {
						entry.asset = bytes;
						entry.has_asset = true;
					} else {
						entry.meta = bytes;
						entry.has_meta = true;
					}
				} else if (field == "pathname") {
					entry.pathname = String::utf8((const char *)data, size).strip_edges().get_slice("\n", 0).strip_edges();
				}
			}
		}
		offset += (size + 511) & ~511LL;
	}

	int extracted = 0;
	for (const KeyValue<String, _PackageEntry> &item : entries) {
		const _PackageEntry &entry = item.value;
		if (!entry.has_asset || entry.pathname.is_empty()) {
			continue;
		}
		String relative = entry.pathname.replace_char('\\', '/').strip_edges();
		while (relative.begins_with("/")) {
			relative = relative.substr(1);
		}
		if (relative.contains("..") || relative.contains(":")) {
			continue;
		}
		if (!relative.begins_with("Assets/")) {
			relative = "Assets/" + relative;
		}
		const String destination = p_temp_root.path_join(relative);
		Error err = ProjectImportUtils::ensure_dir(destination.get_base_dir());
		if (err != OK) {
			continue;
		}
		Ref<FileAccess> out = FileAccess::open(destination, FileAccess::WRITE, &err);
		if (out.is_null()) {
			continue;
		}
		out->store_buffer(entry.asset.ptr(), entry.asset.size());
		out->close();
		if (entry.has_meta) {
			Ref<FileAccess> meta_out = FileAccess::open(destination + ".meta", FileAccess::WRITE, &err);
			if (meta_out.is_valid()) {
				meta_out->store_buffer(entry.meta.ptr(), entry.meta.size());
				meta_out->close();
			}
		}
		extracted++;
	}
	ERR_FAIL_COND_V_MSG(extracted == 0, ERR_FILE_UNRECOGNIZED, vformat("Unity package '%s' contains no importable assets.", p_package_path));
	return OK;
}

Error _convert_unitypackage(const String &p_path, const String &p_output_dir) {
	const String temp_root = OS::get_singleton()->get_temp_path().path_join("redot_unitypackage_" + p_path.md5_text().substr(0, 12));
	_remove_tree(temp_root);
	Error err = ProjectImportUtils::ensure_dir(temp_root.path_join("Assets"));
	if (err != OK) {
		return err;
	}
	err = _extract_unitypackage(p_path, temp_root);
	if (err != OK) {
		_remove_tree(temp_root);
		return err;
	}
	const String package_name = p_path.get_file().get_basename().validate_filename();
	String target = p_output_dir.path_join(package_name + "_redot");
	int suffix = 2;
	while (DirAccess::dir_exists_absolute(target)) {
		target = p_output_dir.path_join(vformat("%s_redot%d", package_name, suffix++));
	}
	Ref<UnityImporter> importer;
	importer.instantiate();
	Dictionary options;
	options["project_name"] = package_name;
	const Dictionary result = importer->import_project(temp_root, target, options);
	_remove_tree(temp_root);
	const int errors = result.get("errors", 0);
	const int converted = result.get("converted", 0);
	return errors > 0 || (converted == 0 && int(result.get("skipped", 0)) == 0) ? ERR_FILE_CORRUPT : OK;
}

} // namespace

Error UnityImporter::convert_file(const String &p_path, const String &p_output_dir) {
	const String extension = p_path.get_extension().to_lower();
	if (extension != "unity" && extension != "prefab" && extension != "mat" && extension != "shader" &&
			extension != "anim" && extension != "controller" && extension != "cs" && extension != "asset" &&
			extension != "unitypackage") {
		return ERR_FILE_UNRECOGNIZED;
	}
	Error err = ProjectImportUtils::ensure_dir(p_output_dir);
	ERR_FAIL_COND_V(err != OK, err);

	if (extension == "unitypackage") {
		return _convert_unitypackage(p_path, p_output_dir);
	}

	String source = p_path;
	if (source.begins_with("res://") || source.begins_with("user://")) {
		source = ProjectSettings::get_singleton()->globalize_path(source);
	}
	source = source.replace_char('\\', '/');
	ERR_FAIL_COND_V_MSG(!FileAccess::exists(source), ERR_FILE_NOT_FOUND, vformat("Cannot read '%s'.", source));

	String project_root = _find_unity_root(source);
	String temp_root;
	if (project_root.is_empty()) {
		temp_root = OS::get_singleton()->get_temp_path().path_join("redot_unity_single_" + source.md5_text().substr(0, 12));
		_remove_tree(temp_root);
		err = ProjectImportUtils::ensure_dir(temp_root.path_join("Assets"));
		if (err != OK) {
			return err;
		}
		const String copied = temp_root.path_join("Assets").path_join(source.get_file());
		err = ProjectImportUtils::copy_file(source, copied);
		if (err != OK) {
			_remove_tree(temp_root);
			return err;
		}
		if (FileAccess::exists(source + ".meta")) {
			ProjectImportUtils::copy_file(source + ".meta", copied + ".meta");
		}
		project_root = temp_root;
	}

	Ref<UnityProject> project;
	project.instantiate();
	if (project->scan(project_root) != OK && extension != "cs" && extension != "shader" && extension != "anim") {
		if (!temp_root.is_empty()) {
			_remove_tree(temp_root);
		}
		return ERR_FILE_CORRUPT;
	}

	const String res_base = _res_dir_for_absolute_dir(p_output_dir);
	const String scripts_dir = p_output_dir.path_join("scripts");
	const String scripts_res_dir = res_base.path_join("scripts");
	const String asset_name = source.get_file().get_basename();
	const String safe_name = asset_name.validate_filename();

	Error result = ERR_FILE_UNRECOGNIZED;
	if (extension == "unity" || extension == "prefab") {
		UnitySceneOptions options;
		options.target_prefix = "res://";
		options.script_dir = scripts_dir;
		options.script_res_dir = scripts_res_dir;
		options.convert_scripts = true;
		options.direct_open = false;
		UnitySceneResult scene_result;
		if (UnitySceneBuilder::build(project, source, options, scene_result) == OK && scene_result.scene.is_valid()) {
			const String folder = p_output_dir.path_join(extension == "unity" ? "scenes" : "prefabs");
			ProjectImportUtils::ensure_dir(folder);
			result = ResourceSaver::save(scene_result.scene, folder.path_join(safe_name + ".tscn"));
			if (result == OK && scene_result.script_count > 0) {
				UnityCompat::write_sources(p_output_dir, Ref<ProjectImportReport>(), "scripts");
			}
		} else {
			result = ERR_FILE_CORRUPT;
		}
	} else if (extension == "shader") {
		String code;
		if (UnityMaterialBuilder::convert_shader(project, source, code) == OK) {
			const String folder = p_output_dir.path_join("shaders");
			ProjectImportUtils::ensure_dir(folder);
			result = ProjectImportUtils::write_text(folder.path_join(safe_name + ".gdshader"), code);
		} else {
			result = ERR_FILE_CORRUPT;
		}
	} else if (extension == "mat") {
		Vector<String> warnings;
		const Ref<Material> material = UnityMaterialBuilder::build_from_file(project, source, "res://", &warnings, false);
		if (material.is_valid()) {
			const String folder = p_output_dir.path_join("materials");
			ProjectImportUtils::ensure_dir(folder);
			result = ResourceSaver::save(material, folder.path_join(safe_name + ".tres"));
		} else {
			result = ERR_FILE_CORRUPT;
		}
	} else if (extension == "anim") {
		const UnityAnimationConverter::Result clip = UnityAnimationConverter::convert_clip(source);
		if (clip.animation.is_valid() && clip.track_count > 0) {
			const String folder = p_output_dir.path_join("animations");
			ProjectImportUtils::ensure_dir(folder);
			result = ResourceSaver::save(clip.animation, folder.path_join(safe_name + ".tres"));
		} else {
			result = ERR_FILE_CORRUPT;
		}
	} else if (extension == "controller") {
		const UnityAnimationConverter::ControllerResult controller = UnityAnimationConverter::convert_controller(source);
		if (controller.state_machine.is_valid()) {
			Node *root = memnew(Node);
			root->set_name(safe_name);
			AnimationPlayer *player = memnew(AnimationPlayer);
			player->set_name("AnimationPlayer");
			root->add_child(player);
			player->set_owner(root);
			if (!controller.clips.is_empty() && project.is_valid()) {
				Ref<AnimationLibrary> library;
				library.instantiate();
				for (const KeyValue<String, String> &entry : controller.clips) {
					const String clip_path = project->get_path_for_guid(entry.value);
					if (clip_path.is_empty()) {
						continue;
					}
					const UnityAnimationConverter::Result clip = UnityAnimationConverter::convert_clip(clip_path);
					if (clip.animation.is_valid() && clip.track_count > 0) {
						library->add_animation(entry.key, clip.animation);
					}
				}
				if (library->get_animation_list_size() > 0) {
					player->add_animation_library(StringName(""), library);
				}
			}
			AnimationTree *tree = memnew(AnimationTree);
			tree->set_name("AnimationTree");
			root->add_child(tree);
			tree->set_owner(root);
			tree->set_animation_player(NodePath("../AnimationPlayer"));
			tree->set_root_animation_node(controller.state_machine);
			tree->set_active(true);
			Ref<PackedScene> packed;
			packed.instantiate();
			if (packed->pack(root) == OK) {
				const String folder = p_output_dir.path_join("animations");
				ProjectImportUtils::ensure_dir(folder);
				result = ResourceSaver::save(packed, folder.path_join(safe_name + ".tscn"));
			} else {
				result = ERR_CANT_CREATE;
			}
			memdelete(root);
		} else {
			result = ERR_FILE_CORRUPT;
		}
	} else if (extension == "cs") {
		Error read_error = OK;
		const String source_code = FileAccess::get_file_as_string(source, &read_error);
		if (read_error == OK) {
			UnityCSharpConverter::Result converted;
			if (UnityCSharpConverter::is_editor_path(source)) {
				converted.editor_script = true;
				converted.skipped = true;
			} else {
				converted = UnityCSharpConverter::convert(source_code, asset_name);
			}
			if (converted.editor_script || converted.skipped) {
				result = ERR_UNAVAILABLE;
			} else if (!converted.success || converted.class_name.is_empty()) {
				result = ERR_FILE_CORRUPT;
			} else {
				ProjectImportUtils::ensure_dir(scripts_dir);
				const String script_name = converted.class_name.validate_filename();
				const String script_path = scripts_dir.path_join(script_name + ".cs");
				result = ProjectImportUtils::write_text(script_path, converted.code);
				if (result == OK) {
					UnityCompat::write_sources(p_output_dir, Ref<ProjectImportReport>(), "scripts");
				}
			}
		} else {
			result = read_error;
		}
	} else if (extension == "asset") {
		const String guid = project.is_valid() ? project->get_guid_for_path(source) : String();
		if (!guid.is_empty()) {
			const String resources_dir = p_output_dir.path_join("resources");
			ProjectImportUtils::ensure_dir(scripts_dir);
			ProjectImportUtils::ensure_dir(resources_dir);
			Ref<ProjectImportReport> report;
			report.instantiate();
			HashMap<String, UnityScriptInfo> scripts;
			result = _convert_scriptable_object_csharp(project, source, guid, scripts_dir, scripts_res_dir, resources_dir, scripts, report) ? OK : ERR_FILE_CORRUPT;
			if (result == OK) {
				UnityCompat::write_sources(p_output_dir, Ref<ProjectImportReport>(), "scripts");
			}
		} else {
			result = ERR_FILE_UNRECOGNIZED;
		}
	}

	if (!temp_root.is_empty()) {
		_remove_tree(temp_root);
	}
	return result;
}
