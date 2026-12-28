/**************************************************************************/
/*  unity_csharp_script.h                                                 */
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

#include "core/object/script_language.h"

/// Lightweight script resource used while packing converted Unity scenes.
///
/// The local build can run without the mono module, so a real `CSharpScript`
/// cannot be loaded. This proxy carries the `.cs` path and serializes as
/// `type="CSharpScript"` in `.tscn` files; when the baked project is opened in
/// a C#-enabled Redot editor the real script at that path is resolved.
class UnityCSharpScriptProxy : public Script {
	GDCLASS(UnityCSharpScriptProxy, Script);

	String script_class_name;
	String instance_base_type;

protected:
	static void _bind_methods() {}

public:
	void configure(const String &p_class_name, const String &p_base_type) {
		script_class_name = p_class_name;
		instance_base_type = p_base_type.is_empty() ? String("Node") : p_base_type;
	}

	String get_class_name_hint() const { return script_class_name; }

	bool can_instantiate() const override { return false; }
	Ref<Script> get_base_script() const override { return Ref<Script>(); }
	StringName get_global_name() const override { return StringName(script_class_name); }
	bool inherits_script(const Ref<Script> &) const override { return false; }
	StringName get_instance_base_type() const override { return instance_base_type; }
	ScriptInstance *instance_create(Object *) override { return nullptr; }
	bool instance_has(const Object *) const override { return false; }
	bool has_source_code() const override { return false; }
	String get_source_code() const override { return String(); }
	void set_source_code(const String &) override {}
	Error reload(bool) override { return OK; }
#ifdef TOOLS_ENABLED
	StringName get_doc_class_name() const override { return StringName(); }
	Vector<DocData::ClassDoc> get_documentation() const override { return Vector<DocData::ClassDoc>(); }
	String get_class_icon_path() const override { return String(); }
#endif
	bool has_method(const StringName &) const override { return false; }
	MethodInfo get_method_info(const StringName &) const override { return MethodInfo(); }
	bool is_tool() const override { return false; }
	bool is_valid() const override { return true; }
	bool is_abstract() const override { return false; }
	ScriptLanguage *get_language() const override { return nullptr; }
	bool has_script_signal(const StringName &) const override { return false; }
	void get_script_signal_list(List<MethodInfo> *) const override {}
	bool get_property_default_value(const StringName &, Variant &) const override { return false; }
	void get_script_method_list(List<MethodInfo> *) const override {}
	void get_script_property_list(List<PropertyInfo> *) const override {}
	const Variant get_rpc_config() const override { return Variant(); }

	String get_save_class() const override { return "CSharpScript"; }
};
