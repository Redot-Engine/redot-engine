/**************************************************************************/
/*  mcp_tools.cpp                                                         */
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

/**
 * @file mcp_tools.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "mcp_tools.h"

#include "core/config/project_settings.h"
#include "core/input/input_event.h"
#include "core/input/input_map.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/json.h"
#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/io/resource_uid.h"
#include "core/object/class_db.h"
#include "core/object/script_language.h"
#include "core/os/keyboard.h"
#include "core/version.h"
#include "mcp_bridge.h"
#include "mcp_server.h"
#include "scene/property_utils.h"
#include "scene/resources/packed_scene.h"

#include "modules/modules_enabled.gen.h"

#ifdef MODULE_GDSCRIPT_ENABLED
#include "modules/gdscript/gdscript_parser.h"
#include "modules/gdscript/gdscript_tokenizer.h"
#endif

#include "core/doc_data.h"
#include <functional>

// ============================================================================
// Helpers
// ============================================================================

Variant MCPTools::_json_to_variant(const Variant &p_json, Variant::Type p_type) {
	if (p_json.get_type() == Variant::DICTIONARY) {
		Dictionary d = p_json;
		if (d.has("x") && d.has("y")) {
			if (d.has("z")) {
				return Vector3(d["x"], d["y"], d["z"]);
			}
			return Vector2(d["x"], d["y"]);
		}
		if (d.has("r") && d.has("g") && d.has("b")) {
			return Color(d["r"], d["g"], d["b"], d.get("a", 1.0));
		}
	}
	return p_json;
}

// Checks a resource against a comma-separated type list, including script classes and traits.
// Types prefixed with "-" are excluded.
static bool _resource_matches_type(const Ref<Resource> &p_res, const String &p_types) {
	Vector<String> types = p_types.split(",");
	for (const String &type_name : types) {
		String type = type_name.strip_edges();
		if (type.begins_with("-") && p_res->is_class(type.substr(1))) {
			return false;
		}
	}
	Ref<Script> res_script = p_res->get_script();
	for (const String &type_name : types) {
		String type = type_name.strip_edges();
		if (type.begins_with("-")) {
			continue;
		}
		if (p_res->is_class(type) || (res_script.is_valid() && res_script->has_trait(type))) {
			return true;
		}
		for (Ref<Script> scr = res_script; scr.is_valid(); scr = scr->get_base_script()) {
			if (scr->get_global_name() == StringName(type)) {
				return true;
			}
		}
	}
	return false;
}

bool MCPTools::_set_property(Object *p_object, const String &p_property, const Variant &p_json, String &r_error) {
	Variant value = _json_to_variant(p_json);

	bool is_object_property = false;
	List<PropertyInfo> plist;
	p_object->get_property_list(&plist);
	for (const PropertyInfo &p : plist) {
		if (p.name != p_property || p.type != Variant::OBJECT) {
			continue;
		}
		is_object_property = true;

		// Object properties (script, shape, texture, ...) take a resource path.
		if (value.get_type() == Variant::STRING) {
			String path = value;
			if (!validate_path(path)) {
				r_error = "Invalid resource path: " + path;
				return false;
			}
			Ref<Resource> res = ResourceLoader::load(normalize_path(path));
			if (res.is_null()) {
				r_error = "Failed to load resource: " + path;
				return false;
			}
			if (p.hint == PROPERTY_HINT_RESOURCE_TYPE && !p.hint_string.is_empty() && !_resource_matches_type(res, p.hint_string)) {
				r_error = "Resource " + path + " is a " + res->get_class() + ", expected " + p.hint_string;
				return false;
			}
			Ref<Script> scr = res;
			if (p_property == "script" && scr.is_valid() && !ClassDB::is_parent_class(p_object->get_class_name(), scr->get_instance_base_type())) {
				r_error = "Script " + path + " extends " + scr->get_instance_base_type() + " and can't be attached to a " + p_object->get_class();
				return false;
			}
			value = res;
		} else if (value.get_type() != Variant::OBJECT && value.get_type() != Variant::NIL) {
			r_error = "Property '" + p_property + "' expects a resource path or null";
			return false;
		}
		break;
	}

	Variant previous = is_object_property ? p_object->get(p_property) : Variant();
	bool changes = is_object_property && previous != value && !(previous.is_null() && value.is_null());
	bool valid = false;
	p_object->set(p_property, value, &valid);
	// Object setters often reject a value with an error but still report success, leaving the old
	// value or none (like a script whose instance can't be created). Any other result counts, since
	// some setters store a copy.
	Variant result = changes ? p_object->get(p_property) : Variant();
	if (!valid || (changes && (result == previous || (result.is_null() && !value.is_null())))) {
		r_error = "Failed to set property '" + p_property + "'";
		return false;
	}
	return true;
}

Error MCPTools::_ensure_callback_exists(const String &p_script_path, const String &p_callback_name) {
	String path = normalize_path(p_script_path);
	Error err;
	Ref<FileAccess> f = FileAccess::open(path, FileAccess::READ, &err);
	if (err != OK) {
		return err;
	}

	String content = f->get_as_text();
	f.unref();

	// Word-boundary check: find "func <name>" as a token anywhere in the line
	// (handles "static func", "@rpc(...) func", etc.) followed by "(" or whitespace,
	// so substrings don't cause false positives.
	bool exists = false;
	{
		String token = "func " + p_callback_name;
		Vector<String> lines = content.split("\n");
		for (const String &line : lines) {
			String trimmed = line.strip_edges();
			int idx = trimmed.find(token);
			while (idx >= 0) {
				// "func" must start at a token boundary (line start or after whitespace).
				bool boundary_ok = (idx == 0) || trimmed[idx - 1] == ' ' || trimmed[idx - 1] == '\t';
				if (boundary_ok) {
					String rest = trimmed.substr(idx + token.length());
					if (rest.is_empty() || rest[0] == '(' || rest[0] == ' ' || rest[0] == '\t') {
						exists = true;
						break;
					}
				}
				idx = trimmed.find(token, idx + 1);
			}
			if (exists) {
				break;
			}
		}
	}
	if (exists) {
		return OK;
	}

	// Append callback
	f = FileAccess::open(path, FileAccess::WRITE, &err);
	if (err != OK) {
		return err;
	}

	if (!content.ends_with("\n")) {
		content += "\n";
	}
	content += "\nfunc " + p_callback_name + "():\n\tpass # Added by MCP\n";
	if (!f->store_string(content)) {
		return ERR_FILE_CANT_WRITE;
	}
	return OK;
}

MCPTools::MCPTools() {
}

MCPTools::~MCPTools() {
}

void MCPTools::_bind_methods() {
}

// ============================================================================
// Path Utilities
// ============================================================================

String MCPTools::normalize_path(const String &p_path) {
	if (p_path.begins_with("res://")) {
		return p_path;
	}
	String project_path = ProjectSettings::get_singleton()->get_resource_path();
	if (p_path.begins_with(project_path)) {
		return "res://" + p_path.substr(project_path.length()).lstrip("/");
	}
	return "res://" + p_path.lstrip("/");
}

bool MCPTools::validate_path(const String &p_path) {
	String normalized = normalize_path(p_path);
	if (!normalized.begins_with("res://")) {
		return false;
	}
	// Reject any path segment that is exactly ".." (traversal).
	// Filenames containing ".." as a substring (e.g. "my..file.gd") are allowed.
	Vector<String> parts = normalized.split("/");
	for (const String &p : parts) {
		if (p == "..") {
			return false;
		}
	}
	return true;
}

String MCPTools::get_absolute_path(const String &p_path) {
	return ProjectSettings::get_singleton()->globalize_path(normalize_path(p_path));
}

// ============================================================================
// Tool Definitions
// ============================================================================

Array MCPTools::get_tool_definitions() {
	Array tools;

	// scene_action
	{
		Dictionary props;
		props["action"] = MCPSchemaBuilder::make_string_property("Action: 'add', 'remove', 'instance', 'set_prop', 'connect', 'get_node', 'reparent', 'create'");
		props["scene_path"] = MCPSchemaBuilder::make_string_property("Path to scene file");
		props["node_path"] = MCPSchemaBuilder::make_string_property("Target node path ('.' for root)");
		props["node_type"] = MCPSchemaBuilder::make_string_property("Type for 'add' or 'create'");
		props["node_name"] = MCPSchemaBuilder::make_string_property("Name for node");
		props["property"] = MCPSchemaBuilder::make_string_property("Property name");
		props["value"] = MCPSchemaBuilder::make_any_property("Value (supports numbers, strings, and objects like {x:0, y:0})");
		props["signal"] = MCPSchemaBuilder::make_string_property("Signal name");
		props["target_node"] = MCPSchemaBuilder::make_string_property("Target node path for connect/reparent");
		props["method"] = MCPSchemaBuilder::make_string_property("Valid GDScript method identifier for connect");
		props["instance_path"] = MCPSchemaBuilder::make_string_property("Path to scene to instance");

		Array required;
		required.push_back("action");
		required.push_back("scene_path");

		Dictionary tool;
		tool["name"] = "scene_action";
		tool["description"] = "Perform actions within a scene file (add nodes, set properties, wire signals). IMPORTANT: Always use this tool for .tscn files instead of direct text editing to maintain project integrity.";
		tool["inputSchema"] = MCPSchemaBuilder::make_object_schema(props, required);
		tool["annotations"] = MCPSchemaBuilder::make_tool_annotations(false, true, false, true);
		tools.push_back(tool);
	}

	// resource_action
	{
		Dictionary props;
		props["action"] = MCPSchemaBuilder::make_string_property("Action: 'create', 'modify', 'inspect', 'duplicate', 'inspect_asset'");
		props["path"] = MCPSchemaBuilder::make_string_property("Path to resource (.tres) or asset");
		props["type"] = MCPSchemaBuilder::make_string_property("Type for 'create'");
		props["property"] = MCPSchemaBuilder::make_string_property("Property name");
		props["value"] = MCPSchemaBuilder::make_any_property("Value");
		props["new_path"] = MCPSchemaBuilder::make_string_property("Path for 'duplicate'");

		Array required;
		required.push_back("action");
		required.push_back("path");

		Dictionary tool;
		tool["name"] = "resource_action";
		tool["description"] = "Manage Redot resource files (.tres) and asset imports";
		tool["inputSchema"] = MCPSchemaBuilder::make_object_schema(props, required);
		tool["annotations"] = MCPSchemaBuilder::make_tool_annotations(false, true, false, true);
		tools.push_back(tool);
	}

	// code_intel
	{
		Dictionary props;
		props["action"] = MCPSchemaBuilder::make_string_property("Action: 'get_symbols', 'search', 'validate', 'get_docs'");
		props["path"] = MCPSchemaBuilder::make_string_property("Path to script (.gd)");
		props["query"] = MCPSchemaBuilder::make_string_property("Class name or search query");

		Array required;
		required.push_back("action");

		Dictionary tool;
		tool["name"] = "code_intel";
		tool["description"] = "Script analysis and engine documentation lookup";
		tool["inputSchema"] = MCPSchemaBuilder::make_object_schema(props, required);
		tool["annotations"] = MCPSchemaBuilder::make_tool_annotations(true, false, true, false);
		tools.push_back(tool);
	}

	// project_config
	{
		Dictionary props;
		props["action"] = MCPSchemaBuilder::make_string_property("Action: 'get_info', 'set_setting', 'add_input', 'add_autoload', 'run', 'stop', 'output', 'list_files', 'read_file_res', 'create_file_res', 'open_editor'");
		props["setting"] = MCPSchemaBuilder::make_string_property("Used by 'set_setting' (key), 'add_input' (action name), 'add_autoload' (autoload name)");
		props["value"] = MCPSchemaBuilder::make_any_property("Used by 'set_setting' (arbitrary value), 'add_input' ({keycode: int|str, deadzone: float}). NOT used by add_autoload.");
		props["path"] = MCPSchemaBuilder::make_string_property("Used by 'add_autoload' (script path res://), 'list_files', 'read_file_res', 'create_file_res'");
		props["content"] = MCPSchemaBuilder::make_string_property("Content for 'create_file_res'");
		props["background"] = MCPSchemaBuilder::make_boolean_property("Used by 'run'. Default true: the game runs muted in an unfocused, off-screen window (screenshots and input still work). Set false to show a normal window with audio. On Wayland the window can't be moved off-screen and stays visible.");

		Array required;
		required.push_back("action");

		Dictionary tool;
		tool["name"] = "project_config";
		tool["description"] = "Global project settings and Redot-specific I/O. add_autoload takes setting=name + path=script. add_input takes setting=name + value={keycode,deadzone}. For editing existing GDScript files, use native text editing tools for precision.";
		tool["inputSchema"] = MCPSchemaBuilder::make_object_schema(props, required);
		tool["annotations"] = MCPSchemaBuilder::make_tool_annotations(false, true, false, true);
		tools.push_back(tool);
	}

	// game_control
	{
		Dictionary props;
		props["action"] = MCPSchemaBuilder::make_string_property("Action: 'capture', 'click', 'type', 'trigger_action', 'inspect_live', 'wait'");
		props["scale"] = MCPSchemaBuilder::make_number_property("Scale for screenshot (0.1 to 1.0)");
		props["node_path"] = MCPSchemaBuilder::make_string_property("Node path for click/inspect");
		props["text"] = MCPSchemaBuilder::make_string_property("Text for 'type'");
		props["action_name"] = MCPSchemaBuilder::make_string_property("Action name for 'trigger_action' (e.g. ui_cancel)");
		props["x"] = MCPSchemaBuilder::make_number_property("X coord for click");
		props["y"] = MCPSchemaBuilder::make_number_property("Y coord for click");
		props["seconds"] = MCPSchemaBuilder::make_number_property("Duration for 'wait', or how long 'trigger_action' holds the action (default 0.1)");
		props["recursive"] = MCPSchemaBuilder::make_boolean_property("Recursive tree dump (for inspect_live)");
		props["depth"] = MCPSchemaBuilder::make_number_property("Max depth for recursive dump");

		Array required;
		required.push_back("action");

		Dictionary tool;
		tool["name"] = "game_control";
		tool["description"] = "Interact with the running game process (screenshots, input, live tree)";
		tool["inputSchema"] = MCPSchemaBuilder::make_object_schema(props, required);
		tool["annotations"] = MCPSchemaBuilder::make_tool_annotations(false, true, false, true);
		tools.push_back(tool);
	}

	return tools;
}

// ============================================================================
// Tool Execution
// ============================================================================

MCPTools::ToolResult MCPTools::execute_tool(const String &p_name, const Dictionary &p_arguments) {
	if (p_name == "scene_action") {
		return tool_scene_action(p_arguments);
	}
	if (p_name == "resource_action") {
		return tool_resource_action(p_arguments);
	}
	if (p_name == "code_intel") {
		return tool_code_intel(p_arguments);
	}
	if (p_name == "project_config") {
		return tool_project_config(p_arguments);
	}
	if (p_name == "game_control") {
		return tool_game_control(p_arguments);
	}

	ToolResult result;
	result.set_error("Unknown tool: " + p_name);
	return result;
}

// ============================================================================
// Implementation
// ============================================================================

// Marks every instance root between a target node and the scene root as an
// editable instance, so that nodes owned by instantiated sub-scenes survive
// PackedScene::pack() (the pack discards any node whose owner is not the
// packed root unless that owner is flagged editable). Called on demand when a
// property is set inside an instance, mirroring what the editor does when the
// user makes an instance editable in the scene tree dock.
static void _mark_instance_roots_editable(Node *p_target, Node *p_scene_root) {
	Node *owner = p_target->get_owner();
	while (owner && owner != p_scene_root) {
		if (!owner->get_scene_file_path().is_empty() && !p_scene_root->is_editable_instance(owner)) {
			p_scene_root->set_editable_instance(owner, true);
		}
		owner = owner->get_owner();
	}
}

// Returns true when p_target is provided by an inherited or instantiated base
// scene rather than added locally, using the engine's own baseline
// discriminator: PropertyUtils::get_node_states_stack, the same call
// SceneState::_parse_node makes when packing. Instance roots (nodes with
// their own scene_file_path) are local references only when this scene owns
// them as added instances -- mirroring the condition SceneState::_parse_node
// uses to write an instance record -- or when they are the scene root, whose
// name and property overrides pack always writes.
static bool _is_inherited_node(Node *p_target, Node *p_scene_root) {
	if (!p_target->get_scene_file_path().is_empty()) {
		if (p_target == p_scene_root) {
			return false;
		}
		bool instantiated_by_owner = true;
		PropertyUtils::get_node_states_stack(p_target, p_scene_root, &instantiated_by_owner);
		return !(p_target->get_owner() == p_scene_root && instantiated_by_owner);
	}
	return !PropertyUtils::get_node_states_stack(p_target, p_scene_root).is_empty();
}

MCPTools::ToolResult MCPTools::tool_scene_action(const Dictionary &p_args) {
	ToolResult result;
	String action = p_args.get("action", "");
	String scene_path = p_args.get("scene_path", "");

	if (action.is_empty() || scene_path.is_empty()) {
		result.set_error("Missing action or scene_path");
		return result;
	}

	if (!validate_path(scene_path)) {
		result.set_error("Invalid scene_path");
		return result;
	}

	String normalized_scene = normalize_path(scene_path);

	if (action == "create") {
		String root_type = p_args.get("node_type", "Node2D");
		String root_name = p_args.get("node_name", "");
		if (!ClassDB::class_exists(root_type)) {
			result.set_error("Unknown node type: " + root_type);
			return result;
		}
		Object *obj = ClassDB::instantiate(root_type);
		Node *root_node = Object::cast_to<Node>(obj);
		if (!root_node) {
			if (obj) {
				memdelete(obj);
			}
			result.set_error("Failed to create root node");
			return result;
		}
		root_node->set_name(root_name.is_empty() ? scene_path.get_file().get_basename() : root_name);
		Ref<PackedScene> new_scene;
		new_scene.instantiate();
		new_scene->pack(root_node);
		ResourceUID::ID captured_uid = MCPServer::capture_resource_header_uid(normalized_scene);
		Error err = ResourceSaver::save(new_scene, normalized_scene);
		memdelete(root_node);
		if (err != OK) {
			result.set_error("Failed to save scene: " + itos(err));
		} else {
			Error uid_err = MCPServer::register_generated_uid_after_save(normalized_scene, captured_uid);
			if (uid_err != OK) {
				result.set_error("Save succeeded, but UID registration was not persisted: " + itos(uid_err));
			} else {
				result.add_text("Scene created: " + normalized_scene);
			}
		}
		return result;
	}

	Ref<PackedScene> scene = ResourceLoader::load(normalized_scene, "PackedScene");
	if (scene.is_null()) {
		result.set_error("Failed to load scene: " + normalized_scene);
		return result;
	}

#ifdef TOOLS_ENABLED
	// Instantiate with an edit state so instance/inherited state is attached:
	// this is what makes the re-pack below diff against the base scene instead
	// of flattening instances or dropping edits made inside them. Without it,
	// GEN_EDIT_STATE_DISABLED leaves no baseline and SceneState::pack() loses
	// data. Non-tools builds reject edit states, so they keep the bare instantiate.
	Node *root = scene->instantiate(PackedScene::GEN_EDIT_STATE_MAIN);
#else
	Node *root = scene->instantiate();
#endif
	if (!root) {
		result.set_error("Failed to instantiate scene");
		return result;
	}

	bool should_save = false;

	if (action == "get_node") {
		String node_path = p_args.get("node_path", ".");
		Node *target = (node_path == "." || node_path.is_empty()) ? root : root->get_node_or_null(node_path);
		if (!target) {
			result.set_error("Node not found");
		} else {
			Dictionary info;
			info["name"] = target->get_name();
			info["type"] = target->get_class();
			info["path"] = node_path;
			Ref<Resource> script_res = target->get_script();
			if (script_res.is_valid()) {
				info["script"] = script_res->get_path();
			}
			Array children;
			for (int i = 0; i < target->get_child_count(); i++) {
				children.push_back(target->get_child(i)->get_name());
			}
			info["children"] = children;
			Dictionary props;
			List<PropertyInfo> plist;
			target->get_property_list(&plist);
			for (const PropertyInfo &p : plist) {
				if (p.usage & PROPERTY_USAGE_EDITOR) {
					props[p.name] = target->get(p.name);
				}
			}
			info["properties"] = props;
			result.add_text(JSON::stringify(info, "  "));
		}
	} else if (action == "add") {
		String parent_path = p_args.get("node_path", ".");
		String node_type = p_args.get("node_type", "");
		String node_name = p_args.get("node_name", "");
		Node *parent = (parent_path == "." || parent_path.is_empty()) ? root : root->get_node_or_null(parent_path);
		if (!parent) {
			result.set_error("Parent not found");
		} else {
			Object *obj = ClassDB::instantiate(node_type);
			Node *new_node = Object::cast_to<Node>(obj);
			if (!new_node) {
				if (obj) {
					memdelete(obj);
				}
				result.set_error("Invalid type");
			} else {
				if (!node_name.is_empty()) {
					new_node->set_name(node_name);
				}
				parent->add_child(new_node);
				new_node->set_owner(root);
				// If the parent lives inside an instantiated sub-scene, mark its
				// instance roots editable so the added node survives the re-pack.
				_mark_instance_roots_editable(parent, root);
				should_save = true;
				result.add_text("Added node '" + new_node->get_name() + "' to '" + parent_path + "'");
			}
		}
	} else if (action == "remove") {
		String node_path = p_args.get("node_path", "");
		Node *target = root->get_node_or_null(node_path);
		if (!target || target == root) {
			result.set_error("Cannot remove root");
		} else if (_is_inherited_node(target, root)) {
			result.set_error("Cannot remove node provided by base scene: " + node_path);
		} else {
			target->get_parent()->remove_child(target);
			memdelete(target);
			should_save = true;
			result.add_text("Removed node: " + node_path);
		}
	} else if (action == "instance") {
		String parent_path = p_args.get("node_path", ".");
		String instance_path = p_args.get("instance_path", "");
		if (!validate_path(instance_path)) {
			result.set_error("Invalid instance_path: " + instance_path);
		} else {
			Node *parent = (parent_path == "." || parent_path.is_empty()) ? root : root->get_node_or_null(parent_path);
			Ref<PackedScene> sub = ResourceLoader::load(normalize_path(instance_path), "PackedScene");
			if (!parent || sub.is_null()) {
				result.set_error("Parent or instance scene not found");
			} else {
				Node *instance = nullptr;
#ifdef TOOLS_ENABLED
				// INSTANCE edit state attaches scene_instance_state to the instance
				// root, so the re-pack diffs it against its base instead of pinning
				// every non-default property as an override
				instance = sub->instantiate(PackedScene::GEN_EDIT_STATE_INSTANCE);
#else
				instance = sub->instantiate();
#endif
				if (!instance) {
					result.set_error("Failed to instantiate scene: " + instance_path);
				} else {
					if (p_args.has("node_name")) {
						instance->set_name(p_args["node_name"]);
					}
					parent->add_child(instance);
					instance->set_owner(root);
					// If the parent lives inside an instantiated sub-scene, mark its
					// instance roots editable so the new instance survives the re-pack.
					_mark_instance_roots_editable(parent, root);
					should_save = true;
					result.add_text("Instanced '" + instance_path + "'");
				}
			}
		}
	} else if (action == "set_prop") {
		String node_path = p_args.get("node_path", ".");
		String property = p_args.get("property", "");
		Node *target = (node_path == "." || node_path.is_empty()) ? root : root->get_node_or_null(node_path);
		String set_error;
		if (!target) {
			result.set_error("Node not found");
		} else if (property == "name" && _is_inherited_node(target, root)) {
			// The name is the identity key for baseline lookup; renaming a
			// base-provided node cannot be expressed as an override.
			result.set_error("Cannot rename node provided by base scene: " + node_path);
		} else if (!_set_property(target, property, p_args.get("value", Variant()), set_error)) {
			result.set_error(set_error);
		} else {
			// If the target lives inside an instantiated sub-scene, mark its
			// instance roots editable so the edit survives the re-pack below.
			_mark_instance_roots_editable(target, root);
			should_save = true;
			result.add_text("Set property '" + property + "'");
		}
	} else if (action == "connect") {
		String node_path = p_args.get("node_path", ".");
		String sig = p_args.get("signal", "");
		String target_path = p_args.get("target_node", ".");
		String method = p_args.get("method", "");
		bool valid_method = method.is_valid_unicode_identifier();
#ifdef MODULE_GDSCRIPT_ENABLED
		if (valid_method) {
			GDScriptTokenizerText tokenizer;
			tokenizer.set_source_code(method);
			GDScriptTokenizer::Token identifier = tokenizer.scan();
			GDScriptTokenizer::Token end = tokenizer.scan();
			if (end.type == GDScriptTokenizer::Token::NEWLINE) {
				end = tokenizer.scan();
			}
			valid_method = identifier.is_identifier() && end.type == GDScriptTokenizer::Token::TK_EOF;
		}
#endif
		if (sig.is_empty() || method.is_empty()) {
			result.set_error("Missing signal or method");
		} else if (!valid_method) {
			result.set_error("Invalid method identifier: " + method);
		} else {
			Node *source = (node_path == "." || node_path.is_empty()) ? root : root->get_node_or_null(node_path);
			Node *target = (target_path == "." || target_path.is_empty()) ? root : root->get_node_or_null(target_path);
			if (!source || !target) {
				result.set_error("Node not found");
			} else if (!source->has_signal(sig)) {
				result.set_error("Signal '" + sig + "' does not exist on " + source->get_class());
			} else {
				Ref<Resource> script_res = target->get_script();
				Error callback_err = OK;
				if (script_res.is_valid() && !target->has_method(method)) {
					callback_err = _ensure_callback_exists(script_res->get_path(), method);
				}
				if (callback_err != OK) {
					result.set_error("Failed to create callback '" + method + "': " + itos(callback_err));
				} else {
					Error err = source->connect(sig, Callable(target, method), CONNECT_PERSIST);
					if (err != OK) {
						result.set_error("Failed to connect signal '" + sig + "': " + itos(err));
					} else {
						// The connection is packed from the source node; if the source
						// lives inside an instantiated sub-scene, mark its instance roots
						// editable so the connection survives the re-pack.
						_mark_instance_roots_editable(source, root);
						should_save = true;
						result.add_text("Connected signal '" + sig + "' to '" + method + "'");
					}
				}
			}
		}
	} else if (action == "reparent") {
		String node_path = p_args.get("node_path", "");
		String target_path = p_args.get("target_node", ".");
		Node *node = root->get_node_or_null(node_path);
		Node *new_parent = (target_path == "." || target_path.is_empty()) ? root : root->get_node_or_null(target_path);
		if (!node || !new_parent || node == root) {
			result.set_error("Node not found or root");
		} else if (node == new_parent || node->is_ancestor_of(new_parent)) {
			// Node::add_child returns void, so a cyclic reparent gives the
			// caller no failure signal; reject it before detaching the node.
			result.set_error("Cannot reparent a node onto itself or into its own subtree");
		} else if (_is_inherited_node(node, root)) {
			// A base-provided node's place in the tree is defined by its base
			// scene; moving it cannot be expressed as an override.
			result.set_error("Cannot reparent node provided by base scene: " + node_path);
		} else {
			node->get_parent()->remove_child(node);
			new_parent->add_child(node);
			node->set_owner(root);
			// If the new parent lives inside an instantiated sub-scene, mark its
			// instance roots editable so the moved node survives the re-pack.
			_mark_instance_roots_editable(new_parent, root);
			should_save = true;
			result.add_text("Reparented");
		}
	}

	if (should_save) {
		Ref<PackedScene> new_scene;
		new_scene.instantiate();
		if (new_scene.is_valid()) {
			Error err = new_scene->pack(root);
			if (err == OK) {
				ResourceUID::ID captured_uid = MCPServer::capture_resource_header_uid(normalized_scene);
				err = ResourceSaver::save(new_scene, normalized_scene);
				if (err == OK) {
					Error uid_err = MCPServer::register_generated_uid_after_save(normalized_scene, captured_uid);
					if (uid_err != OK) {
						result.set_error("Save succeeded, but UID registration was not persisted: " + itos(uid_err));
					}
				}
			}
			if (err != OK) {
				result.set_error("Failed to save scene: " + itos(err));
			}
		} else {
			result.set_error("Failed to instantiate PackedScene for saving");
		}
	}
	memdelete(root);
	return result;
}

MCPTools::ToolResult MCPTools::tool_resource_action(const Dictionary &p_args) {
	ToolResult result;
	String action = p_args.get("action", "");
	String path = p_args.get("path", "");
	if (action.is_empty() || path.is_empty()) {
		result.set_error("Missing action or path");
		return result;
	}
	if (!validate_path(path)) {
		result.set_error("Invalid path: " + path);
		return result;
	}
	String normalized = normalize_path(path);

	if (action == "inspect_asset") {
		String import_path = normalized + ".import";
		if (!FileAccess::exists(import_path)) {
			result.set_error("Asset is not imported or not found: " + path);
			return result;
		}
		Error err;
		Ref<FileAccess> f = FileAccess::open(import_path, FileAccess::READ, &err);
		if (err != OK) {
			result.set_error("Failed to open .import file");
			return result;
		}
		result.add_text(f->get_as_text());
		return result;
	}

	if (action == "create") {
		String type = p_args.get("type", "Resource");
		Object *obj = ClassDB::instantiate(type);
		Ref<Resource> res = Object::cast_to<Resource>(obj);
		if (res.is_null()) {
			if (obj) {
				memdelete(obj);
			}
			result.set_error("Invalid resource type");
		} else {
			ResourceUID::ID captured_uid = MCPServer::capture_resource_header_uid(normalized);
			Error err = ResourceSaver::save(res, normalized);
			if (err != OK) {
				result.set_error("Failed to save resource: " + itos(err));
			} else {
				Error uid_err = MCPServer::register_generated_uid_after_save(normalized, captured_uid);
				if (uid_err != OK) {
					result.set_error("Save succeeded, but UID registration was not persisted: " + itos(uid_err));
				} else {
					result.add_text("Created resource at " + normalized);
				}
			}
		}
		return result;
	}

	Ref<Resource> res = ResourceLoader::load(normalized);
	if (res.is_null()) {
		result.set_error("Failed to load resource");
		return result;
	}

	if (action == "inspect") {
		Dictionary props;
		List<PropertyInfo> plist;
		res->get_property_list(&plist);
		for (const PropertyInfo &p : plist) {
			if (p.usage & PROPERTY_USAGE_EDITOR) {
				props[p.name] = res->get(p.name);
			}
		}
		result.add_text(JSON::stringify(props, "  "));
	} else if (action == "modify") {
		String prop = p_args.get("property", "");
		String set_error;
		if (!_set_property(res.ptr(), prop, p_args.get("value", Variant()), set_error)) {
			result.set_error(set_error);
			return result;
		}
		ResourceUID::ID captured_uid = MCPServer::capture_resource_header_uid(normalized);
		Error err = ResourceSaver::save(res, normalized);
		if (err != OK) {
			result.set_error("Failed to save modified resource: " + itos(err));
		} else {
			Error uid_err = MCPServer::register_generated_uid_after_save(normalized, captured_uid);
			if (uid_err != OK) {
				result.set_error("Save succeeded, but UID registration was not persisted: " + itos(uid_err));
			} else {
				result.add_text("Modified resource");
			}
		}
	} else if (action == "duplicate") {
		String np = p_args.get("new_path", "");
		if (np.is_empty()) {
			result.set_error("Missing new_path");
		} else if (!validate_path(np)) {
			result.set_error("Invalid new_path: " + np);
		} else {
			Ref<Resource> copy = res->duplicate();
			String normalized_np = normalize_path(np);
			ResourceUID::ID captured_uid = MCPServer::capture_resource_header_uid(normalized_np);
			Error err = ResourceSaver::save(copy, normalized_np);
			if (err != OK) {
				result.set_error("Failed to save duplicated resource: " + itos(err));
			} else {
				Error uid_err = MCPServer::register_generated_uid_after_save(normalized_np, captured_uid);
				if (uid_err != OK) {
					result.set_error("Save succeeded, but UID registration was not persisted: " + itos(uid_err));
				} else {
					result.add_text("Duplicated resource");
				}
			}
		}
	}
	return result;
}

MCPTools::ToolResult MCPTools::tool_code_intel(const Dictionary &p_args) {
	ToolResult result;
	String action = p_args.get("action", "");
	if (action == "get_docs") {
		String query = p_args.get("query", "");
		if (ClassDB::class_exists(query)) {
			Dictionary info;
			info["class"] = query;
			info["inherits"] = ClassDB::get_parent_class(query);
			Array props;
			List<PropertyInfo> plist;
			ClassDB::get_property_list(query, &plist);
			for (const PropertyInfo &p : plist) {
				props.push_back(p.name + " (" + Variant::get_type_name(p.type) + ")");
			}
			info["properties"] = props;
			Array signals;
			List<MethodInfo> slist;
			ClassDB::get_signal_list(query, &slist);
			for (const MethodInfo &s : slist) {
				signals.push_back(s.name);
			}
			info["signals"] = signals;
			Array methods;
			List<MethodInfo> mlist;
			ClassDB::get_method_list(query, &mlist);
			for (const MethodInfo &m : mlist) {
				if (m.name.begins_with("_")) {
					continue;
				}
				String sig = m.name + "(";
				for (int i = 0; i < m.arguments.size(); i++) {
					if (i > 0) {
						sig += ", ";
					}
					sig += m.arguments[i].name;
				}
				sig += ")";
				methods.push_back(sig);
			}
			info["methods"] = methods;
			result.add_text(JSON::stringify(info, "  "));
		} else {
			result.set_error("Class not found");
		}
		return result;
	}
	if (action == "search") {
		String query = p_args.get("query", "");
		if (query.is_empty()) {
			result.set_error("Missing query");
			return result;
		}
		String search_dir = p_args.get("path", "res://");
		if (!validate_path(search_dir)) {
			result.set_error("Invalid path: " + search_dir);
			return result;
		}
		search_dir = normalize_path(search_dir);

		// Recursively scan .gd files for the query string.
		Array matches;
		int match_count = 0;
		const int max_matches = 100;
		std::function<void(const String &)> scan_dir = [&](const String &p_dir) {
			if (match_count >= max_matches) {
				return;
			}
			Ref<DirAccess> d = DirAccess::open(p_dir);
			if (d.is_null()) {
				return;
			}
			d->list_dir_begin();
			String n = d->get_next();
			while (!n.is_empty()) {
				if (n == "." || n == ".." || n.begins_with(".")) {
					n = d->get_next();
					continue;
				}
				String full = p_dir + (p_dir.ends_with("/") ? "" : "/") + n;
				if (d->current_is_dir()) {
					scan_dir(full);
				} else if (n.ends_with(".gd")) {
					Error ferr;
					Ref<FileAccess> f = FileAccess::open(full, FileAccess::READ, &ferr);
					if (f.is_valid()) {
						int line_num = 0;
						while (!f->eof_reached() && match_count < max_matches) {
							String line = f->get_line();
							line_num++;
							if (line.find(query) != -1) {
								Dictionary m;
								m["file"] = full;
								m["line"] = line_num;
								m["text"] = line.strip_edges();
								matches.push_back(m);
								match_count++;
							}
						}
					}
				}
				if (match_count >= max_matches) {
					break;
				}
				n = d->get_next();
			}
		};
		scan_dir(search_dir);
		result.add_text(JSON::stringify(matches, "  "));
		if (match_count >= max_matches) {
			result.add_text("\n(Results truncated at " + itos(max_matches) + " matches)");
		}
		return result;
	}
	String path = p_args.get("path", "");
	if (path.is_empty()) {
		result.set_error("Missing path");
		return result;
	}
	if (!validate_path(path)) {
		result.set_error("Invalid path: " + path);
		return result;
	}
	String normalized = normalize_path(path);
#ifdef MODULE_GDSCRIPT_ENABLED
	if (action == "validate" || action == "get_symbols") {
		Error err;
		Ref<FileAccess> f = FileAccess::open(normalized, FileAccess::READ, &err);
		if (err != OK) {
			result.set_error("Failed to open script");
			return result;
		}
		String source = f->get_as_text();
		GDScriptParser parser;
		Error parse_err = parser.parse(source, normalized, false);
		if (parse_err != OK) {
			String el = "Validation failed:\n";
			for (const GDScriptParser::ParserError &e : parser.get_errors()) {
				el += "Line " + itos(e.line) + ": " + e.message + "\n";
			}
			result.set_error(el);
		} else {
			if (action == "validate") {
				result.add_text("Valid");
			} else {
				Dictionary symbols;
				const GDScriptParser::ClassNode *head = parser.get_tree();
				if (head) {
					Array functions, variables, signals;
					for (int i = 0; i < head->members.size(); i++) {
						const GDScriptParser::ClassNode::Member &m = head->members[i];
						if (m.type == GDScriptParser::ClassNode::Member::FUNCTION) {
							functions.push_back(m.get_name());
						} else if (m.type == GDScriptParser::ClassNode::Member::VARIABLE) {
							variables.push_back(m.get_name());
						} else if (m.type == GDScriptParser::ClassNode::Member::SIGNAL) {
							signals.push_back(m.get_name());
						}
					}
					symbols["functions"] = functions;
					symbols["variables"] = variables;
					symbols["signals"] = signals;
				}
				result.add_text(JSON::stringify(symbols, "  "));
			}
		}
		return result;
	}
#else
	result.set_error("GDScript module disabled");
#endif
	return result;
}

MCPTools::ToolResult MCPTools::tool_project_config(const Dictionary &p_args) {
	ToolResult result;
	String action = p_args.get("action", "");
	if (action == "get_info") {
		Dictionary info;
		info["name"] = ProjectSettings::get_singleton()->get_setting("application/config/name", "Unnamed");
		info["main_scene"] = ProjectSettings::get_singleton()->get_setting("application/run/main_scene", "");
		Dictionary v;
		v["major"] = REDOT_VERSION_MAJOR;
		v["minor"] = REDOT_VERSION_MINOR;
		info["version"] = v;
		result.add_text(JSON::stringify(info, "  "));
	} else if (action == "run") {
		if (MCPServer::get_singleton()->is_game_running()) {
			MCPServer::get_singleton()->stop_game_process();
		}
		if (MCPBridge::get_singleton()->get_port() == 0) {
			Error err = MCPBridge::get_singleton()->start_server();
			if (err != OK) {
				result.set_error("Failed to start bridge server: " + itos(err));
				return result;
			}
		}
		int b_port = MCPBridge::get_singleton()->get_port();
		if (b_port == 0) {
			result.set_error("Bridge port is 0 after start");
			return result;
		}
		String lf = normalize_path("res://.redot/mcp_game.log");
		if (!validate_path(lf)) {
			result.set_error("Invalid log path: " + lf);
			return result;
		}
		List<String> args;
		args.push_back("--path");
		args.push_back(ProjectSettings::get_singleton()->get_resource_path());
		args.push_back("--log-file");
		args.push_back(ProjectSettings::get_singleton()->globalize_path(lf));
		args.push_back("--no-header");
		args.push_back("--mcp-bridge-port");
		args.push_back(itos(b_port));
		if (bool(p_args.get("background", true))) {
			args.push_back("--mcp-background");
		}
		Error err = MCPServer::get_singleton()->start_game_process(args, ProjectSettings::get_singleton()->globalize_path(lf));
		if (err != OK) {
			result.set_error("Failed to run project: " + itos(err));
		} else {
			result.add_text("Started with bridge port " + itos(b_port));
		}
	} else if (action == "stop") {
		if (MCPServer::get_singleton()->is_game_running()) {
			Error err = MCPServer::get_singleton()->stop_game_process();
			if (err == OK) {
				result.add_text("Stopped");
			} else {
				result.set_error("Failed to stop process: " + itos(err));
			}
		} else {
			result.set_error("Not running");
		}
	} else if (action == "output") {
		String glp = MCPServer::get_singleton()->get_game_log_path();
		if (glp.is_empty()) {
			result.set_error("No log path available");
		} else {
			Ref<FileAccess> f = FileAccess::open(glp, FileAccess::READ);
			if (f.is_valid()) {
				result.add_text(f->get_as_text());
			} else {
				result.set_error("Log file not found: " + glp);
			}
		}
	} else if (action == "read_file_res") {
		String p = p_args.get("path", "");
		if (!validate_path(p)) {
			result.set_error("Invalid path: " + p);
			return result;
		}
		Ref<FileAccess> f = FileAccess::open(normalize_path(p), FileAccess::READ);
		if (f.is_valid()) {
			result.add_text(f->get_as_text());
		} else {
			result.set_error("Failed to read: " + p);
		}
	} else if (action == "create_file_res") {
		String p = p_args.get("path", "");
		if (!validate_path(p)) {
			result.set_error("Invalid path: " + p);
			return result;
		}
		String norm_p = normalize_path(p);
		if (norm_p.ends_with(".gd") && FileAccess::exists(norm_p)) {
			result.set_error("Error: File '" + norm_p + "' already exists. To modify GDScripts, you must use your native 'edit' tool instead of this MCP tool.");
			return result;
		}
		String dir_path = norm_p.get_base_dir();
		Ref<DirAccess> d = DirAccess::create(DirAccess::ACCESS_RESOURCES);
		if (!d->dir_exists(dir_path)) {
			d->make_dir_recursive(dir_path);
		}
		Ref<FileAccess> f = FileAccess::open(norm_p, FileAccess::WRITE);
		if (f.is_valid()) {
			f->store_string(p_args.get("content", ""));
			result.add_text("Wrote to " + norm_p);
		} else {
			result.set_error("Failed to write: " + norm_p);
		}
	} else if (action == "list_files") {
		String p = p_args.get("path", "res://");
		if (!validate_path(p)) {
			result.set_error("Invalid path: " + p);
			return result;
		}
		Ref<DirAccess> d = DirAccess::open(normalize_path(p));
		if (d.is_valid()) {
			Array e;
			d->list_dir_begin();
			String n = d->get_next();
			while (!n.is_empty()) {
				if (n != "." && n != "..") {
					Dictionary di;
					di["name"] = n;
					di["is_dir"] = d->current_is_dir();
					e.push_back(di);
				}
				n = d->get_next();
			}
			result.add_text(JSON::stringify(e));
		} else {
			result.set_error("Failed to list: " + p);
		}
	} else if (action == "add_input") {
		String action_name = p_args.get("setting", "");
		if (action_name.is_empty()) {
			result.set_error("Missing setting (input action name)");
			return result;
		}
		Variant value_var = p_args.get("value", Dictionary());
		if (value_var.get_type() != Variant::DICTIONARY) {
			result.set_error("Input action value must be a dictionary");
			return result;
		}
		Dictionary value = value_var;
		float deadzone = (float)(double)value.get("deadzone", 0.5);

		Dictionary action_dict;
		action_dict["deadzone"] = deadzone;
		Array events;

		Variant key_val = value.get("keycode", Variant());
		if (key_val.get_type() != Variant::NIL) {
			uint32_t code = 0;
			if (key_val.get_type() == Variant::STRING) {
				code = (uint32_t)find_keycode(key_val);
			} else if (key_val.get_type() == Variant::INT || key_val.get_type() == Variant::FLOAT) {
				code = (uint32_t)(int64_t)key_val;
			}
			if (code != 0) {
				Ref<InputEventKey> key;
				key.instantiate();
				key->set_keycode((Key)code);
				events.push_back(key);
			}
		}
		action_dict["events"] = events;

		ProjectSettings::get_singleton()->set_setting("input/" + action_name, action_dict);
		ProjectSettings::get_singleton()->save();

		// Also register at runtime for immediate availability.
		InputMap *input_map = InputMap::get_singleton();
		if (!input_map->has_action(action_name)) {
			input_map->add_action(action_name, deadzone);
		} else {
			input_map->action_set_deadzone(action_name, deadzone);
			input_map->action_erase_events(action_name);
		}
		for (int i = 0; i < events.size(); i++) {
			Ref<InputEvent> ev = events[i];
			if (ev.is_valid()) {
				input_map->action_add_event(action_name, ev);
			}
		}
		result.add_text("Added input action '" + action_name + "' (deadzone " + String::num(deadzone) + ", " + itos(events.size()) + " event(s))");
	} else if (action == "add_autoload") {
		String name = p_args.get("setting", "");
		String p = p_args.get("path", "");
		if (name.is_empty() || p.is_empty()) {
			result.set_error("Missing setting (autoload name) or path");
			return result;
		}
		if (!validate_path(p)) {
			result.set_error("Invalid path: " + p);
			return result;
		}
		String normalized_path = normalize_path(p);
		if (!FileAccess::exists(normalized_path)) {
			result.set_error("Autoload file not found: " + normalized_path);
			return result;
		}
		String autoload_path = "*" + normalized_path;
		ProjectSettings::get_singleton()->set_setting("autoload/" + name, autoload_path);
		ProjectSettings::get_singleton()->set_as_internal("autoload/" + name, true);
		ProjectSettings::get_singleton()->save();
		result.add_text("Added autoload '" + name + "' -> " + autoload_path);
	} else if (action == "set_setting") {
		ProjectSettings::get_singleton()->set_setting(p_args.get("setting", ""), p_args.get("value", Variant()));
		ProjectSettings::get_singleton()->save();
		result.add_text("Saved setting");
	} else if (action == "open_editor") {
		List<String> args;
		args.push_back("--editor");
		args.push_back("--path");
		args.push_back(ProjectSettings::get_singleton()->get_resource_path());
		OS::get_singleton()->create_process(OS::get_singleton()->get_executable_path(), args);
		result.add_text("Opening editor");
	}
	return result;
}

MCPTools::ToolResult MCPTools::tool_game_control(const Dictionary &p_args) {
	String action = p_args.get("action", "");
	ToolResult result;
	if (action == "wait") {
		float secs = p_args.get("seconds", 1.0);
		OS::get_singleton()->delay_usec(secs * 1000000);
		result.add_text("Waited " + String::num(secs) + " seconds on server.");
		return result;
	}
	if (!MCPBridge::get_singleton()->is_client_connected()) {
		result.set_error("Game process not connected to bridge yet. Try action='wait' first.");
		return result;
	}
	Dictionary resp = MCPBridge::get_singleton()->send_command(action, p_args);
	if (resp.has("error")) {
		result.set_error(resp["error"]);
	} else if (resp.has("image_base64")) {
		Dictionary content;
		content["type"] = "image";
		content["data"] = resp["image_base64"];
		content["mimeType"] = "image/png";
		result.content.push_back(content);
	} else {
		result.add_text(JSON::stringify(resp, "  "));
	}
	return result;
}
