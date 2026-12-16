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
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/resource_saver.h"
#include "core/version.h"

#include "unity_animation.h"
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

// Unity-only source formats that cannot be opened by Redot as-is. C# sources
// and managed plugins are deliberately *not* listed: Redot supports C#, so the
// original .cs/.dll files are copied into the converted project alongside the
// generated GDScript so both paths remain available.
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
		if (ProjectImportUtils::copy_file(asset.absolute_path, destination) == OK) {
			p_report->add_converted();
		} else {
			p_report->warning(vformat("Could not copy asset '%s'.", relative), asset.absolute_path);
		}
	}
}

void _convert_scripts(Ref<UnityProject> p_project, const String &p_scripts_dir, Ref<ProjectImportReport> p_report) {
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();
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
		(void)UnityScriptConverter::sanitize(converted, false);
		const String file_name = vformat("%s_%s.gd", converted.class_name, entry.key.substr(0, MIN(8, entry.key.length())));
		if (ProjectImportUtils::write_text(p_scripts_dir.path_join(file_name), converted.code) == OK) {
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

#ifdef MODULE_GDSCRIPT_ENABLED
// Unity ScriptableObjects are a C# class plus serialized field values. The
// script pass always maps ScriptableObject subclasses to `Resource`, so the
// asset itself only needs to become a `.tres` that carries those values.
void _convert_scriptable_objects(Ref<UnityProject> p_project, const String &p_scripts_dir, const String &p_scripts_res_dir, const String &p_resources_dir, Ref<ProjectImportReport> p_report) {
	const HashMap<String, UnityProject::AssetInfo> &assets = p_project->get_assets();
	for (const KeyValue<String, UnityProject::AssetInfo> &entry : assets) {
		const UnityProject::AssetInfo &asset = entry.value;
		if (asset.absolute_path.get_extension().to_lower() != "asset") {
			continue;
		}
		Vector<UnityYamlDocument> documents;
		if (p_project->load_documents(asset.absolute_path, documents) != OK) {
			continue;
		}
		const UnityYamlDocument *object_doc = nullptr;
		for (const UnityYamlDocument &document : documents) {
			if (document.class_id == 114) {
				object_doc = &document;
				break;
			}
		}
		if (!object_doc) {
			continue;
		}
		const String script_guid = UnityYaml::ref_guid(object_doc->body.get("m_Script", Variant()));
		const UnityProject::AssetInfo script_asset = script_guid.is_empty() ? UnityProject::AssetInfo() : p_project->get_asset(script_guid);
		if (script_asset.absolute_path.get_extension().to_lower() != "cs") {
			p_report->warning("ScriptableObject has no convertible C# script; the asset was skipped.", asset.absolute_path);
			continue;
		}
		Error read_error = OK;
		const String source = FileAccess::get_file_as_string(script_asset.absolute_path, &read_error);
		if (read_error != OK) {
			p_report->warning("Could not read the C# script backing a ScriptableObject.", script_asset.absolute_path);
			continue;
		}
		UnityScriptConverter::Result converted = UnityScriptConverter::convert(source, script_asset.absolute_path.get_file().get_basename());
		(void)UnityScriptConverter::sanitize(converted, false);
		const String file_name = vformat("%s_%s.gd", converted.class_name, script_guid.substr(0, MIN(8, script_guid.length())));
		const String script_path = p_scripts_dir.path_join(file_name);
		if (!FileAccess::exists(script_path)) {
			(void)ProjectImportUtils::write_text(script_path, converted.code);
		}
		const String script_res_path = p_scripts_res_dir.path_join(file_name);
		Ref<GDScript> script;
		if (ResourceCache::has(script_res_path)) {
			script = ResourceCache::get_ref(script_res_path);
		} else {
			script.instantiate();
			script->set_path(script_res_path);
			script->set_source_code(converted.code);
			if (script->reload(true) != OK) {
				p_report->warning(vformat("ScriptableObject script '%s' did not compile; the asset was skipped.", script_res_path), asset.absolute_path);
				continue;
			}
		}
		if (script.is_null()) {
			continue;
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

		const String resource_name = vformat("%s_%s.tres", String(object_doc->body.get("m_Name", asset.absolute_path.get_file().get_basename())).validate_filename().to_lower(), entry.key.substr(0, MIN(8, entry.key.length())));
		if (ResourceSaver::save(resource, p_resources_dir.path_join(resource_name)) == OK) {
			p_report->add_converted();
		} else {
			p_report->warning("Could not write the converted ScriptableObject.", asset.absolute_path);
		}
	}
}
#endif // MODULE_GDSCRIPT_ENABLED

String _project_file_text(const String &p_name, const String &p_main_scene) {
	String text;
	text += "; Engine configuration file.\n";
	text += "; Generated by the Redot Unity importer.\n";
	text += vformat("config_version=%d\n\n", ProjectSettings::CONFIG_VERSION);
	text += "[application]\n\n";
	text += vformat("config/name=\"%s\"\n", p_name.replace("\"", "\\\""));
	text += vformat("config/features=PackedStringArray(\"%d.%d\", \"Forward Plus\")\n", VERSION_MAJOR, VERSION_MINOR);
	if (!p_main_scene.is_empty()) {
		text += vformat("run/main_scene=\"%s\"\n", p_main_scene);
	}
	text += "\n[rendering]\n\n";
	text += "renderer/rendering_method=\"forward_plus\"\n";
	return text;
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
void _report_unhandled_assets(Ref<UnityProject> p_project, const String &p_source_dir, Ref<ProjectImportReport> p_report) {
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
		p_report->info(vformat("%d C# source files and managed plugins were copied unchanged; Redot can consume them directly or use the generated GDScript equivalents.", csharp_sources));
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

	_copy_assets(project, p_target_dir, report);
	_convert_scripts(project, scripts_dir, report);
	_convert_shaders(project, shaders_dir, report);
	_convert_animations(project, animations_dir, report);
#ifdef MODULE_GDSCRIPT_ENABLED
	_convert_scriptable_objects(project, scripts_dir, "res://Scripts", resources_dir, report);
#endif

	UnitySceneOptions options;
	options.target_prefix = "res://";
	options.script_dir = scripts_dir;
	options.script_res_dir = "res://Scripts";
	options.convert_scripts = true;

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
	if (ProjectImportUtils::write_text(project_file, _project_file_text(project->get_project_name(), main_scene)) != OK) {
		report->error("Could not write project.godot.", project_file);
	}

	report->info("Import finished.");
	_report_unhandled_assets(project, p_source_dir, report);

	report->write_markdown(p_target_dir.path_join("import_report.md"));
	report->write_json(p_target_dir.path_join("import_report.json"));
	return report->to_dictionary();
}
