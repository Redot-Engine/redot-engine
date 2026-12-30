/**************************************************************************/
/*  unity_csharp.cpp                                                      */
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

#include "unity_csharp.h"

#include "core/variant/variant.h"

namespace {

bool _is_ident_start(char32_t p_c) {
	return (p_c >= 'a' && p_c <= 'z') || (p_c >= 'A' && p_c <= 'Z') || p_c == '_' || p_c == '@';
}

bool _is_ident_char(char32_t p_c) {
	return _is_ident_start(p_c) || (p_c >= '0' && p_c <= '9');
}

String _normalize_base_name(const String &p_raw) {
	String base = p_raw.strip_edges();
	// Strip generic arguments from the outermost type.
	const int generic = base.find("<");
	if (generic >= 0) {
		base = base.substr(0, generic);
	}
	const int qualified = base.rfind("::");
	if (qualified >= 0) {
		base = base.substr(qualified + 2);
	}
	const int dot = base.rfind(".");
	if (dot >= 0) {
		base = base.substr(dot + 1);
	}
	return base.strip_edges();
}

String _godot_base_for_unity_base(const String &p_base) {
	const String base = _normalize_base_name(p_base);
	if (base == "MonoBehaviour") {
		return String();
	}
	if (base == "ScriptableObject") {
		return "Resource";
	}
	if (base == "Button") {
		return "Button";
	}
	if (base == "Image" || base == "RawImage") {
		return "TextureRect";
	}
	if (base == "Text" || base == "TextMeshProUGUI" || base == "TMP_Text") {
		return "Label";
	}
	if (base == "Toggle") {
		return "CheckBox";
	}
	if (base == "Slider") {
		return "HSlider";
	}
	if (base == "ScrollRect") {
		return "ScrollContainer";
	}
	if (base == "Dropdown" || base == "TMP_Dropdown") {
		return "OptionButton";
	}
	if (base == "InputField" || base == "TMP_InputField") {
		return "LineEdit";
	}
	return String();
}

bool _is_editor_base(const String &p_base) {
	const String base = _normalize_base_name(p_base);
	return base == "Editor" || base == "EditorWindow" || base == "ScriptableWizard" || base == "AssetPostprocessor" ||
			base == "AssetModificationProcessor" || base == "EditorApplication" || base == "UnityEditor" ||
			base == "EditorSceneManager" || base == "PropertyDrawer" || base == "DecoratorDrawer";
}

// Blank out comments and string/char literals while preserving offsets.
String _mask_non_code(const String &p_source) {
	String mask = p_source;
	const int length = mask.length();
	int i = 0;
	while (i < length) {
		const char32_t c = mask[i];
		const char32_t next = i + 1 < length ? mask[i + 1] : 0;
		if (c == '/' && next == '/') {
			while (i < length && mask[i] != '\n') {
				mask[i++] = ' ';
			}
			continue;
		}
		if (c == '/' && next == '*') {
			mask[i++] = ' ';
			mask[i++] = ' ';
			while (i < length) {
				if (mask[i] == '*' && i + 1 < length && mask[i + 1] == '/') {
					mask[i++] = ' ';
					mask[i++] = ' ';
					break;
				}
				if (mask[i] != '\n') {
					mask[i] = ' ';
				}
				i++;
			}
			continue;
		}
		// Verbatim string: @"..."
		if (c == '@' && next == '"') {
			mask[i++] = ' ';
			mask[i++] = ' ';
			while (i < length) {
				if (mask[i] == '"') {
					if (i + 1 < length && mask[i + 1] == '"') {
						mask[i++] = ' ';
						mask[i++] = ' ';
						continue;
					}
					mask[i++] = ' ';
					break;
				}
				if (mask[i] != '\n') {
					mask[i] = ' ';
				}
				i++;
			}
			continue;
		}
		// Raw string literal: """..."""
		if (c == '"' && next == '"' && i + 2 < length && mask[i + 2] == '"') {
			int quotes = 0;
			while (i + quotes < length && mask[i + quotes] == '"') {
				quotes++;
			}
			for (int q = 0; q < quotes && i < length; q++) {
				mask[i++] = ' ';
			}
			int run = 0;
			while (i < length) {
				if (mask[i] == '"') {
					run++;
					mask[i] = ' ';
					i++;
					if (run >= quotes) {
						break;
					}
				} else {
					run = 0;
					if (mask[i] != '\n') {
						mask[i] = ' ';
					}
					i++;
				}
			}
			continue;
		}
		// Interpolated string prefix ($" or $@" or @$"): mask the prefix and
		// treat the literal as a string. Embedded expressions are rare enough
		// that masking the whole literal is preferable to false positives.
		if ((c == '$' && next == '"') || (c == '$' && next == '@' && i + 2 < length && mask[i + 2] == '"')) {
			const bool verbatim = next == '@';
			mask[i++] = ' ';
			if (verbatim) {
				mask[i++] = ' ';
			}
			mask[i++] = ' ';
			while (i < length) {
				if (!verbatim && mask[i] == '\\' && i + 1 < length) {
					mask[i++] = ' ';
					if (i < length) {
						mask[i++] = ' ';
					}
					continue;
				}
				if (mask[i] == '"') {
					if (verbatim && i + 1 < length && mask[i + 1] == '"') {
						mask[i++] = ' ';
						mask[i++] = ' ';
						continue;
					}
					mask[i++] = ' ';
					break;
				}
				if (mask[i] != '\n') {
					mask[i] = ' ';
				}
				i++;
			}
			continue;
		}
		if (c == '"' || c == '\'') {
			const char32_t quote = c;
			mask[i++] = ' ';
			while (i < length) {
				if (mask[i] == '\\' && i + 1 < length) {
					mask[i++] = ' ';
					if (i < length) {
						mask[i++] = ' ';
					}
					continue;
				}
				if (mask[i] == quote) {
					mask[i++] = ' ';
					break;
				}
				if (mask[i] != '\n') {
					mask[i] = ' ';
				}
				i++;
			}
			continue;
		}
		i++;
	}
	return mask;
}

String _read_identifier(const String &p_text, int &r_pos) {
	while (r_pos < p_text.length() && (p_text[r_pos] == ' ' || p_text[r_pos] == '\t')) {
		r_pos++;
	}
	if (r_pos >= p_text.length() || !_is_ident_start(p_text[r_pos])) {
		return String();
	}
	const int start = r_pos;
	while (r_pos < p_text.length() && _is_ident_char(p_text[r_pos])) {
		r_pos++;
	}
	String ident = p_text.substr(start, r_pos - start);
	if (ident.begins_with("@")) {
		ident = ident.substr(1);
	}
	return ident;
}

bool _has_unity_editor_usage(const String &p_source) {
	// Walk preprocessor lines so guarded `#if UNITY_EDITOR` blocks (which the
	// Redot C# compiler also excludes) are ignored.
	struct Conditional {
		bool editor_condition = false;
		bool in_editor_branch = false;
		bool seen_else = false;
	};
	Vector<Conditional> stack;
	bool skip_next_lines = false;

	const Vector<String> lines = p_source.split("\n");
	for (String line : lines) {
		const String trimmed = line.strip_edges();
		if (trimmed.begins_with("#")) {
			const String directive = trimmed.substr(1).strip_edges();
			if (directive.begins_with("if")) {
				const String condition = directive.substr(directive.begins_with("ifdef") || directive.begins_with("ifndef") ? 5 : 2).strip_edges();
				const bool editor_cond = condition.contains("UNITY_EDITOR");
				Conditional entry;
				entry.editor_condition = editor_cond;
				entry.in_editor_branch = editor_cond;
				stack.push_back(entry);
			} else if (directive.begins_with("elif") || directive.begins_with("else")) {
				if (!stack.is_empty()) {
					Conditional &top = stack.write[stack.size() - 1];
					if (top.editor_condition) {
						// The first branch was editor-only; the else/elif path is
						// runtime code.
						top.in_editor_branch = directive.begins_with("elif") && directive.contains("UNITY_EDITOR");
						top.seen_else = true;
					}
				}
			} else if (directive.begins_with("endif")) {
				if (!stack.is_empty()) {
					stack.remove_at(stack.size() - 1);
				}
			}
			continue;
		}
		bool in_editor = false;
		for (const Conditional &entry : stack) {
			if (entry.in_editor_branch) {
				in_editor = true;
				break;
			}
		}
		if (in_editor) {
			continue;
		}
		// Look at masked code only (drop comments and strings).
		const String masked = _mask_non_code(line);
		if (masked.contains("UnityEditor") || masked.contains("EditorGUILayout") || masked.contains("EditorGUI.") ||
				masked.contains("AssetDatabase") || masked.contains("SerializedObject") ||
				masked.contains("[MenuItem") || (masked.contains("MenuItem(") && masked.contains("[")) ||
				masked.contains("[CustomEditor") || (masked.contains("CustomEditor(") && masked.contains("["))) {
			return true;
		}
	}
	(void)skip_next_lines;
	return false;
}

struct ClassDecl {
	String name;
	String base;
	bool already_partial = false;
	int class_keyword_pos = -1;
};

struct ClassDeclReversePositionComparator {
	bool operator()(const ClassDecl &a, const ClassDecl &b) const {
		return a.class_keyword_pos > b.class_keyword_pos;
	}
};

Vector<ClassDecl> _find_classes(const String &p_source, const String &p_mask) {
	Vector<ClassDecl> classes;
	const int length = p_mask.length();
	int i = 0;
	while (i < length) {
		if (!_is_ident_start(p_mask[i])) {
			i++;
			continue;
		}
		const int token_start = i;
		while (i < length && _is_ident_char(p_mask[i])) {
			i++;
		}
		if (i - token_start != 5 || p_mask.substr(token_start, 5) != "class") {
			continue;
		}
		// Skip generic constraints (`where T : class`) and `class` inside
		// expressions (qualified names, typeof, etc.).
		int before = token_start - 1;
		while (before >= 0 && (p_mask[before] == ' ' || p_mask[before] == '\t' || p_mask[before] == '\r' || p_mask[before] == '\n')) {
			before--;
		}
		if (before < 0) {
			continue;
		}
		const char32_t prev = p_mask[before];
		if (prev == ':' || prev == ',' || prev == '.' || prev == '(' || prev == '<') {
			continue;
		}
		int name_pos = i;
		const String name = _read_identifier(p_source, name_pos);
		if (name.is_empty()) {
			// `class` used as a constraint token.
			continue;
		}
		// Read the header up to `{` or `;` to discover the base type.
		int header_pos = name_pos;
		String base;
		bool in_where = false;
		int angle_depth = 0;
		while (header_pos < length) {
			const char32_t c = p_mask[header_pos];
			if (c == '{' || c == ';') {
				break;
			}
			if (c == '<') {
				angle_depth++;
			} else if (c == '>' && angle_depth > 0) {
				angle_depth--;
			}
			if (angle_depth == 0 && _is_ident_start(c)) {
				const int word_start = header_pos;
				while (header_pos < length && _is_ident_char(p_mask[header_pos])) {
					header_pos++;
				}
				const String word = p_mask.substr(word_start, header_pos - word_start);
				if (word == "where") {
					in_where = true;
				}
				continue;
			}
			if (c == ':' && angle_depth == 0 && !in_where && base.is_empty()) {
				int base_pos = header_pos + 1;
				// Collect tokens up to `,`, `where`, or `{`.
				String base_text;
				int local_angle = 0;
				while (base_pos < length) {
					const char32_t bc = p_mask[base_pos];
					if (bc == '<') {
						local_angle++;
					} else if (bc == '>' && local_angle > 0) {
						local_angle--;
					}
					if (local_angle == 0 && (bc == ',' || bc == '{' || bc == ';')) {
						break;
					}
					if (local_angle == 0 && (p_mask.substr(base_pos, 5) == "where") &&
							(base_pos == 0 || !_is_ident_char(p_mask[base_pos - 1])) &&
							(base_pos + 5 >= length || !_is_ident_char(p_mask[base_pos + 5]))) {
						break;
					}
					base_text += String::chr(bc);
					base_pos++;
				}
				base = base_text.strip_edges();
				header_pos = base_pos;
				continue;
			}
			header_pos++;
		}

		const int line_start = p_mask.rfind("\n", token_start);
		const int scan_start = line_start >= 0 ? line_start + 1 : 0;
		bool already_partial = false;
		for (int check = scan_start; check + 7 <= token_start; check++) {
			if (p_mask[check] == 'p' && p_mask.substr(check, 7) == "partial") {
				const bool left_ok = check == 0 || !_is_ident_char(p_mask[check - 1]);
				const bool right_ok = check + 7 >= length || !_is_ident_char(p_mask[check + 7]);
				if (left_ok && right_ok) {
					already_partial = true;
					break;
				}
			}
		}
		// Modifiers may also be split across lines, e.g. `partial\nclass Foo`.
		if (!already_partial) {
			int before_token = token_start - 1;
			while (before_token >= 0) {
				const char32_t bc = p_mask[before_token];
				if (bc == ' ' || bc == '\t' || bc == '\r' || bc == '\n') {
					before_token--;
					continue;
				}
				if (_is_ident_char(bc)) {
					int word_end = before_token + 1;
					while (before_token >= 0 && _is_ident_char(p_mask[before_token])) {
						before_token--;
					}
					if (p_mask.substr(before_token + 1, word_end - before_token - 1) == "partial") {
						already_partial = true;
					}
					continue;
				}
				break;
			}
		}

		ClassDecl declaration;
		declaration.name = name;
		declaration.base = base;
		declaration.already_partial = already_partial;
		declaration.class_keyword_pos = token_start;
		classes.push_back(declaration);
	}
	return classes;
}

// Detects files that only declare non-class data types (enums, structs,
// interfaces, records or delegates). Unity projects commonly keep shared data
// types in such files; they need no Godot-specific rewriting and are copied
// into the converted project verbatim.
String _find_data_type_name(const String &p_source, const String &p_mask) {
	const int length = p_mask.length();
	int i = 0;
	while (i < length) {
		if (!_is_ident_start(p_mask[i])) {
			i++;
			continue;
		}
		const int token_start = i;
		while (i < length && _is_ident_char(p_mask[i])) {
			i++;
		}
		const String word = p_mask.substr(token_start, i - token_start);
		if (word != "struct" && word != "enum" && word != "interface" && word != "record" && word != "delegate") {
			continue;
		}
		int before = token_start - 1;
		while (before >= 0 && (p_mask[before] == ' ' || p_mask[before] == '\t' || p_mask[before] == '\r' || p_mask[before] == '\n')) {
			before--;
		}
		if (before >= 0 && (p_mask[before] == '.' || p_mask[before] == ':' || p_mask[before] == ',' || p_mask[before] == '(')) {
			continue;
		}
		int name_pos = i;
		while (name_pos < length && (p_mask[name_pos] == ' ' || p_mask[name_pos] == '\t' || p_mask[name_pos] == '\r' || p_mask[name_pos] == '\n')) {
			name_pos++;
		}
		// Skip modifiers that may appear before a record or delegate return type.
		const String name = _read_identifier(p_source, name_pos);
		if (!name.is_empty()) {
			return name;
		}
	}
	return String();
}

} // namespace

bool UnityCSharpConverter::is_editor_path(const String &p_path) {
	String path = p_path.replace_char('\\', '/').to_lower();
	if (path.begins_with("editor/")) {
		return true;
	}
	return path.contains("/editor/") || path.ends_with("/editor");
}

bool UnityCSharpConverter::is_editor_script(const String &p_path, const String &p_source) {
	if (is_editor_path(p_path)) {
		return true;
	}
	return _has_unity_editor_usage(p_source);
}

UnityCSharpConverter::Result UnityCSharpConverter::convert(const String &p_csharp, const String &p_expected_class) {
	Result result;
	String source = p_csharp;
	if (source.begins_with("\xEF\xBB\xBF")) {
		source = source.substr(1);
	}
	// Unity projects frequently use CRLF line endings; normalize so generated
	// files are stable across platforms.
	source = source.replace("\r\n", "\n").replace("\r", "\n");

	if (_has_unity_editor_usage(source)) {
		result.editor_script = true;
		result.skipped = true;
		result.warnings.push_back("Editor-only C# script skipped; recreate editor tooling inside Redot's editor.");
		return result;
	}

	const String mask = _mask_non_code(source);
	const Vector<ClassDecl> classes = _find_classes(source, mask);
	if (classes.is_empty()) {
		const String data_type_name = _find_data_type_name(source, mask);
		if (!data_type_name.is_empty()) {
			// Data-only script (enums, structs, interfaces, ...): keep it as-is.
			bool valid_identifier = !p_expected_class.is_empty() && _is_ident_start(p_expected_class[0]);
			for (int i = 1; valid_identifier && i < p_expected_class.length(); i++) {
				valid_identifier = _is_ident_char(p_expected_class[i]);
			}
			result.class_name = valid_identifier ? p_expected_class : data_type_name;
			result.code = source;
			result.success = true;
			return result;
		}
		result.warnings.push_back("No class or data type declaration found in C# script; the file was skipped.");
		result.skipped = true;
		return result;
	}

	// Pick the primary script class: prefer one matching the file basename, then
	// the class deriving a Unity behaviour, then the first class.
	int primary_index = -1;
	for (int i = 0; i < classes.size(); i++) {
		if (!p_expected_class.is_empty() && classes[i].name == p_expected_class) {
			primary_index = i;
			break;
		}
	}
	if (primary_index < 0) {
		for (int i = 0; i < classes.size(); i++) {
			const String base = _normalize_base_name(classes[i].base);
			if (base == "MonoBehaviour" || base == "ScriptableObject") {
				primary_index = i;
				break;
			}
		}
	}
	if (primary_index < 0) {
		primary_index = 0;
	}
	const ClassDecl &primary = classes[primary_index];
	result.class_name = primary.name;
	result.base_name = _normalize_base_name(primary.base);
	result.godot_base = _godot_base_for_unity_base(primary.base);
	result.is_behaviour = result.base_name == "MonoBehaviour" || (!result.godot_base.is_empty() && result.godot_base != "Resource");
	result.is_scriptable_object = result.base_name == "ScriptableObject";

	if (_is_editor_base(primary.base)) {
		result.editor_script = true;
		result.skipped = true;
		result.warnings.push_back(vformat("Editor script deriving '%s' skipped.", primary.base));
		return result;
	}

	// Godot's C# source generator requires every GodotObject-derived class,
	// and outer classes containing nested Godot classes, to be `partial`.
	// Marking every class declaration partial is safe for ordinary C# too.
	String code = source;
	Vector<ClassDecl> insertions = classes;
	insertions.sort_custom<ClassDeclReversePositionComparator>();
	for (const ClassDecl &declaration : insertions) {
		if (declaration.already_partial) {
			continue;
		}
		code = code.insert(declaration.class_keyword_pos, "partial ");
	}
	if (classes.size() > 1) {
		result.warnings.push_back(vformat("C# script declares %d classes; Godot only attaches the class matching the file name ('%s').", classes.size(), result.class_name));
	}

	// Keep the original UnityEngine imports; the compatibility layer provides
	// those namespaces. Ensure MonoBehaviour-derived scripts remain in a global
	// class that the source generator names after the file.
	if (result.code.is_empty()) {
		result.code = "// Converted from Unity C# by the Redot Unity importer.\n" + code;
	} else {
		result.code = code;
	}
	result.success = true;
	return result;
}
