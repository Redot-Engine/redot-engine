/**************************************************************************/
/*  unity_scene.cpp                                                       */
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

#include "unity_scene.h"

#include "core/config/project_settings.h"
#include "core/io/image.h"
#include "core/io/resource_loader.h"
#include "core/math/math_defs.h"
#include "core/object/class_db.h"
#include "core/os/os.h"
#include "core/templates/hash_set.h"
#include "scene/3d/audio_stream_player_3d.h"
#include "scene/3d/camera_3d.h"
#include "scene/3d/gpu_particles_3d.h"
#include "scene/3d/light_3d.h"
#include "scene/3d/mesh_instance_3d.h"
#include "scene/3d/physics/character_body_3d.h"
#include "scene/3d/physics/collision_shape_3d.h"
#include "scene/3d/physics/rigid_body_3d.h"
#include "scene/3d/sprite_3d.h"
#include "scene/animation/animation_player.h"
#include "scene/animation/animation_tree.h"
#include "scene/audio/audio_stream_player.h"
#include "scene/gui/button.h"
#include "scene/gui/check_box.h"
#include "scene/gui/color_rect.h"
#include "scene/gui/control.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/option_button.h"
#include "scene/gui/scroll_container.h"
#include "scene/gui/slider.h"
#include "scene/gui/texture_rect.h"
#include "scene/resources/3d/box_shape_3d.h"
#include "scene/resources/3d/capsule_shape_3d.h"
#include "scene/resources/3d/concave_polygon_shape_3d.h"
#include "scene/resources/3d/convex_polygon_shape_3d.h"
#include "scene/resources/3d/primitive_meshes.h"
#include "scene/resources/3d/sphere_shape_3d.h"
#include "scene/resources/animation_library.h"
#include "scene/resources/audio_stream_wav.h"
#include "scene/resources/font.h"
#include "scene/resources/image_texture.h"
#include "scene/resources/material.h"
#include "scene/resources/mesh.h"
#include "scene/resources/particle_process_material.h"

#include "../import/engine_importer.h"
#include "unity_animation.h"
#include "unity_csharp.h"
#include "unity_csharp_script.h"
#include "unity_material.h"
#include "unity_script.h"

#include "modules/modules_enabled.gen.h" // For MODULE_GDSCRIPT_ENABLED.
#ifdef MODULE_MINIMP3_ENABLED
#include "modules/minimp3/audio_stream_mp3.h"
#endif
#ifdef MODULE_VORBIS_ENABLED
#include "modules/vorbis/audio_stream_ogg_vorbis.h"
#endif

#ifdef MODULE_GDSCRIPT_ENABLED
#include "modules/gdscript/gdscript.h"
#endif

void _find_first_mesh(Node *p_node, MeshInstance3D *&r_found);

namespace {

void _reset_owner_recursive(Node *p_node, Node *p_owner) {
	for (int i = 0; i < p_node->get_child_count(); i++) {
		Node *child = p_node->get_child(i);
		child->set_owner(p_owner);
		_reset_owner_recursive(child, p_owner);
	}
}

constexpr int UNITY_CLASS_TRANSFORM = 4;
constexpr int UNITY_CLASS_CAMERA = 20;
constexpr int UNITY_CLASS_MESHRENDERER = 23;
constexpr int UNITY_CLASS_MESHFILTER = 33;
constexpr int UNITY_CLASS_RIGIDBODY = 54;
constexpr int UNITY_CLASS_MESHCOLLIDER = 64;
constexpr int UNITY_CLASS_BOXCOLLIDER = 65;
constexpr int UNITY_CLASS_AUDIOLISTENER = 81;
constexpr int UNITY_CLASS_AUDIOSOURCE = 82;
constexpr int UNITY_CLASS_ANIMATOR = 95;
constexpr int UNITY_CLASS_LIGHT = 108;
constexpr int UNITY_CLASS_MONOBEHAVIOUR = 114;
constexpr int UNITY_CLASS_SPHERECOLLIDER = 135;
constexpr int UNITY_CLASS_CAPSULECOLLIDER = 136;
constexpr int UNITY_CLASS_CHARACTERCONTROLLER = 143;
constexpr int UNITY_CLASS_SPRITERENDERER = 212;
constexpr int UNITY_CLASS_CANVAS = 223;
constexpr int UNITY_CLASS_RECTTRANSFORM = 224;
constexpr int UNITY_CLASS_SKINNEDMESHRENDERER = 137;
constexpr int UNITY_CLASS_HINGEJOINT = 59;
constexpr int UNITY_CLASS_SPRINGJOINT = 60;
constexpr int UNITY_CLASS_FIXEDJOINT = 129;
constexpr int UNITY_CLASS_CHARACTERJOINT = 144;
constexpr int UNITY_CLASS_CONFIGURABLEJOINT = 156;
constexpr int UNITY_CLASS_PARTICLESYSTEM = 198;
constexpr int UNITY_CLASS_PREFABINSTANCE = 1001;

struct DocumentSet {
	Vector<UnityYamlDocument> documents;
	HashMap<int64_t, int> by_id;

	void build_index() {
		by_id.clear();
		for (int i = 0; i < documents.size(); i++) {
			by_id[documents[i].file_id] = i;
		}
	}

	const UnityYamlDocument *find(int64_t p_id) const {
		const int *index = by_id.getptr(p_id);
		return index ? &documents[*index] : nullptr;
	}

	const UnityYamlDocument *find_class(int64_t p_game_object, int p_class_id) const {
		for (const UnityYamlDocument &doc : documents) {
			if (doc.class_id != p_class_id) {
				continue;
			}
			const Variant go = doc.body.get("m_GameObject", Variant());
			if (UnityYaml::ref_file_id(go) == p_game_object) {
				return &doc;
			}
		}
		return nullptr;
	}
};

struct PendingReference {
	Node *node = nullptr;
	String field;
	Vector<Variant> path;
	bool csharp_metadata = false;
	int64_t target = 0;
};

struct BuildContext {
	Ref<UnityProject> project;
	UnitySceneOptions options;
	UnitySceneResult *result = nullptr;
	Node *root = nullptr;
	int prefab_depth = 0;
	bool has_current_camera = false;
	bool csharp_direct_open_warned = false;

	HashMap<String, Ref<Material>> material_cache;
	HashMap<String, Ref<Mesh>> mesh_cache;
	HashMap<String, Ref<GDScript>> script_cache;
	HashMap<String, Ref<Script>> csharp_script_cache;
	HashMap<String, String> script_class_cache;
	HashMap<String, String> script_base_cache;
	HashSet<String> prefab_stack;
	HashSet<String> warned;

	void warn(const String &p_message, const String &p_path = String()) {
		const String key = p_message + "|" + p_path;
		if (warned.has(key)) {
			return;
		}
		warned.insert(key);
		result->warnings.push_back(p_path.is_empty() ? p_message : vformat("%s (%s)", p_message, p_path));
	}
};

String _sanitize_name(const String &p_name) {
	return ProjectImportUtils::sanitize_node_name(p_name);
}

bool _inherits_or_is(const String &p_class, const String &p_base) {
	return p_class == p_base || ClassDB::is_parent_class(p_class, p_base);
}

String _unique_name(Node *p_parent, const String &p_name) {
	const String base = _sanitize_name(p_name);
	if (!p_parent) {
		return base;
	}
	String candidate = base;
	int suffix = 2;
	while (p_parent->has_node(NodePath(candidate))) {
		candidate = vformat("%s%d", base, suffix++);
	}
	return candidate;
}

Vector3 _unity_position(const Dictionary &p_body, const String &p_key, const Vector3 &p_default = Vector3()) {
	Vector3 value = UnityYaml::get_vector3(p_body, p_key, p_default);
	value.x = -value.x;
	return value;
}

Quaternion _unity_rotation(const Dictionary &p_body, const String &p_key) {
	Quaternion value = UnityYaml::get_quaternion(p_body, p_key, Quaternion());
	value.y = -value.y;
	value.z = -value.z;
	if (value.length_squared() < 0.000001 || !Math::is_finite(value.length_squared())) {
		return Quaternion();
	}
	return value.normalized();
}

Quaternion _local_flip() {
	return Quaternion(Vector3(0, 1, 0), Math::PI);
}

// Unity particle curves are serialized as a dictionary holding either a
// constant `scalar` or a random range (`minScalar`/`maxScalar`). Only the
// constant/range endpoints are meaningful for a Godot process material.
double _particle_scalar(const Dictionary &p_module, const String &p_key, double p_default) {
	const Variant value = p_module.get(p_key, Variant());
	if (value.get_type() == Variant::DICTIONARY) {
		const Dictionary range = value;
		if (range.has("scalar")) {
			return range.get("scalar", p_default);
		}
		if (range.has("minScalar")) {
			return range.get("minScalar", p_default);
		}
		return range.get("maxScalar", p_default);
	}
	if (value.get_type() == Variant::FLOAT || value.get_type() == Variant::INT) {
		return value;
	}
	return p_default;
}

Color _particle_color(const Dictionary &p_module, const String &p_key, const Color &p_default) {
	const Variant value = p_module.get(p_key, Variant());
	if (value.get_type() != Variant::DICTIONARY) {
		return p_default;
	}
	const Dictionary range = value;
	const Variant color_value = range.has("maxColor") ? range.get("maxColor", Variant()) : (range.has("minColor") ? range.get("minColor", Variant()) : Variant());
	if (color_value.get_type() == Variant::DICTIONARY) {
		return UnityYaml::get_color(range, "maxColor", p_default);
	}
	return p_default;
}

Ref<Material> _get_material(BuildContext &ctx, const String &p_guid);

bool _is_texture_extension(const String &p_extension) {
	return p_extension == "png" || p_extension == "jpg" || p_extension == "jpeg" || p_extension == "tga" ||
			p_extension == "bmp" || p_extension == "gif" || p_extension == "exr" || p_extension == "hdr" ||
			p_extension == "webp" || p_extension == "svg";
}

Ref<AudioStream> _load_audio_stream(const String &p_path) {
	const String extension = p_path.get_extension().to_lower();
	// Load the source audio directly; this works while opening a Unity project
	// in place and during a bake, before the destination imports its assets.
	if (extension == "wav") {
		Ref<AudioStreamWAV> wav = AudioStreamWAV::load_from_file(p_path, Dictionary());
		if (wav.is_valid()) {
			return wav;
		}
	}
#ifdef MODULE_MINIMP3_ENABLED
	if (extension == "mp3") {
		Ref<AudioStreamMP3> mp3 = AudioStreamMP3::load_from_file(p_path);
		if (mp3.is_valid()) {
			return mp3;
		}
	}
#endif
#ifdef MODULE_VORBIS_ENABLED
	if (extension == "ogg") {
		Ref<AudioStreamOggVorbis> ogg = AudioStreamOggVorbis::load_from_file(p_path);
		if (ogg.is_valid()) {
			return ogg;
		}
	}
#endif

	Ref<Resource> resource = ResourceLoader::load(p_path);
	Ref<AudioStream> stream = resource;
	return stream;
}

// Resource path an asset will have in the destination project when baking.
String _bake_res_path(BuildContext &ctx, const String &p_path) {
	const String localized = ctx.project->localize(p_path);
	if (localized.begins_with("res://")) {
		return ctx.options.target_prefix + localized.substr(6);
	}
	return localized;
}

Variant _load_asset_reference(BuildContext &ctx, const String &p_guid) {
	if (p_guid.is_empty() || ctx.project.is_null()) {
		return Variant();
	}
	const String path = ctx.project->get_path_for_guid(p_guid);
	if (path.is_empty()) {
		return Variant();
	}
	const String extension = path.get_extension().to_lower();
	if (extension == "mat") {
		const Ref<Material> material = _get_material(ctx, p_guid);
		return material.is_valid() ? Variant(static_cast<Object *>(material.ptr())) : Variant();
	}
	if (_is_texture_extension(extension)) {
		// Textures are read straight from disk so the reference works whether
		// the project is open in place or being baked.
		const Ref<Image> image = Image::load_from_file(path);
		if (image.is_valid()) {
			const String res_path = ctx.options.direct_open ? String() : _bake_res_path(ctx, path);
			if (!res_path.is_empty() && ResourceCache::has(res_path)) {
				const Ref<Resource> cached = ResourceCache::get_ref(res_path);
				if (cached.is_valid() && Object::cast_to<Texture2D>(cached.ptr())) {
					return Variant(cached.ptr());
				}
			}
			Ref<ImageTexture> texture;
			texture.instantiate();
			texture->set_image(image);
			// Give the texture the path it will have in the destination
			// project so saving the scene references the imported asset
			// instead of embedding the pixels in the scene file.
			if (!res_path.is_empty()) {
				texture->set_path(res_path);
			}
			return Variant(static_cast<Object *>(texture.ptr()));
		}
		return Variant();
	}
	if (extension == "ttf" || extension == "otf" || extension == "woff" || extension == "woff2") {
		const String res_path = ctx.options.direct_open ? String() : _bake_res_path(ctx, path);
		if (!res_path.is_empty() && ResourceCache::has(res_path)) {
			const Ref<Resource> cached = ResourceCache::get_ref(res_path);
			if (cached.is_valid() && Object::cast_to<Font>(cached.ptr())) {
				return Variant(cached.ptr());
			}
		}
		Ref<FontFile> font;
		font.instantiate();
		if (font->load_dynamic_font(path) == OK) {
			if (!res_path.is_empty()) {
				font->set_path(res_path);
			}
			return Variant(static_cast<Object *>(font.ptr()));
		}
		return Variant();
	}
	if (extension == "wav" || extension == "mp3" || extension == "ogg") {
		const String res_path = ctx.options.direct_open ? String() : _bake_res_path(ctx, path);
		if (!res_path.is_empty() && ResourceCache::has(res_path)) {
			const Ref<Resource> cached = ResourceCache::get_ref(res_path);
			if (cached.is_valid() && Object::cast_to<AudioStream>(cached.ptr())) {
				return Variant(cached.ptr());
			}
		}
		const Ref<AudioStream> stream = _load_audio_stream(path);
		if (stream.is_valid()) {
			if (!res_path.is_empty()) {
				stream->set_path(res_path);
			}
			return Variant(static_cast<Object *>(stream.ptr()));
		}
		return Variant();
	}
	if (extension == "psd" || extension == "tif" || extension == "tiff" || extension == "dds" || extension == "ico") {
		ctx.warn(vformat("Texture '%s' uses a format Redot cannot decode and was skipped.", path.get_file()), path);
		return Variant();
	}
	if (ctx.options.direct_open) {
		// Other assets (prefabs, audio, ScriptableObjects) are only loadable
		// while the Unity project is the active resource root. Baking leaves
		// them unset rather than pointing at a path that will not exist.
		const Ref<Resource> resource = ResourceLoader::load(ctx.project->localize(path));
		if (resource.is_valid()) {
			return Variant(static_cast<Object *>(resource.ptr()));
		}
	}
	return Variant();
}

Variant _convert_serialized_value(BuildContext &ctx, const Variant &p_value, const DocumentSet &p_docs, const String &p_field, Node *p_node, Vector<PendingReference> &r_pending, const Vector<Variant> &p_path = Vector<Variant>(), bool p_csharp_metadata = false) {
	switch (p_value.get_type()) {
		case Variant::DICTIONARY: {
			const Dictionary d = p_value;
			if (d.has("fileID")) {
				const int64_t id = UnityYaml::ref_file_id(d);
				const String guid = UnityYaml::ref_guid(d);
				if (!guid.is_empty()) {
					return _load_asset_reference(ctx, guid);
				}
				if (id != 0) {
					PendingReference pending;
					pending.node = p_node;
					pending.field = p_field;
					pending.path = p_path;
					pending.csharp_metadata = p_csharp_metadata;
					pending.target = id;
					r_pending.push_back(pending);
				}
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
			return p_value;
		}
		case Variant::ARRAY: {
			const Array array = p_value;
			Array converted;
			for (int i = 0; i < array.size(); i++) {
				Vector<Variant> child_path = p_path;
				if (p_csharp_metadata) {
					child_path.push_back(i);
				}
				converted.push_back(_convert_serialized_value(ctx, array[i], p_docs, p_field, p_node, r_pending, child_path, p_csharp_metadata));
			}
			return converted;
		}
		default:
			return p_value;
	}
}

void _set_nested_value(Variant &r_root, const Vector<Variant> &p_path, int p_index, const Variant &p_value) {
	if (p_index >= p_path.size()) {
		r_root = p_value;
		return;
	}
	const Variant &key = p_path[p_index];
	if (r_root.get_type() == Variant::DICTIONARY) {
		Dictionary dict = r_root;
		Variant child = dict.get(key, Variant());
		_set_nested_value(child, p_path, p_index + 1, p_value);
		dict[key] = child;
		r_root = dict;
	} else if (r_root.get_type() == Variant::ARRAY) {
		Array array = r_root;
		const int index = int(key);
		if (index >= 0 && index < array.size()) {
			Variant child = array[index];
			_set_nested_value(child, p_path, p_index + 1, p_value);
			array[index] = child;
			r_root = array;
		}
	}
}

String _script_file_name(const String &p_class_name, const String &p_guid) {
	const String base = p_class_name.is_empty() ? String("UnityScript") : p_class_name;
	return vformat("%s_%s.gd", base, p_guid.substr(0, MIN(8, p_guid.length())));
}

Ref<Script> _get_csharp_script(BuildContext &ctx, const String &p_guid, String &r_base_type, String &r_godot_base, String &r_class_name) {
	r_base_type = String();
	r_godot_base = String();
	r_class_name = String();
	if (p_guid.is_empty() || ctx.project.is_null() || !ctx.options.convert_scripts) {
		return Ref<Script>();
	}

	const UnityScriptInfo *info = ctx.options.csharp_scripts.getptr(p_guid);
	if (!info) {
		const String path = ctx.project->get_path_for_guid(p_guid);
		if (path.is_empty() || path.get_extension().to_lower() != "cs") {
			return Ref<Script>();
		}
		Error read_err = OK;
		const String source = FileAccess::get_file_as_string(path, &read_err);
		if (read_err != OK) {
			ctx.warn(vformat("Could not read C# script '%s'.", path), path);
			return Ref<Script>();
		}
		const UnityCSharpConverter::Result converted = UnityCSharpConverter::convert(source, path.get_file().get_basename());
		UnityScriptInfo built;
		built.class_name = converted.class_name;
		built.base_type = converted.is_scriptable_object ? "Resource" : "Node";
		built.godot_base = converted.godot_base;
		built.source_path = path;
		built.editor_script = converted.editor_script || converted.skipped || UnityCSharpConverter::is_editor_path(path);
		if (!converted.success && !converted.editor_script) {
			for (const String &warning : converted.warnings) {
				ctx.warn(warning, path);
			}
		}
		// On-demand conversion is used by single-file conversion and direct-open
		// metadata analysis. Baked projects pre-populate the index in the importer,
		// which keeps scripts in mirrored folders.
		if (!ctx.options.direct_open && converted.success && !built.editor_script &&
				!ctx.options.script_dir.is_empty() && !ctx.options.script_res_dir.is_empty()) {
			const String file_name = (built.class_name.is_empty() ? path.get_file().get_basename().validate_filename() : built.class_name.validate_filename()) + ".cs";
			built.absolute_path = ctx.options.script_dir.path_join(file_name);
			built.res_path = ctx.options.script_res_dir.path_join(file_name);
			Error err = ProjectImportUtils::ensure_dir(built.absolute_path.get_base_dir());
			if (err == OK) {
				err = ProjectImportUtils::write_text(built.absolute_path, converted.code);
			}
			if (err != OK) {
				ctx.warn(vformat("Could not write converted C# script for '%s'.", path), path);
				built.res_path = String();
			}
		}
		ctx.options.csharp_scripts[p_guid] = built;
		info = ctx.options.csharp_scripts.getptr(p_guid);
	}

	r_class_name = info->class_name;
	r_godot_base = info->godot_base;
	r_base_type = info->base_type.is_empty() ? String("Node") : info->base_type;

	if (info->editor_script || info->class_name.is_empty()) {
		return Ref<Script>();
	}
	if (ctx.options.direct_open) {
		// Source scripts live inside the Unity folder and are never modified or
		// compiled in place; the scene still carries serialized metadata.
		if (!ctx.csharp_direct_open_warned) {
			ctx.csharp_direct_open_warned = true;
			ctx.warn("C# scripts are kept as metadata when opening a Unity project in place; bake the project to run converted C# scripts.");
		}
		return Ref<Script>();
	}
	if (info->res_path.is_empty()) {
		return Ref<Script>();
	}

	if (const Ref<Script> *cached = ctx.csharp_script_cache.getptr(p_guid)) {
		return *cached;
	}
	Ref<UnityCSharpScriptProxy> proxy;
	proxy.instantiate();
	proxy->configure(info->class_name, info->base_type);
	proxy->set_path(info->res_path);
	ctx.csharp_script_cache[p_guid] = proxy;
	ctx.script_class_cache[p_guid] = info->class_name;
	ctx.script_base_cache[p_guid] = info->base_type;
	ctx.result->script_count++;
	return proxy;
}

Ref<Script> _get_script_gdscript(BuildContext &ctx, const String &p_guid, String &r_base_type, String &r_class_name) {
	r_base_type = String();
	r_class_name = String();
	if (p_guid.is_empty() || ctx.project.is_null()) {
		return Ref<GDScript>();
	}

	if (const Ref<GDScript> *cached = ctx.script_cache.getptr(p_guid)) {
		const String *base = ctx.script_base_cache.getptr(p_guid);
		if (base) {
			r_base_type = *base;
		}
		const String *cls = ctx.script_class_cache.getptr(p_guid);
		if (cls) {
			r_class_name = *cls;
		}
		return *cached;
	}

	const String path = ctx.project->get_path_for_guid(p_guid);
	if (path.is_empty() || path.get_extension().to_lower() != "cs") {
		return Ref<GDScript>();
	}
	if (ctx.options.script_dir.is_empty() || ctx.options.script_res_dir.is_empty()) {
		return Ref<GDScript>();
	}

	Error read_err = OK;
	const String source = FileAccess::get_file_as_string(path, &read_err);
	if (read_err != OK) {
		ctx.warn(vformat("Could not read C# script '%s'.", path), path);
		return Ref<GDScript>();
	}

	UnityScriptConverter::Result converted = UnityScriptConverter::convert(source, path.get_file().get_basename());
	// Rewrite constructs that only make sense inside the original project:
	// unknown base classes become Node3D and `class_name` is dropped to avoid
	// global name collisions between imported projects.
	const String base_type = UnityScriptConverter::sanitize(converted, true);
	String code = converted.code;
	r_base_type = base_type;

	Ref<GDScript> script;
#ifdef MODULE_GDSCRIPT_ENABLED
	const String file_name = _script_file_name(converted.class_name, p_guid);
	const String absolute = ctx.options.script_dir.path_join(file_name);
	const String res_path = ctx.options.script_res_dir.path_join(file_name);

	// Several scenes often use the same script. Reuse the already compiled
	// resource so packing/saving does not register a second GDScript at the
	// same path (and so shared behavior stays shared).
	if (ResourceCache::has(res_path)) {
		script = ResourceCache::get_ref(res_path);
	}

	if (script.is_null()) {
		// Validate before writing so unsupported C# constructs fall back to a
		// compiling stub without printing parser errors to the console.
		String validation_error;
		if (!UnityScriptConverter::is_valid_gdscript(code, &validation_error)) {
			String stub = UnityScriptConverter::make_stub(converted);
			String stub_error;
			if (!UnityScriptConverter::is_valid_gdscript(stub, &stub_error)) {
				stub = vformat("# Auto-converted from Unity C# by the Redot Unity importer.\nextends %s\n\nfunc _ready():\n\tpass\n", base_type);
				ctx.warn(vformat("Converted script '%s' did not compile (%s) and its stub was invalid (%s); wrote a minimal placeholder for '%s'. Port it manually.", res_path, validation_error, stub_error, path), path);
			} else {
				ctx.warn(vformat("Converted script '%s' did not compile (%s); a stub with the original fields was used. Port '%s' manually.", res_path, validation_error, path), path);
			}
			code = stub;
		}
		if (ProjectImportUtils::write_text(absolute, code) != OK) {
			ctx.warn(vformat("Could not write converted script for '%s'.", path), path);
			return Ref<GDScript>();
		}

		script.instantiate();
		script->set_path(res_path);
		script->set_source_code(code);
		if (script->reload(true) != OK) {
			// The C# converter is best-effort. Rather than losing the script
			// (and every exported value) keep a compiling stub and point at the
			// original file for a manual port.
			const String stub = UnityScriptConverter::make_stub(converted);
			ProjectImportUtils::write_text(absolute, stub);
			script->set_source_code(stub);
			if (script->reload(true) != OK) {
				ctx.warn(vformat("Converted script '%s' has errors; the node was created without it.", res_path), path);
				script = Ref<GDScript>();
			} else {
				ctx.warn(vformat("Converted script '%s' did not compile; a stub with the original fields was used. Port '%s' manually.", res_path, path), path);
			}
		}
	}
#else
	ctx.warn("GDScript support is disabled; C# scripts are not converted.");
#endif

	ctx.script_cache[p_guid] = script;
	ctx.script_class_cache[p_guid] = converted.class_name;
	ctx.script_base_cache[p_guid] = base_type;
	if (script.is_valid()) {
		ctx.result->script_count++;
	}
	return script;
}

Ref<Material> _get_material(BuildContext &ctx, const String &p_guid) {
	if (p_guid.is_empty() || ctx.project.is_null()) {
		return Ref<Material>();
	}
	if (const Ref<Material> *cached = ctx.material_cache.getptr(p_guid)) {
		return *cached;
	}
	const String path = ctx.project->get_path_for_guid(p_guid);
	if (path.is_empty() || path.get_extension().to_lower() != "mat") {
		return Ref<Material>();
	}

	// During direct-open the Unity asset is the source of truth and can be
	// referenced by its original path. When baking there is no `.mat` file in
	// the destination, so leave the material pathless and let the saved scene
	// embed it as a subresource.
	const bool direct_open = ctx.options.direct_open;
	const String localized = ctx.project->localize(path);

	Ref<Material> material;
	if (direct_open) {
		// Go through the resource cache so repeated loads (scenes and prefabs in
		// the same session) share one instance instead of re-registering a new
		// resource at a path that is already occupied.
		material = ResourceLoader::load(localized);
	}
	if (material.is_null()) {
		material = UnityMaterialBuilder::build_from_file(ctx.project, path, ctx.options.target_prefix, &ctx.result->warnings, ctx.options.direct_open);
		if (material.is_valid() && direct_open) {
			material->set_path(localized);
		}
	}
	ctx.material_cache[p_guid] = material;
	return material;
}

Ref<Mesh> _builtin_mesh(int64_t p_file_id) {
	switch (p_file_id) {
		case 10202: { // Cube.
			Ref<BoxMesh> mesh;
			mesh.instantiate();
			return mesh;
		}
		case 10206: { // Capsule.
			Ref<CapsuleMesh> mesh;
			mesh.instantiate();
			mesh->set_radius(0.5);
			mesh->set_height(2.0);
			return mesh;
		}
		case 10207: { // Sphere.
			Ref<SphereMesh> mesh;
			mesh.instantiate();
			mesh->set_radius(0.5);
			mesh->set_height(1.0);
			return mesh;
		}
		case 10208: { // Cylinder.
			Ref<CylinderMesh> mesh;
			mesh.instantiate();
			mesh->set_top_radius(0.5);
			mesh->set_bottom_radius(0.5);
			mesh->set_height(2.0);
			return mesh;
		}
		case 10209: { // Plane (10x10 units).
			Ref<PlaneMesh> mesh;
			mesh.instantiate();
			mesh->set_size(Vector2(10, 10));
			return mesh;
		}
		case 10210: { // Quad (1x1 unit).
			Ref<QuadMesh> mesh;
			mesh.instantiate();
			mesh->set_size(Vector2(1, 1));
			return mesh;
		}
		default:
			return Ref<Mesh>();
	}
}

Ref<Mesh> _get_mesh(BuildContext &ctx, const Variant &p_reference) {
	const int64_t file_id = UnityYaml::ref_file_id(p_reference);
	const String guid = UnityYaml::ref_guid(p_reference);

	if (guid.is_empty() || guid == "0000000000000000e000000000000000") {
		Ref<Mesh> mesh = _builtin_mesh(file_id);
		if (mesh.is_valid()) {
			return mesh;
		}
	}

	if (guid.is_empty() || ctx.project.is_null()) {
		return Ref<Mesh>();
	}
	if (const Ref<Mesh> *cached = ctx.mesh_cache.getptr(guid)) {
		return *cached;
	}

	const String path = ctx.project->get_path_for_guid(guid);
	Ref<Mesh> mesh;
	if (!path.is_empty()) {
		const String extension = path.get_extension().to_lower();
		if (extension == "fbx" || extension == "obj" || extension == "glb" || extension == "gltf" || extension == "blend" || extension == "dae") {
			// Model files are imported by the editor's import pipeline. That
			// only works while the Unity folder is the active resource root
			// (direct-open). During baking the model is copied and imported
			// when the destination project is opened.
			const bool direct_open = ctx.options.direct_open;
			if (!direct_open) {
				ctx.warn(vformat("Model '%s' will be imported when the destination project is opened; the scene references it by path.", path), path);
				ctx.mesh_cache[guid] = Ref<Mesh>();
				return Ref<Mesh>();
			}
			const Ref<Resource> resource = ResourceLoader::load(ctx.project->localize(path));
			if (resource.is_valid()) {
				if (Object::cast_to<Mesh>(resource.ptr())) {
					mesh = resource;
				} else if (Object::cast_to<PackedScene>(resource.ptr())) {
					Ref<PackedScene> scene = resource;
					Node *instance = scene->instantiate();
					if (instance) {
						MeshInstance3D *found = Object::cast_to<MeshInstance3D>(instance);
						if (!found) {
							_find_first_mesh(instance, found);
						}
						if (found) {
							mesh = found->get_mesh();
						}
						memdelete(instance);
					}
				}
			}
			if (mesh.is_null()) {
				ctx.warn(vformat("Mesh '%s' could not be loaded. Open the project once so the model is imported, then reload the scene.", ctx.project->localize(path)), path);
			}
		}
	}
	ctx.mesh_cache[guid] = mesh;
	return mesh;
}

} // namespace

// Recursively searches for the first MeshInstance3D. Kept outside the anonymous
// namespace helpers above because it is used before its definition.
void _find_first_mesh(Node *p_node, MeshInstance3D *&r_found);

void _find_first_mesh(Node *p_node, MeshInstance3D *&r_found) {
	if (r_found) {
		return;
	}
	MeshInstance3D *mesh_instance = Object::cast_to<MeshInstance3D>(p_node);
	if (mesh_instance && mesh_instance->get_mesh().is_valid()) {
		r_found = mesh_instance;
		return;
	}
	for (int i = 0; i < p_node->get_child_count(); i++) {
		_find_first_mesh(p_node->get_child(i), r_found);
		if (r_found) {
			return;
		}
	}
}

namespace {

class SceneWalker {
	BuildContext &ctx;
	DocumentSet &docs;
	HashMap<int64_t, Node *> nodes;
	Vector<PendingReference> pending;

public:
	SceneWalker(BuildContext &p_ctx, DocumentSet &p_docs) :
			ctx(p_ctx), docs(p_docs) {}

	const HashMap<int64_t, Node *> &get_nodes() const { return nodes; }
	Vector<PendingReference> &get_pending() { return pending; }

	void build_roots(Node *p_parent) {
		// Prefer Unity's explicit root order when present.
		Vector<int64_t> root_ids;
		for (const UnityYamlDocument &doc : docs.documents) {
			if (doc.class_id != 1660057539) {
				continue;
			}
			const Variant roots_value = doc.body.get("m_Roots", Variant());
			if (roots_value.get_type() != Variant::ARRAY) {
				continue;
			}
			const Array roots = roots_value;
			for (int i = 0; i < roots.size(); i++) {
				root_ids.push_back(UnityYaml::ref_file_id(roots[i]));
			}
		}
		if (root_ids.is_empty()) {
			for (const UnityYamlDocument &doc : docs.documents) {
				if (doc.class_id != UNITY_CLASS_TRANSFORM && doc.class_id != UNITY_CLASS_RECTTRANSFORM) {
					continue;
				}
				if (UnityYaml::ref_file_id(doc.body.get("m_Father", Variant())) == 0) {
					root_ids.push_back(doc.file_id);
				}
			}
		}

		for (int64_t transform_id : root_ids) {
			const UnityYamlDocument *transform = docs.find(transform_id);
			if (!transform) {
				continue;
			}
			const int64_t game_object = UnityYaml::ref_file_id(transform->body.get("m_GameObject", Variant()));
			if (game_object == 0) {
				continue;
			}
			build_game_object(game_object, p_parent);
		}
	}

	void build_prefab_instances(Node *p_parent) {
		for (const UnityYamlDocument &doc : docs.documents) {
			if (doc.class_id != UNITY_CLASS_PREFABINSTANCE) {
				continue;
			}
			// Legacy prefabs (Unity 5/2017) use a `Prefab` document with the same
			// class id to describe the prefab itself, not an instance inside it.
			if (doc.type_name != "PrefabInstance") {
				continue;
			}
			const Dictionary modification = doc.body.get("m_Modification", Dictionary());
			const int64_t parent_transform = UnityYaml::ref_file_id(modification.get("m_TransformParent", Variant()));
			Node *parent = p_parent;

			// Unity puts the PrefabInstance component on the instance's own
			// GameObject. That GameObject already has the placement transform and
			// the user-visible name, so expand the prefab underneath it instead
			// of creating a detached sibling at the scene root.
			const int64_t instance_object = UnityYaml::ref_file_id(doc.body.get("m_GameObject", Variant()));
			const Node *const *instance_node = instance_object != 0 ? nodes.getptr(instance_object) : nullptr;
			Node *instance = nullptr;
			if (instance_node && *instance_node) {
				instance = const_cast<Node *>(*instance_node);
				parent = instance;
			} else if (parent_transform != 0) {
				Node *const *found = nodes.getptr(parent_transform);
				if (found) {
					parent = *found;
				} else {
					ctx.warn("Prefab instance parent could not be resolved; the prefab was attached to the scene root.");
				}
			}
			const String source_guid = UnityYaml::ref_guid(doc.body.get("m_SourcePrefab", Variant()));
			build_prefab(source_guid, parent, modification, instance);
		}
	}

	void resolve_pending() {
		for (const PendingReference &reference : pending) {
			if (!reference.node) {
				continue;
			}
			Node **target = nodes.getptr(reference.target);
			if (!target || !*target) {
				continue;
			}
			if (reference.node == *target && !reference.csharp_metadata) {
				continue;
			}
			const NodePath path_to_target = reference.node->get_path_to(*target);
			if (reference.csharp_metadata) {
				Variant fields_variant = reference.node->get_meta("unity_fields", Dictionary());
				_set_nested_value(fields_variant, reference.path, 0, path_to_target);
				reference.node->set_meta("unity_fields", fields_variant);
			} else {
				reference.node->set(reference.field, path_to_target);
			}
		}
		pending.clear();
	}

	Node *build_game_object(int64_t p_game_object_id, Node *p_parent) {
		const UnityYamlDocument *game_object = docs.find(p_game_object_id);
		if (!game_object) {
			return nullptr;
		}

		const Dictionary body = game_object->body;
		const String object_name = body.get("m_Name", String("GameObject"));
		const bool active = UnityYaml::get_bool(body, "m_IsActive", true);

		// Discover the Transform and components first: they decide the node type.
		const UnityYamlDocument *transform = docs.find_class(p_game_object_id, UNITY_CLASS_TRANSFORM);
		if (!transform) {
			transform = docs.find_class(p_game_object_id, UNITY_CLASS_RECTTRANSFORM);
		}

		Vector<const UnityYamlDocument *> components;
		const Variant component_value = body.get("m_Component", Variant());
		if (component_value.get_type() == Variant::ARRAY) {
			const Array component_array = component_value;
			for (int i = 0; i < component_array.size(); i++) {
				if (component_array[i].get_type() != Variant::DICTIONARY) {
					continue;
				}
				const Dictionary entry = component_array[i];
				Variant reference = entry.get("component", Variant());
				if (reference.get_type() != Variant::DICTIONARY) {
					// Legacy Unity 5/2017 files key the component list by class id:
					// `- 4: {fileID: 400000}`.
					const Array keys = entry.keys();
					if (!keys.is_empty()) {
						reference = entry.get(keys[0], Variant());
					}
				}
				const int64_t id = UnityYaml::ref_file_id(reference);
				const UnityYamlDocument *component = docs.find(id);
				if (component) {
					components.push_back(component);
				}
			}
		}

		String node_type = transform && transform->class_id == UNITY_CLASS_RECTTRANSFORM ? "Control" : "Node3D";
		bool is_ui = node_type == "Control";
		bool has_rigidbody = false;
		bool has_character_controller = false;
		Ref<Script> attached_script;
		String attached_class_name;
		bool attached_is_csharp = false;
		String script_base;
		String ui_widget_type;
		int ui_widget_priority = 0;

		for (const UnityYamlDocument *component : components) {
			if (component->class_id == UNITY_CLASS_RIGIDBODY) {
				has_rigidbody = true;
			} else if (component->class_id == UNITY_CLASS_CHARACTERCONTROLLER) {
				has_character_controller = true;
			} else if (component->class_id == UNITY_CLASS_MONOBEHAVIOUR) {
				const String guid = UnityYaml::ref_guid(component->body.get("m_Script", Variant()));
				if (!guid.is_empty()) {
					if (ctx.options.script_target == UnityScriptTarget::GDSCRIPT) {
						String base;
						String cls;
						Ref<Script> script = _get_script_gdscript(ctx, guid, base, cls);
						if (script.is_valid()) {
							attached_script = script;
							attached_class_name = cls;
							script_base = base;
							if (ClassDB::class_exists(base) && _inherits_or_is(base, "Node")) {
								node_type = base;
								is_ui = _inherits_or_is(base, "Control");
							}
						}
					} else {
						String base_type;
						String godot_base;
						String cls;
						Ref<Script> script = _get_csharp_script(ctx, guid, base_type, godot_base, cls);
						if (!godot_base.is_empty() && ClassDB::class_exists(godot_base) && _inherits_or_is(godot_base, "Node")) {
							node_type = godot_base;
							is_ui = _inherits_or_is(godot_base, "Control");
						}
						if (script.is_valid()) {
							attached_script = script;
							attached_class_name = cls;
							attached_is_csharp = true;
							script_base = base_type;
						}
					}
				}
				if (is_ui) {
					// Unity UI components are MonoBehaviours from a package, so
					// they have no convertible script. Their serialized fields
					// still identify the concrete widget; pick the most specific
					// one when several components share a GameObject (e.g. an
					// Image that is also a Button).
					const Dictionary ui_body = component->body;
					String candidate;
					int candidate_priority = 0;
					if (ui_body.has("m_Content") && ui_body.has("m_Viewport") && (ui_body.has("m_Horizontal") || ui_body.has("m_Vertical"))) {
						candidate = "ScrollContainer";
						candidate_priority = 100;
					} else if (ui_body.has("m_Options") && ui_body.has("m_CaptionText")) {
						candidate = "OptionButton";
						candidate_priority = 95;
					} else if (ui_body.has("m_TextComponent") && (ui_body.has("m_CharacterLimit") || ui_body.has("m_ContentType") || ui_body.has("m_LineType") || ui_body.has("m_OnValueChanged"))) {
						candidate = "LineEdit";
						candidate_priority = 90;
					} else if (ui_body.has("m_FillRect") && ui_body.has("m_HandleRect") && (ui_body.has("m_MinValue") || ui_body.has("m_MaxValue"))) {
						candidate = "HSlider";
						candidate_priority = 85;
					} else if (ui_body.has("m_IsOn") && (ui_body.has("m_Graphic") || ui_body.has("m_ToggleTransition") || ui_body.has("m_Group"))) {
						candidate = "CheckBox";
						candidate_priority = 80;
					} else if (ui_body.has("m_OnClick") && (ui_body.has("m_Interactable") || ui_body.has("m_TargetGraphic") || ui_body.has("m_Transition"))) {
						candidate = "Button";
						candidate_priority = 75;
					} else if (ui_body.has("m_Text") && (ui_body.has("m_FontData") || ui_body.has("m_Font"))) {
						candidate = "Label";
						candidate_priority = 50;
					} else if (ui_body.has("m_text") || (ui_body.has("m_fontAsset") && ui_body.has("m_Text"))) {
						// TextMeshPro UGUI text.
						candidate = "Label";
						candidate_priority = 50;
					} else if (ui_body.has("m_Sprite") && (ui_body.has("m_Type") || ui_body.has("m_PreserveAspect") || ui_body.has("m_FillMethod"))) {
						const String sprite_guid = UnityYaml::ref_guid(ui_body.get("m_Sprite", Variant()));
						candidate = sprite_guid.is_empty() ? "ColorRect" : "TextureRect";
						candidate_priority = 40;
					} else if (ui_body.has("m_Texture") && ui_body.has("m_UVRect")) {
						const String texture_guid = UnityYaml::ref_guid(ui_body.get("m_Texture", Variant()));
						candidate = texture_guid.is_empty() ? "ColorRect" : "TextureRect";
						candidate_priority = 40;
					}
					if (candidate_priority > ui_widget_priority) {
						ui_widget_type = candidate;
						ui_widget_priority = candidate_priority;
					}
				}
			}
		}
		if (!ui_widget_type.is_empty() && node_type == "Control") {
			node_type = ui_widget_type;
		}

		if (has_rigidbody) {
			node_type = "RigidBody3D";
		} else if (has_character_controller) {
			node_type = "CharacterBody3D";
		}
		if (!ClassDB::class_exists(node_type)) {
			node_type = is_ui ? "Control" : "Node3D";
		}

		Object *instance = ClassDB::instantiate(node_type);
		Node *node = Object::cast_to<Node>(instance);
		if (!node) {
			if (instance) {
				memdelete(instance);
			}
			node = is_ui ? static_cast<Node *>(memnew(Control)) : static_cast<Node *>(memnew(Node3D));
		}

		node->set_name(_unique_name(p_parent, object_name));
		p_parent->add_child(node);
		node->set_owner(ctx.root);
		ctx.result->node_count++;

		nodes[p_game_object_id] = node;
		if (transform) {
			nodes[transform->file_id] = node;
			apply_transform(node, transform->body, is_ui);
		}

		if (!active && ctx.options.include_inactive) {
			Node3D *node_3d = Object::cast_to<Node3D>(node);
			if (node_3d) {
				node_3d->set_visible(false);
			} else {
				Control *control = Object::cast_to<Control>(node);
				if (control) {
					control->set_visible(false);
				}
			}
		}

		if (attached_script.is_valid()) {
			node->set_script(attached_script);
			if (attached_is_csharp && !attached_class_name.is_empty()) {
				node->set_meta("unity_class", attached_class_name);
			}
		}

		// Components.
		const UnityYamlDocument *mesh_filter = nullptr;
		const UnityYamlDocument *mesh_renderer = nullptr;
		const UnityYamlDocument *mesh_collider = nullptr;
		for (const UnityYamlDocument *component : components) {
			switch (component->class_id) {
				case UNITY_CLASS_MESHFILTER:
					mesh_filter = component;
					break;
				case UNITY_CLASS_MESHRENDERER:
				case UNITY_CLASS_SKINNEDMESHRENDERER:
					mesh_renderer = component;
					break;
				case UNITY_CLASS_MONOBEHAVIOUR:
					apply_monobehaviour(ctx, node, component, pending);
					apply_ui_component(ctx, node, component);
					break;
				case UNITY_CLASS_CANVAS:
					if (Control *canvas = Object::cast_to<Control>(node)) {
						canvas->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
					}
					break;
				case UNITY_CLASS_CAMERA:
					add_camera(ctx, node, component);
					break;
				case UNITY_CLASS_LIGHT:
					add_light(ctx, node, component);
					break;
				case UNITY_CLASS_BOXCOLLIDER:
				case UNITY_CLASS_SPHERECOLLIDER:
				case UNITY_CLASS_CAPSULECOLLIDER:
					add_collider(ctx, node, component);
					break;
				case UNITY_CLASS_MESHCOLLIDER:
					mesh_collider = component;
					break;
				case UNITY_CLASS_CHARACTERCONTROLLER:
					add_character_controller(ctx, node, component);
					break;
				case UNITY_CLASS_RIGIDBODY:
					configure_rigidbody(node, component);
					break;
				case UNITY_CLASS_AUDIOSOURCE:
					add_audio_source(ctx, node, component);
					break;
				case UNITY_CLASS_SPRITERENDERER:
					add_sprite(ctx, node, component);
					break;
				case UNITY_CLASS_ANIMATOR:
					add_animator(ctx, node, component);
					break;
				case UNITY_CLASS_PARTICLESYSTEM:
					add_particle_system(ctx, node, component);
					break;
				case UNITY_CLASS_HINGEJOINT:
				case UNITY_CLASS_SPRINGJOINT:
				case UNITY_CLASS_FIXEDJOINT:
				case UNITY_CLASS_CHARACTERJOINT:
				case UNITY_CLASS_CONFIGURABLEJOINT:
					ctx.warn(vformat("'%s' uses a Unity joint; joints are not converted automatically.", object_name));
					break;
				case UNITY_CLASS_AUDIOLISTENER:
					break; // The active Camera3D acts as the listener.
				case UNITY_CLASS_TRANSFORM:
				case UNITY_CLASS_RECTTRANSFORM:
					break;
				default:
					break;
			}
		}

		if (mesh_filter || mesh_renderer) {
			add_mesh(ctx, node, mesh_filter, mesh_renderer, object_name);
		}
		if (mesh_collider) {
			add_mesh_collider(ctx, node, mesh_filter, mesh_collider);
		}

		// Children.
		if (transform) {
			const Variant children_value = transform->body.get("m_Children", Variant());
			if (children_value.get_type() == Variant::ARRAY) {
				const Array children = children_value;
				for (int i = 0; i < children.size(); i++) {
					const int64_t child_transform = UnityYaml::ref_file_id(children[i]);
					const UnityYamlDocument *child_doc = docs.find(child_transform);
					if (!child_doc) {
						continue;
					}
					const int64_t child_game_object = UnityYaml::ref_file_id(child_doc->body.get("m_GameObject", Variant()));
					if (child_game_object != 0) {
						build_game_object(child_game_object, node);
					}
				}
			}
		}

		return node;
	}

private:
	void apply_transform(Node *p_node, const Dictionary &p_body, bool p_is_ui) {
		if (p_is_ui) {
			Control *control = Object::cast_to<Control>(p_node);
			if (!control) {
				return;
			}
			const Vector2 anchor_min = Vector2(
					UnityYaml::get_vector3(p_body, "m_AnchorMin", Vector3(0, 0, 0)).x,
					UnityYaml::get_vector3(p_body, "m_AnchorMin", Vector3(0, 0, 0)).y);
			const Vector2 anchor_max = Vector2(
					UnityYaml::get_vector3(p_body, "m_AnchorMax", Vector3(1, 1, 0)).x,
					UnityYaml::get_vector3(p_body, "m_AnchorMax", Vector3(1, 1, 0)).y);
			const Vector2 pivot = Vector2(
					UnityYaml::get_vector3(p_body, "m_Pivot", Vector3(0.5, 0.5, 0)).x,
					UnityYaml::get_vector3(p_body, "m_Pivot", Vector3(0.5, 0.5, 0)).y);
			const Vector2 anchored = Vector2(
					UnityYaml::get_vector3(p_body, "m_AnchoredPosition", Vector3()).x,
					UnityYaml::get_vector3(p_body, "m_AnchoredPosition", Vector3()).y);
			const Vector2 size_delta = Vector2(
					UnityYaml::get_vector3(p_body, "m_SizeDelta", Vector3()).x,
					UnityYaml::get_vector3(p_body, "m_SizeDelta", Vector3()).y);

			// A Canvas root has no Control parent; fall back to a sensible
			// reference resolution so child anchoring still lands somewhere.
			Vector2 parent_size(1920, 1080);
			if (Control *parent = control->get_parent_control()) {
				const Vector2 parent_rect = parent->get_size();
				if (parent_rect.x > 0.5 && parent_rect.y > 0.5) {
					parent_size = parent_rect;
				}
			}

			Vector2 size = size_delta.abs();
			if (!Math::is_equal_approx(anchor_min.x, anchor_max.x)) {
				size.x = Math::abs(parent_size.x * (anchor_max.x - anchor_min.x) + size_delta.x);
			}
			if (!Math::is_equal_approx(anchor_min.y, anchor_max.y)) {
				size.y = Math::abs(parent_size.y * (anchor_max.y - anchor_min.y) + size_delta.y);
			}
			control->set_size(size);
			control->set_pivot_offset(Vector2(pivot.x * size.x, (1.0 - pivot.y) * size.y));

			// Unity anchors are measured from the bottom-left; Godot measures
			// from the top-left, so the vertical axis is flipped.
			const Vector2 anchor_point(anchor_min.x * parent_size.x, (1.0 - anchor_max.y) * parent_size.y);
			control->set_position(anchor_point + Vector2(anchored.x, -anchored.y) - control->get_pivot_offset());

			const Vector3 scale = UnityYaml::get_vector3(p_body, "m_LocalScale", Vector3(1, 1, 1));
			control->set_scale(Vector2(scale.x, scale.y));
			return;
		}

		Node3D *node = Object::cast_to<Node3D>(p_node);
		if (!node) {
			return;
		}
		node->set_position(_unity_position(p_body, "m_LocalPosition"));
		node->set_quaternion(_unity_rotation(p_body, "m_LocalRotation"));
		node->set_scale(UnityYaml::get_vector3(p_body, "m_LocalScale", Vector3(1, 1, 1)));
	}

	void apply_monobehaviour(BuildContext &p_ctx, Node *p_node, const UnityYamlDocument *p_component, Vector<PendingReference> &r_pending) {
		const Dictionary body = p_component->body;
		if (p_ctx.options.script_target == UnityScriptTarget::CSHARP) {
			const String guid = UnityYaml::ref_guid(body.get("m_Script", Variant()));
			const UnityScriptInfo *info = p_ctx.options.csharp_scripts.getptr(guid);
			if (!info || info->editor_script || info->class_name.is_empty()) {
				return;
			}
			Dictionary fields = p_node->has_meta("unity_fields") ? Dictionary(p_node->get_meta("unity_fields")) : Dictionary();
			const Array keys = body.keys();
			for (int i = 0; i < keys.size(); i++) {
				const String key = keys[i];
				if (key.begins_with("m_") || key == "serializedVersion") {
					continue;
				}
				Vector<Variant> path;
				path.push_back(key);
				fields[key] = _convert_serialized_value(p_ctx, body[key], docs, key, p_node, r_pending, path, true);
			}
			p_node->set_meta("unity_fields", fields);
			return;
		}
		const Array keys = body.keys();
		for (int i = 0; i < keys.size(); i++) {
			const String key = keys[i];
			if (key.begins_with("m_") || key == "serializedVersion") {
				continue;
			}
			Variant value = _convert_serialized_value(p_ctx, body[key], docs, key, p_node, r_pending);
			if (value.get_type() != Variant::NIL) {
				p_node->set(key, value);
			}
		}
	}

	void apply_ui_component(BuildContext &p_ctx, Node *p_node, const UnityYamlDocument *p_component) {
		const Dictionary body = p_component->body;
		const Color color = UnityYaml::get_color(body, "m_Color", Color(1, 1, 1, 1));

		if (TextureRect *texture_rect = Object::cast_to<TextureRect>(p_node)) {
			const String sprite_guid = UnityYaml::ref_guid(body.get("m_Sprite", Variant()));
			const String texture_guid = UnityYaml::ref_guid(body.get("m_Texture", Variant()));
			const Variant texture = _load_asset_reference(p_ctx, sprite_guid.is_empty() ? texture_guid : sprite_guid);
			Object *object = texture;
			Texture2D *texture_ptr = Object::cast_to<Texture2D>(object);
			if (texture_ptr) {
				texture_rect->set_texture(Ref<Texture2D>(texture_ptr));
			}
			if (UnityYaml::get_bool(body, "m_PreserveAspect", false)) {
				texture_rect->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
			}
			texture_rect->set_modulate(color);
		} else if (ColorRect *color_rect = Object::cast_to<ColorRect>(p_node)) {
			color_rect->set_color(color);
		} else if (Label *label = Object::cast_to<Label>(p_node)) {
			const String text = body.has("m_Text") ? String(body.get("m_Text", String())) : String(body.get("m_text", String()));
			label->set_text(text);
			const Color text_color = body.has("m_fontColor") ? UnityYaml::get_color(body, "m_fontColor", color) : color;
			label->add_theme_color_override("font_color", text_color);

			const Variant font_data_value = body.get("m_FontData", Variant());
			int font_size = 14;
			bool has_font_data = false;
			if (font_data_value.get_type() == Variant::DICTIONARY) {
				has_font_data = true;
				const Dictionary font_data = font_data_value;
				font_size = MAX(1, (int)UnityYaml::get_int(font_data, "m_FontSize", 14));
				label->add_theme_font_size_override("font_size", font_size);
				const String font_guid = UnityYaml::ref_guid(font_data.get("m_Font", Variant()));
				if (!font_guid.is_empty()) {
					const Variant font_value = _load_asset_reference(p_ctx, font_guid);
					Object *font_object = font_value;
					Font *font = Object::cast_to<Font>(font_object);
					if (font) {
						label->add_theme_font_override("font", Ref<Font>(font));
					}
				}
				const int alignment = (int)UnityYaml::get_int(font_data, "m_Alignment", 0);
				// Unity TextAnchor: 0-2 top, 3-5 middle, 6-8 bottom; the
				// remainder picks left/center/right.
				const int horizontal = alignment % 3;
				label->set_horizontal_alignment(horizontal == 1 ? HORIZONTAL_ALIGNMENT_CENTER : (horizontal == 2 ? HORIZONTAL_ALIGNMENT_RIGHT : HORIZONTAL_ALIGNMENT_LEFT));
				const int vertical = alignment / 3;
				label->set_vertical_alignment(vertical == 1 ? VERTICAL_ALIGNMENT_CENTER : (vertical == 2 ? VERTICAL_ALIGNMENT_BOTTOM : VERTICAL_ALIGNMENT_TOP));
			}
			if (!has_font_data && body.has("m_fontSize")) {
				font_size = MAX(1, (int)UnityYaml::get_number(body, "m_fontSize", 14.0));
				label->add_theme_font_size_override("font_size", font_size);
			}
			if (body.has("m_HorizontalAlignment")) {
				const int alignment = (int)UnityYaml::get_int(body, "m_HorizontalAlignment", 0);
				label->set_horizontal_alignment(alignment == 2 ? HORIZONTAL_ALIGNMENT_CENTER : (alignment == 4 ? HORIZONTAL_ALIGNMENT_RIGHT : HORIZONTAL_ALIGNMENT_LEFT));
			}
		} else if (Button *button = Object::cast_to<Button>(p_node)) {
			button->set_disabled(!UnityYaml::get_bool(body, "m_Interactable", true));
		} else if (CheckBox *check_box = Object::cast_to<CheckBox>(p_node)) {
			check_box->set_pressed_no_signal(UnityYaml::get_bool(body, "m_IsOn", false));
			check_box->set_disabled(!UnityYaml::get_bool(body, "m_Interactable", true));
			check_box->set_modulate(color);
		} else if (Slider *slider = Object::cast_to<Slider>(p_node)) {
			slider->set_min(UnityYaml::get_number(body, "m_MinValue", 0.0));
			slider->set_max(MAX(slider->get_min() + 0.0001, UnityYaml::get_number(body, "m_MaxValue", 1.0)));
			slider->set_step(UnityYaml::get_bool(body, "m_WholeNumbers", false) ? 1.0 : 0.0);
			slider->set_value(UnityYaml::get_number(body, "m_Value", 0.0));
			slider->set_editable(UnityYaml::get_bool(body, "m_Interactable", true));
		} else if (LineEdit *line_edit = Object::cast_to<LineEdit>(p_node)) {
			line_edit->set_text(body.get("m_Text", String()));
			const int limit = (int)UnityYaml::get_int(body, "m_CharacterLimit", 0);
			if (limit > 0) {
				line_edit->set_max_length(limit);
			}
			line_edit->set_editable(UnityYaml::get_bool(body, "m_Interactable", true));
		} else if (OptionButton *option_button = Object::cast_to<OptionButton>(p_node)) {
			const Variant options_value = body.get("m_Options", Variant());
			if (options_value.get_type() == Variant::ARRAY) {
				const Array options = options_value;
				for (int i = 0; i < options.size(); i++) {
					if (options[i].get_type() == Variant::DICTIONARY) {
						const Dictionary option = options[i];
						option_button->add_item(String(option.get("m_Text", String())));
					} else {
						option_button->add_item(String(options[i]));
					}
				}
			}
			if (option_button->get_item_count() > 0) {
				const int selected = CLAMP((int)UnityYaml::get_int(body, "m_Value", 0), 0, option_button->get_item_count() - 1);
				option_button->select(selected);
			}
			option_button->set_disabled(!UnityYaml::get_bool(body, "m_Interactable", true));
		} else if (ScrollContainer *scroll = Object::cast_to<ScrollContainer>(p_node)) {
			scroll->set_horizontal_scroll_mode(UnityYaml::get_bool(body, "m_Horizontal", true) ? ScrollContainer::SCROLL_MODE_AUTO : ScrollContainer::SCROLL_MODE_DISABLED);
			scroll->set_vertical_scroll_mode(UnityYaml::get_bool(body, "m_Vertical", true) ? ScrollContainer::SCROLL_MODE_AUTO : ScrollContainer::SCROLL_MODE_DISABLED);
		}

		if (Control *control = Object::cast_to<Control>(p_node)) {
			if (body.has("m_Alpha") && body.has("m_BlocksRaycasts")) {
				const double alpha = CLAMP(UnityYaml::get_number(body, "m_Alpha", 1.0), 0.0, 1.0);
				Color modulate = control->get_modulate();
				modulate.a = (float)alpha;
				control->set_modulate(modulate);
				if (!UnityYaml::get_bool(body, "m_BlocksRaycasts", true)) {
					control->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
				}
			}
		}
	}

	void add_camera(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		const Dictionary body = p_component->body;
		Camera3D *camera = memnew(Camera3D);
		camera->set_name(_unique_name(p_parent, "Camera"));
		p_parent->add_child(camera);
		camera->set_owner(ctx.root);
		camera->set_quaternion(_local_flip());

		camera->set_fov(UnityYaml::get_number(body, "m_FieldOfView", 60.0));
		camera->set_near(UnityYaml::get_number(body, "m_NearClipPlane", 0.3));
		camera->set_far(UnityYaml::get_number(body, "m_FarClipPlane", 1000.0));
		const bool orthographic = UnityYaml::get_bool(body, "m_Orthographic", false);
		if (orthographic) {
			camera->set_projection(Camera3D::PROJECTION_ORTHOGONAL);
			camera->set_size(UnityYaml::get_number(body, "m_OrthographicSize", 5.0) * 2.0);
		}
		if (UnityYaml::get_bool(body, "m_Enabled", true) && !ctx.has_current_camera) {
			// Unity has one active camera at a time; make the first enabled
			// camera current instead of letting the last one win.
			camera->set_current(true);
			ctx.has_current_camera = true;
		}
		ctx.result->node_count++;
	}

	void add_light(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		const Dictionary body = p_component->body;
		const int type = (int)UnityYaml::get_int(body, "m_Type", 1);

		Light3D *light = nullptr;
		if (type == 0) {
			SpotLight3D *spot = memnew(SpotLight3D);
			spot->set_param(Light3D::PARAM_SPOT_ANGLE, UnityYaml::get_number(body, "m_SpotAngle", 30.0) * 0.5);
			spot->set_param(Light3D::PARAM_SPOT_ATTENUATION, 0.5);
			light = spot;
		} else if (type == 1) {
			light = memnew(DirectionalLight3D);
		} else {
			light = memnew(OmniLight3D);
			if (type == 3) {
				ctx.warn("Unity area lights are approximated with an OmniLight3D.");
			}
		}

		light->set_name(_unique_name(p_parent, "Light"));
		p_parent->add_child(light);
		light->set_owner(ctx.root);
		light->set_quaternion(_local_flip());

		light->set_color(UnityYaml::get_color(body, "m_Color", Color(1, 1, 1)));
		light->set_param(Light3D::PARAM_ENERGY, MAX(0.0, UnityYaml::get_number(body, "m_Intensity", 1.0)));
		light->set_param(Light3D::PARAM_RANGE, UnityYaml::get_number(body, "m_Range", 10.0));
		const Variant shadows = body.get("m_Shadows", Variant());
		bool shadow_enabled = true;
		if (shadows.get_type() == Variant::DICTIONARY) {
			const Dictionary shadow_dict = shadows;
			shadow_enabled = UnityYaml::get_int(shadow_dict, "m_Type", 1) != 0;
		}
		light->set_shadow(shadow_enabled);
		ctx.result->node_count++;
	}

	void add_collider(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		const Dictionary body = p_component->body;
		CollisionShape3D *shape_node = memnew(CollisionShape3D);
		shape_node->set_name(_unique_name(p_parent, "Collider"));
		p_parent->add_child(shape_node);
		shape_node->set_owner(ctx.root);
		shape_node->set_position(_unity_position(body, "m_Center"));

		if (p_component->class_id == UNITY_CLASS_BOXCOLLIDER) {
			Ref<BoxShape3D> shape;
			shape.instantiate();
			shape->set_size(UnityYaml::get_vector3(body, "m_Size", Vector3(1, 1, 1)));
			shape_node->set_shape(shape);
		} else if (p_component->class_id == UNITY_CLASS_SPHERECOLLIDER) {
			Ref<SphereShape3D> shape;
			shape.instantiate();
			shape->set_radius(UnityYaml::get_number(body, "m_Radius", 0.5));
			shape_node->set_shape(shape);
		} else {
			Ref<CapsuleShape3D> shape;
			shape.instantiate();
			shape->set_radius(UnityYaml::get_number(body, "m_Radius", 0.5));
			shape->set_height(UnityYaml::get_number(body, "m_Height", 2.0));
			shape_node->set_shape(shape);
			const int direction = (int)UnityYaml::get_int(body, "m_Direction", 1);
			if (direction == 0) {
				shape_node->set_rotation(Vector3(0, 0, Math::PI * 0.5));
			} else if (direction == 2) {
				shape_node->set_rotation(Vector3(Math::PI * 0.5, 0, 0));
			}
		}
		ctx.result->node_count++;
	}

	void configure_rigidbody(Node *p_node, const UnityYamlDocument *p_component) {
		RigidBody3D *body = Object::cast_to<RigidBody3D>(p_node);
		if (!body) {
			return;
		}
		const Dictionary data = p_component->body;
		body->set_mass(UnityYaml::get_number(data, "m_Mass", 1.0));
		body->set_linear_damp(UnityYaml::get_number(data, "m_Drag", 0.0));
		body->set_angular_damp(UnityYaml::get_number(data, "m_AngularDrag", 0.05));
		body->set_gravity_scale(UnityYaml::get_bool(data, "m_UseGravity", true) ? 1.0 : 0.0);
		if (UnityYaml::get_bool(data, "m_IsKinematic", false)) {
			body->set_freeze_enabled(true);
			body->set_freeze_mode(RigidBody3D::FREEZE_MODE_KINEMATIC);
		}
	}

	void add_mesh(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_filter, const UnityYamlDocument *p_renderer, const String &p_object_name) {
		Ref<Mesh> mesh;
		if (p_filter) {
			mesh = _get_mesh(p_ctx, p_filter->body.get("m_Mesh", Variant()));
		}
		if (mesh.is_null() && p_renderer) {
			// SkinnedMeshRenderer stores its mesh on the renderer instead of a
			// separate MeshFilter.
			mesh = _get_mesh(p_ctx, p_renderer->body.get("m_Mesh", Variant()));
		}

		MeshInstance3D *instance = memnew(MeshInstance3D);
		instance->set_name(_unique_name(p_parent, "Mesh"));
		p_parent->add_child(instance);
		instance->set_owner(ctx.root);
		instance->set_mesh(mesh);

		if (p_renderer) {
			const Variant materials_value = p_renderer->body.get("m_Materials", Variant());
			if (materials_value.get_type() == Variant::ARRAY) {
				const Array materials = materials_value;
				for (int i = 0; i < materials.size(); i++) {
					const String guid = UnityYaml::ref_guid(materials[i]);
					const Ref<Material> material = _get_material(p_ctx, guid);
					if (material.is_valid() && mesh.is_valid() && i < mesh->get_surface_count()) {
						instance->set_surface_override_material(i, material);
					}
				}
			}
			if (!UnityYaml::get_bool(p_renderer->body, "m_Enabled", true)) {
				instance->set_visible(false);
			}
		}
		if (mesh.is_null()) {
			Variant mesh_reference;
			if (p_filter) {
				mesh_reference = p_filter->body.get("m_Mesh", Variant());
			} else if (p_renderer) {
				mesh_reference = p_renderer->body.get("m_Mesh", Variant());
			}
			const String mesh_guid = UnityYaml::ref_guid(mesh_reference);
			if (!mesh_guid.is_empty() && p_ctx.project.is_valid()) {
				const String mesh_path = p_ctx.project->get_path_for_guid(mesh_guid);
				if (!mesh_path.is_empty()) {
					instance->set_meta("unity_mesh_path", p_ctx.project->localize(mesh_path));
				}
			}
			ctx.warn(vformat("'%s' has a MeshRenderer but no loadable mesh.", p_object_name));
		}
		ctx.result->node_count++;
	}

	void add_mesh_collider(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_filter, const UnityYamlDocument *p_collider) {
		Ref<Mesh> mesh;
		if (p_filter) {
			mesh = _get_mesh(p_ctx, p_filter->body.get("m_Mesh", Variant()));
		}
		if (mesh.is_null()) {
			ctx.warn("A MeshCollider has no loadable mesh; add a collision shape manually.");
			return;
		}

		const bool convex = UnityYaml::get_bool(p_collider->body, "m_Convex", false);
		Ref<Shape3D> shape = convex ? Ref<Shape3D>(mesh->create_convex_shape()) : Ref<Shape3D>(mesh->create_trimesh_shape());
		if (shape.is_null()) {
			ctx.warn("A MeshCollider mesh could not be converted into a collision shape.");
			return;
		}

		CollisionShape3D *shape_node = memnew(CollisionShape3D);
		shape_node->set_name(_unique_name(p_parent, "MeshCollider"));
		p_parent->add_child(shape_node);
		shape_node->set_owner(ctx.root);
		shape_node->set_shape(shape);
		ctx.result->node_count++;
	}

	void add_character_controller(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		CharacterBody3D *body = Object::cast_to<CharacterBody3D>(p_parent);
		if (!body) {
			// A Rigidbody wins over the CharacterController, mirroring Unity where
			// both cannot drive the same object.
			return;
		}
		const Dictionary data = p_component->body;
		body->set_floor_max_angle(Math::deg_to_rad(UnityYaml::get_number(data, "m_SlopeLimit", 45.0)));

		const double radius = MAX(0.0, UnityYaml::get_number(data, "m_Radius", 0.5));
		const double height = MAX(UnityYaml::get_number(data, "m_Height", 2.0), radius * 2.0);
		Ref<CapsuleShape3D> shape;
		shape.instantiate();
		shape->set_radius(radius);
		shape->set_height(height);

		CollisionShape3D *shape_node = memnew(CollisionShape3D);
		shape_node->set_name(_unique_name(p_parent, "CharacterShape"));
		p_parent->add_child(shape_node);
		shape_node->set_owner(ctx.root);
		shape_node->set_shape(shape);
		shape_node->set_position(_unity_position(data, "m_Center"));
		ctx.result->node_count++;
	}

	void add_audio_source(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		const Dictionary body = p_component->body;
		const String guid = UnityYaml::ref_guid(body.get("m_audioClip", Variant()));
		Ref<AudioStream> stream;
		if (!guid.is_empty() && ctx.project.is_valid()) {
			const Variant loaded = _load_asset_reference(ctx, guid);
			if (loaded.get_type() == Variant::OBJECT) {
				stream = loaded;
			}
		}

		const double spatial = UnityYaml::get_number(body, "m_SpatialBlend", 1.0);
		Node *player = nullptr;
		if (spatial < 0.5) {
			AudioStreamPlayer *audio = memnew(AudioStreamPlayer);
			audio->set_stream(stream);
			audio->set_volume_db(Math::linear_to_db(UnityYaml::get_number(body, "m_Volume", 1.0)));
			audio->set_autoplay(UnityYaml::get_bool(body, "m_PlayOnAwake", true));
			player = audio;
		} else {
			AudioStreamPlayer3D *audio = memnew(AudioStreamPlayer3D);
			audio->set_stream(stream);
			audio->set_volume_db(Math::linear_to_db(UnityYaml::get_number(body, "m_Volume", 1.0)));
			audio->set_max_distance(UnityYaml::get_number(body, "m_MaxDistance", 500.0));
			audio->set_autoplay(UnityYaml::get_bool(body, "m_PlayOnAwake", true));
			player = audio;
		}
		player->set_name(_unique_name(p_parent, "Audio"));
		p_parent->add_child(player);
		player->set_owner(ctx.root);
		if (stream.is_null() && !guid.is_empty()) {
			ctx.warn("An AudioSource clip could not be loaded.");
		}
		ctx.result->node_count++;
	}

	void add_sprite(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		const Dictionary body = p_component->body;
		Sprite3D *sprite = memnew(Sprite3D);
		sprite->set_name(_unique_name(p_parent, "Sprite"));
		p_parent->add_child(sprite);
		sprite->set_owner(ctx.root);

		const String guid = UnityYaml::ref_guid(body.get("m_Sprite", Variant()));
		if (!guid.is_empty() && ctx.project.is_valid()) {
			const String path = ctx.project->get_path_for_guid(guid);
			if (!path.is_empty()) {
				Ref<Texture2D> texture;
				if (ctx.options.direct_open) {
					const Ref<Resource> resource = ResourceLoader::load(ctx.project->localize(path));
					if (resource.is_valid() && Object::cast_to<Texture2D>(resource.ptr())) {
						texture = resource;
					}
				} else {
					const Variant loaded = _load_asset_reference(ctx, guid);
					if (loaded.get_type() == Variant::OBJECT) {
						texture = loaded;
					}
				}
				if (texture.is_valid()) {
					sprite->set_texture(texture);
				}
			}
		}
		sprite->set_modulate(UnityYaml::get_color(body, "m_Color", Color(1, 1, 1)));
		sprite->set_flip_h(UnityYaml::get_bool(body, "m_FlipX", false));
		sprite->set_flip_v(UnityYaml::get_bool(body, "m_FlipY", false));
		sprite->set_pixel_size(0.01);
		ctx.result->node_count++;
	}

	void add_animator(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		AnimationPlayer *player = memnew(AnimationPlayer);
		player->set_name(_unique_name(p_parent, "AnimationPlayer"));
		p_parent->add_child(player);
		player->set_owner(ctx.root);
		ctx.result->node_count++;

		const String guid = UnityYaml::ref_guid(p_component->body.get("m_Controller", Variant()));
		if (guid.is_empty() || ctx.project.is_null()) {
			return;
		}
		const String controller_path = ctx.project->get_path_for_guid(guid);
		if (controller_path.is_empty()) {
			ctx.warn("The Animator references a controller that is not in the project; an empty AnimationPlayer was added.");
			return;
		}
		const String extension = controller_path.get_extension().to_lower();
		if (extension == "overridecontroller") {
			ctx.warn("Unity Animator override controllers are not converted; an empty AnimationPlayer was added.", controller_path);
			return;
		}
		if (extension != "controller") {
			ctx.warn("The Animator controller format is not recognized; an empty AnimationPlayer was added.", controller_path);
			return;
		}

		const UnityAnimationConverter::ControllerResult controller = UnityAnimationConverter::convert_controller(controller_path);
		for (const String &warning : controller.warnings) {
			ctx.warn(warning, controller_path);
		}

		if (!controller.clips.is_empty()) {
			Ref<AnimationLibrary> library;
			if (player->has_animation_library(StringName(""))) {
				library = player->get_animation_library(StringName(""));
			}
			if (library.is_null()) {
				library.instantiate();
				player->add_animation_library(StringName(""), library);
			}
			for (const KeyValue<String, String> &entry : controller.clips) {
				const String clip_path = ctx.project->get_path_for_guid(entry.value);
				if (clip_path.is_empty()) {
					ctx.warn(vformat("Animation clip '%s' is referenced by the controller but missing from the project.", entry.key), controller_path);
					continue;
				}
				const UnityAnimationConverter::Result clip = UnityAnimationConverter::convert_clip(clip_path);
				for (const String &warning : clip.warnings) {
					ctx.warn(warning, clip_path);
				}
				if (clip.animation.is_valid() && clip.track_count > 0) {
					library->add_animation(entry.key, clip.animation);
				}
			}
		}

		if (controller.state_machine.is_null()) {
			ctx.warn("The Unity Animator controller could not be converted; an empty AnimationPlayer was added.", controller_path);
			return;
		}

		AnimationTree *tree = memnew(AnimationTree);
		tree->set_name(_unique_name(p_parent, "AnimationTree"));
		p_parent->add_child(tree);
		tree->set_owner(ctx.root);
		tree->set_animation_player(NodePath("../" + String(player->get_name())));
		tree->set_root_animation_node(controller.state_machine);
		tree->set_active(true);
		ctx.result->node_count++;
	}

	void add_particle_system(BuildContext &p_ctx, Node *p_parent, const UnityYamlDocument *p_component) {
		const Dictionary body = p_component->body;
		const Dictionary initial = body.get("InitialModule", Dictionary());
		const Dictionary shape = body.get("ShapeModule", Dictionary());

		GPUParticles3D *particles = memnew(GPUParticles3D);
		particles->set_name(_unique_name(p_parent, "Particles"));
		p_parent->add_child(particles);
		particles->set_owner(ctx.root);

		const int amount = MAX(1, (int)_particle_scalar(initial, "maxNumParticles", 1000));
		const double lifetime = MAX(0.05, _particle_scalar(initial, "startLifetime", 5.0));
		const double speed = _particle_scalar(initial, "startSpeed", 5.0);
		const double size = MAX(0.001, _particle_scalar(initial, "startSize", 1.0));
		const double gravity = _particle_scalar(initial, "gravityModifier", 0.0);
		const Color color = _particle_color(initial, "startColor", Color(1, 1, 1));

		particles->set_amount(amount);
		particles->set_lifetime(lifetime);
		particles->set_one_shot(!UnityYaml::get_bool(body, "looping", true));

		Ref<ParticleProcessMaterial> process;
		process.instantiate();
		process->set_gravity(Vector3(0, -9.81 * gravity, 0));
		process->set_param_min(ParticleProcessMaterial::PARAM_INITIAL_LINEAR_VELOCITY, speed);
		process->set_param_max(ParticleProcessMaterial::PARAM_INITIAL_LINEAR_VELOCITY, speed);
		process->set_param_min(ParticleProcessMaterial::PARAM_SCALE, size);
		process->set_param_max(ParticleProcessMaterial::PARAM_SCALE, size);
		process->set_color(color);

		// Unity's shape module stores a radius for sphere/cones and a scale for
		// boxes. A sphere around the origin is a reasonable approximation.
		double emission_radius = _particle_scalar(shape, "radius", 0.0);
		if (emission_radius > 0.0) {
			process->set_emission_shape(ParticleProcessMaterial::EMISSION_SHAPE_SPHERE);
			process->set_emission_sphere_radius(emission_radius);
		} else {
			process->set_emission_shape(ParticleProcessMaterial::EMISSION_SHAPE_POINT);
		}
		particles->set_process_material(process);

		// GPUParticles3D needs a draw mesh; a camera-facing quad with a simple
		// unshaded material keeps the effect visible without extra assets.
		Ref<QuadMesh> quad;
		quad.instantiate();
		quad->set_size(Vector2(size, size));
		Ref<StandardMaterial3D> particle_material;
		particle_material.instantiate();
		particle_material->set_shading_mode(BaseMaterial3D::SHADING_MODE_UNSHADED);
		particle_material->set_transparency(BaseMaterial3D::TRANSPARENCY_ALPHA);
		particle_material->set_billboard_mode(BaseMaterial3D::BILLBOARD_PARTICLES);
		particle_material->set_flag(BaseMaterial3D::FLAG_ALBEDO_FROM_VERTEX_COLOR, true);
		particle_material->set_albedo(color);
		quad->set_material(particle_material);
		particles->set_draw_pass_mesh(0, quad);

		ctx.result->node_count++;
	}

	void build_prefab(const String &p_guid, Node *p_parent, const Dictionary &p_modification, Node *p_instance = nullptr) {
		if (p_guid.is_empty() || ctx.project.is_null()) {
			ctx.warn("Prefab instance without a source prefab was skipped.");
			return;
		}
		if (ctx.prefab_depth >= ctx.options.max_prefab_depth || ctx.prefab_stack.has(p_guid)) {
			ctx.warn("Recursive prefab reference was cut off.");
			return;
		}
		const String path = ctx.project->get_path_for_guid(p_guid);
		if (path.is_empty()) {
			ctx.warn("Prefab source could not be resolved.", p_guid);
			return;
		}

		const String extension = path.get_extension().to_lower();
		if (extension == "fbx" || extension == "obj" || extension == "glb" || extension == "gltf" || extension == "blend" || extension == "dae") {
			// Prefab variants can be based directly on an imported model. Models
			// need the editor import pipeline, so they are expanded in place when
			// opening the Unity project and left as a marked placeholder when
			// baking.
			Node *target = p_instance ? p_instance : p_parent;
			const String model_name = path.get_file().get_basename();
			if (ctx.options.direct_open) {
				const Ref<Resource> resource = ResourceLoader::load(ctx.project->localize(path));
				if (Object::cast_to<PackedScene>(resource.ptr())) {
					Ref<PackedScene> scene = resource;
					Node *instance = scene->instantiate();
					if (instance) {
						instance->set_name(_unique_name(target, model_name));
						target->add_child(instance);
						instance->set_owner(ctx.root);
						ctx.result->node_count++;
						return;
					}
				}
			}
			Node3D *placeholder = memnew(Node3D);
			placeholder->set_name(_unique_name(target, model_name));
			target->add_child(placeholder);
			placeholder->set_owner(ctx.root);
			placeholder->set_meta("unity_model_path", "res://" + ProjectImportUtils::relative_path(ctx.project->get_root(), path));
			ctx.warn(vformat("Model '%s' needs the editor import; a placeholder node was kept.", path), path);
			return;
		}

		DocumentSet prefab_docs;
		if (ctx.project->load_documents(path, prefab_docs.documents) != OK || prefab_docs.documents.is_empty()) {
			ctx.warn(vformat("Prefab '%s' could not be parsed.", path), path);
			return;
		}
		prefab_docs.build_index();

		ctx.prefab_stack.insert(p_guid);
		ctx.prefab_depth++;

		SceneWalker walker(ctx, prefab_docs);
		walker.build_roots(p_parent);
		walker.build_prefab_instances(p_parent);
		walker.resolve_pending();

		HashMap<int64_t, Node *> node_map = walker.get_nodes();
		if (p_instance) {
			// A Unity prefab instance *is* the prefab's root GameObject, not a
			// child of it. Fold the freshly built prefab root into the scene's
			// instance node so the hierarchy stays flat and modifications that
			// target the root keep applying to the instance.
			Node *prefab_root = nullptr;
			for (const KeyValue<int64_t, Node *> &entry : node_map) {
				if (entry.value && entry.value->get_parent() == p_parent) {
					prefab_root = entry.value;
					break;
				}
			}
			if (prefab_root) {
				if (Node3D *source = Object::cast_to<Node3D>(prefab_root)) {
					if (!source->is_visible()) {
						if (Node3D *target = Object::cast_to<Node3D>(p_instance)) {
							target->set_visible(false);
						}
					}
				}
				while (prefab_root->get_child_count() > 0) {
					Node *child = prefab_root->get_child(0);
					prefab_root->remove_child(child);
					p_instance->add_child(child);
				}
				p_parent->remove_child(prefab_root);
				memdelete(prefab_root);
				for (KeyValue<int64_t, Node *> &entry : node_map) {
					if (entry.value == prefab_root) {
						entry.value = p_instance;
					}
				}
			}
		}

		apply_modifications(node_map, p_modification);

		ctx.prefab_depth--;
		ctx.prefab_stack.erase(p_guid);
	}

	void apply_modifications(const HashMap<int64_t, Node *> &p_nodes, const Dictionary &p_modification) {
		const Variant modifications_value = p_modification.get("m_Modifications", Variant());
		if (modifications_value.get_type() != Variant::ARRAY) {
			return;
		}
		const Array modifications = modifications_value;
		// Rotation components arrive one axis at a time. Applying `w = 0`
		// before `y = 1` would briefly create a zero quaternion, so collect
		// them per node and commit a normalized rotation once all axes are in.
		HashMap<Node *, Quaternion> pending_rotations;
		Vector<Node *> rotation_nodes;
		for (int i = 0; i < modifications.size(); i++) {
			if (modifications[i].get_type() != Variant::DICTIONARY) {
				continue;
			}
			const Dictionary entry = modifications[i];
			const int64_t target_id = UnityYaml::ref_file_id(entry.get("target", Variant()));
			Node *const *found = p_nodes.getptr(target_id);
			if (!found || !*found) {
				continue;
			}
			Node *node = *found;
			const String property = entry.get("propertyPath", String());
			const Variant value = entry.get("value", Variant());
			const Variant object_reference = entry.get("objectReference", Variant());

			if (property == "m_Name") {
				node->set_name(_unique_name(node->get_parent(), value));
			} else if (property == "m_IsActive" || property == "m_Enabled") {
				Node3D *node_3d = Object::cast_to<Node3D>(node);
				if (node_3d) {
					bool enabled = false;
					if (value.get_type() == Variant::BOOL) {
						enabled = value;
					} else if (value.get_type() == Variant::INT || value.get_type() == Variant::FLOAT) {
						enabled = (double)value != 0.0;
					} else {
						const String text = String(value).strip_edges();
						enabled = text == "true" || text == "1";
					}
					node_3d->set_visible(enabled);
				}
			} else if (property.begins_with("m_LocalPosition.")) {
				Node3D *node_3d = Object::cast_to<Node3D>(node);
				if (node_3d) {
					Vector3 position = node_3d->get_position();
					const String axis = property.substr(property.length() - 1);
					const double component = value.get_type() == Variant::FLOAT || value.get_type() == Variant::INT ? (double)value : String(value).to_float();
					if (axis == "x") {
						position.x = -component;
					} else if (axis == "y") {
						position.y = component;
					} else if (axis == "z") {
						position.z = component;
					}
					node_3d->set_position(position);
				}
			} else if (property.begins_with("m_LocalScale.")) {
				Node3D *node_3d = Object::cast_to<Node3D>(node);
				if (node_3d) {
					Vector3 scale = node_3d->get_scale();
					const String axis = property.substr(property.length() - 1);
					const double component = value.get_type() == Variant::FLOAT || value.get_type() == Variant::INT ? (double)value : String(value).to_float();
					if (axis == "x") {
						scale.x = component;
					} else if (axis == "y") {
						scale.y = component;
					} else if (axis == "z") {
						scale.z = component;
					}
					node_3d->set_scale(scale);
				}
			} else if (property.begins_with("m_LocalRotation.")) {
				Node3D *node_3d = Object::cast_to<Node3D>(node);
				if (node_3d) {
					if (!pending_rotations.has(node)) {
						pending_rotations[node] = node_3d->get_transform().basis.get_rotation_quaternion();
						rotation_nodes.push_back(node);
					}
					Quaternion rotation = pending_rotations[node];
					const String axis = property.substr(property.length() - 1);
					double component = value.get_type() == Variant::FLOAT || value.get_type() == Variant::INT ? (double)value : String(value).to_float();
					if (axis == "y" || axis == "z") {
						component = -component;
					}
					if (axis == "x") {
						rotation.x = component;
					} else if (axis == "y") {
						rotation.y = component;
					} else if (axis == "z") {
						rotation.z = component;
					} else if (axis == "w") {
						rotation.w = component;
					}
					pending_rotations[node] = rotation;
				}
			} else if (property.begins_with("m_Materials.Array.data[")) {
				MeshInstance3D *mesh_instance = Object::cast_to<MeshInstance3D>(node);
				if (mesh_instance) {
					const int begin = property.find("[") + 1;
					const int end = property.find("]", begin);
					const int index = property.substr(begin, end - begin).to_int();
					const String guid = UnityYaml::ref_guid(object_reference);
					const Ref<Material> material = _get_material(ctx, guid);
					if (material.is_valid()) {
						mesh_instance->set_surface_override_material(index, material);
					}
				}
			}
		}
		for (int i = 0; i < rotation_nodes.size(); i++) {
			Node *node = rotation_nodes[i];
			Node3D *node_3d = Object::cast_to<Node3D>(node);
			if (!node_3d) {
				continue;
			}
			Quaternion rotation = pending_rotations[node];
			if (!Math::is_finite(rotation.length_squared()) || rotation.length_squared() < 0.000001) {
				rotation = Quaternion();
			} else {
				rotation = rotation.normalized();
			}
			node_3d->set_quaternion(rotation);
		}
	}
};

} // namespace

String UnitySceneBuilder::convert_script_source(const String &p_csharp, const String &p_expected_class, String *r_class_name) {
	const UnityScriptConverter::Result converted = UnityScriptConverter::convert(p_csharp, p_expected_class);
	if (r_class_name) {
		*r_class_name = converted.class_name;
	}
	Vector<String> lines = converted.code.split("\n");
	String code;
	for (const String &line : lines) {
		if (line.strip_edges().begins_with("class_name ")) {
			continue;
		}
		code += line + "\n";
	}
	return code;
}

Error UnitySceneBuilder::build(Ref<UnityProject> p_project, const String &p_scene_path, const UnitySceneOptions &p_options, UnitySceneResult &r_result) {
	ERR_FAIL_COND_V(p_project.is_null(), ERR_INVALID_PARAMETER);
	r_result = UnitySceneResult();

	DocumentSet docs;
	const Error parse_error = p_project->load_documents(p_scene_path, docs.documents);
	if (parse_error != OK || docs.documents.is_empty()) {
		// Binary-only Unity scenes cannot be parsed as YAML; skip them without
		// treating the whole conversion as failed so text scenes still convert.
		print_verbose(vformat("Skipping Unity scene '%s': not a text YAML scene (binary or empty serialization).", p_scene_path));
		return ERR_FILE_UNRECOGNIZED;
	}
	docs.build_index();

	BuildContext ctx;
	ctx.project = p_project;
	ctx.options = p_options;
	ctx.result = &r_result;

	Node *root = memnew(Node3D);
	root->set_name(_sanitize_name(p_scene_path.get_file().get_basename()));
	ctx.root = root;

	SceneWalker walker(ctx, docs);
	walker.build_roots(root);
	walker.build_prefab_instances(root);
	walker.resolve_pending();

	// A Unity prefab always has a single root GameObject. Use it directly as
	// the packed scene root instead of wrapping it in an extra file-named node.
	if (p_scene_path.get_extension().to_lower() == "prefab" && root->get_child_count() == 1) {
		Node *prefab_root = root->get_child(0);
		root->remove_child(prefab_root);
		prefab_root->set_owner(nullptr);
		_reset_owner_recursive(prefab_root, prefab_root);
		memdelete(root);
		root = prefab_root;
		ctx.root = root;
	}

	if (root->get_child_count() == 0) {
		ctx.warn(vformat("Scene '%s' contains no GameObjects.", p_scene_path), p_scene_path);
	}

	Ref<PackedScene> packed;
	packed.instantiate();
	const Error pack_error = packed->pack(root);
	memdelete(root);
	ERR_FAIL_COND_V_MSG(pack_error != OK, pack_error, vformat("Cannot pack converted scene '%s'.", p_scene_path));

	r_result.scene = packed;
	return OK;
}

void UnitySceneBuilder::clear_cache() {
	// Caches live in BuildContext, which is per-scene; nothing global to clear.
}
