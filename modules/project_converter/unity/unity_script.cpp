/**************************************************************************/
/*  unity_script.cpp                                                      */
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

#include "unity_script.h"

#include "core/object/class_db.h"
#include "core/templates/hash_map.h"
#include "core/templates/hash_set.h"

namespace {

String _tabs(int p_count) {
	String s;
	for (int i = 0; i < p_count; i++) {
		s += "\t";
	}
	return s;
}

bool _is_identifier_char(char32_t p_char) {
	return (p_char >= 'a' && p_char <= 'z') || (p_char >= 'A' && p_char <= 'Z') || (p_char >= '0' && p_char <= '9') || p_char == '_';
}

bool _is_identifier_start(char32_t p_char) {
	return (p_char >= 'a' && p_char <= 'z') || (p_char >= 'A' && p_char <= 'Z') || p_char == '_';
}

int _find_top_level(const String &p_text, char32_t p_char, int p_start = 0) {
	int depth = 0;
	bool in_single = false;
	bool in_double = false;
	for (int i = p_start; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_double) {
			if (c == '\\') {
				i++;
			} else if (c == '"') {
				in_double = false;
			}
			continue;
		}
		if (in_single) {
			if (c == '\'') {
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_double = true;
		} else if (c == '\'') {
			in_single = true;
		} else if (c == '(' || c == '[' || c == '{') {
			depth++;
		} else if (c == ')' || c == ']' || c == '}') {
			depth--;
		} else if (c == p_char && depth == 0) {
			return i;
		}
	}
	return -1;
}

// Finds a plain assignment `=` at top level (not `==`, `!=`, `<=`, `>=`,
// `=>` or compound assignment operators), starting the scan at p_start.
int _find_plain_assignment(const String &p_text, int p_start) {
	int depth = 0;
	bool in_single = false;
	bool in_double = false;
	for (int i = p_start; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_double) {
			if (c == '\\') {
				i++;
			} else if (c == '"') {
				in_double = false;
			}
			continue;
		}
		if (in_single) {
			if (c == '\\') {
				i++;
			} else if (c == '\'') {
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_double = true;
			continue;
		}
		if (c == '\'') {
			in_single = true;
			continue;
		}
		if (c == '(' || c == '[' || c == '{') {
			depth++;
			continue;
		}
		if (c == ')' || c == ']' || c == '}') {
			depth--;
			continue;
		}
		if (depth == 0 && c == '=') {
			const char32_t prev = i > 0 ? p_text[i - 1] : 0;
			const char32_t next = i + 1 < p_text.length() ? p_text[i + 1] : 0;
			if (next == '=' || next == '>') {
				continue;
			}
			if (prev == '=' || prev == '!' || prev == '<' || prev == '>' || prev == '+' || prev == '-' ||
					prev == '*' || prev == '/' || prev == '%' || prev == '&' || prev == '|' || prev == '^') {
				continue;
			}
			return i;
		}
	}
	return -1;
}

// Finds the `)` matching the `(` at p_open, ignoring parentheses inside strings.
int _find_matching_paren(const String &p_text, int p_open) {
	int depth = 0;
	bool in_single = false;
	bool in_double = false;
	for (int i = p_open; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_double) {
			if (c == '\\') {
				i++;
			} else if (c == '"') {
				in_double = false;
			}
			continue;
		}
		if (in_single) {
			if (c == '\'') {
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_double = true;
		} else if (c == '\'') {
			in_single = true;
		} else if (c == '(') {
			depth++;
		} else if (c == ')') {
			depth--;
			if (depth == 0) {
				return i;
			}
		}
	}
	return -1;
}

// Finds the `}` matching the `{` at p_open, ignoring braces inside strings.
int _find_matching_brace_string(const String &p_text, int p_open) {
	int depth = 0;
	bool in_string = false;
	bool in_single = false;
	for (int i = p_open; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_string || in_single) {
			if (c == '\\' && i + 1 < p_text.length()) {
				i++;
			} else if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_string = true;
		} else if (c == '\'') {
			in_single = true;
		} else if (c == '{') {
			depth++;
		} else if (c == '}') {
			depth--;
			if (depth == 0) {
				return i;
			}
		}
	}
	return -1;
}

Array _split_top_level(const String &p_text, char32_t p_separator) {
	Array result;
	String current;
	int depth = 0;
	bool in_single = false;
	bool in_double = false;
	for (int i = 0; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_double) {
			current += c;
			if (c == '\\' && i + 1 < p_text.length()) {
				current += p_text[++i];
			} else if (c == '"') {
				in_double = false;
			}
			continue;
		}
		if (in_single) {
			current += c;
			if (c == '\'') {
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_double = true;
			current += c;
		} else if (c == '\'') {
			in_single = true;
			current += c;
		} else if (c == '(' || c == '[' || c == '{') {
			depth++;
			current += c;
		} else if (c == ')' || c == ']' || c == '}') {
			depth--;
			current += c;
		} else if (c == p_separator && depth == 0) {
			result.push_back(current.strip_edges());
			current = String();
		} else {
			current += c;
		}
	}
	if (!current.strip_edges().is_empty()) {
		result.push_back(current.strip_edges());
	}
	return result;
}

String _strip_attributes(const String &p_line) {
	const Vector<String> lines = p_line.split("\n");
	Vector<String> result;
	for (int li = 0; li < lines.size(); li++) {
		String text = lines[li];
		bool stripped = true;
		while (stripped) {
			stripped = false;
			int start = 0;
			while (start < text.length() && (text[start] == ' ' || text[start] == '\t')) {
				start++;
			}
			if (start >= text.length() || text[start] != '[') {
				break;
			}
			int depth = 0;
			int end = -1;
			bool in_string = false;
			for (int i = start; i < text.length(); i++) {
				const char32_t c = text[i];
				if (in_string) {
					if (c == '\\' && i + 1 < text.length()) {
						i++;
					} else if (c == '"') {
						in_string = false;
					}
					continue;
				}
				if (c == '"') {
					in_string = true;
				} else if (c == '[') {
					depth++;
				} else if (c == ']') {
					depth--;
					if (depth == 0) {
						end = i;
						break;
					}
				}
			}
			if (end == -1) {
				break;
			}
			text = text.substr(0, start) + text.substr(end + 1);
			stripped = true;
		}
		result.push_back(text.strip_edges());
	}
	String joined;
	for (int i = 0; i < result.size(); i++) {
		if (i > 0) {
			joined += "\n";
		}
		joined += result[i];
	}
	return joined.strip_edges();
}

// Removes a trailing `//` comment from a line of code while respecting string
// and character literals. Used before classifying fields and statements so a
// comment after the semicolon does not hide the declaration.
String _strip_inline_comment(const String &p_line) {
	bool in_string = false;
	bool in_single = false;
	for (int i = 0; i < p_line.length(); i++) {
		const char32_t c = p_line[i];
		if (in_string || in_single) {
			if (c == '\\' && i + 1 < p_line.length()) {
				i++;
				continue;
			}
			if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_string = true;
		} else if (c == '\'') {
			in_single = true;
		} else if (c == '/' && i + 1 < p_line.length() && p_line[i + 1] == '/') {
			return p_line.substr(0, i).strip_edges();
		}
	}
	return p_line.strip_edges();
}

String _remove_modifiers(const String &p_text) {
	static const char *modifiers[] = {
		"public", "private", "protected", "internal", "static", "virtual", "override",
		"abstract", "sealed", "async", "extern", "unsafe", "new", "partial", "readonly",
		"const", "volatile", "event"
	};
	// Only strip leading modifiers: initializers such as `= new List<T>()`
	// must keep their `new` keyword so the expression converter can rewrite
	// them into GDScript literals rather than leaving `List()` calls behind.
	String result = p_text.strip_edges();
	bool stripped = true;
	while (stripped) {
		stripped = false;
		for (const char *modifier : modifiers) {
			const String token = String(modifier) + " ";
			if (result.begins_with(token)) {
				result = result.substr(token.length()).strip_edges();
				stripped = true;
			}
		}
	}
	return result;
}

// Removes comments so declarations mentioned in documentation text are not
// mistaken for real code. Newlines are preserved to keep line structure.
// Removes `/* ... */` block comments while preserving string literals, line
// comments and line breaks. Unity scripts frequently embed block comments in
// the middle of expressions, which GDScript does not accept.
String _strip_block_comments(const String &p_source) {
	String out;
	bool in_block = false;
	bool in_line = false;
	bool in_string = false;
	bool in_char = false;
	for (int i = 0; i < p_source.length(); i++) {
		const char32_t c = p_source[i];
		if (in_block) {
			if (c == '*' && i + 1 < p_source.length() && p_source[i + 1] == '/') {
				in_block = false;
				i++;
				out += ' ';
			} else if (c == '\n') {
				out += '\n';
			}
			continue;
		}
		if (in_line) {
			out += c;
			if (c == '\n') {
				in_line = false;
			}
			continue;
		}
		if (in_string) {
			out += c;
			if (c == '\\' && i + 1 < p_source.length()) {
				out += p_source[++i];
			} else if (c == '"') {
				in_string = false;
			}
			continue;
		}
		if (in_char) {
			out += c;
			if (c == '\\' && i + 1 < p_source.length()) {
				out += p_source[++i];
			} else if (c == '\'') {
				in_char = false;
			}
			continue;
		}
		if (c == '/' && i + 1 < p_source.length() && p_source[i + 1] == '/') {
			in_line = true;
			out += c;
			out += p_source[++i];
			continue;
		}
		if (c == '/' && i + 1 < p_source.length() && p_source[i + 1] == '*') {
			in_block = true;
			i++;
			continue;
		}
		if (c == '"') {
			in_string = true;
		} else if (c == '\'') {
			in_char = true;
		}
		out += c;
	}
	return out;
}

String _strip_code_comments(const String &p_source) {
	String out;
	bool in_block = false;
	bool in_line = false;
	bool in_string = false;
	for (int i = 0; i < p_source.length(); i++) {
		const char32_t c = p_source[i];
		if (in_block) {
			if (c == '*' && i + 1 < p_source.length() && p_source[i + 1] == '/') {
				in_block = false;
				i++;
			} else if (c == '\n') {
				out += '\n';
			}
			continue;
		}
		if (in_line) {
			if (c == '\n') {
				in_line = false;
				out += '\n';
			}
			continue;
		}
		if (in_string) {
			out += c;
			if (c == '\\' && i + 1 < p_source.length()) {
				out += p_source[++i];
			} else if (c == '"') {
				in_string = false;
			}
			continue;
		}
		if (c == '/' && i + 1 < p_source.length() && p_source[i + 1] == '/') {
			in_line = true;
			i++;
			continue;
		}
		if (c == '/' && i + 1 < p_source.length() && p_source[i + 1] == '*') {
			in_block = true;
			i++;
			continue;
		}
		if (c == '"') {
			in_string = true;
		}
		out += c;
	}
	return out;
}

String _map_type(const String &p_type) {
	String type = p_type.strip_edges().replace("System.Collections.Generic.", "");
	if (type.ends_with("?")) {
		type = type.substr(0, type.length() - 1);
	}
	if (type.begins_with("List<") || type.begins_with("IList<") || type.begins_with("IEnumerable<")) {
		return "Array";
	}
	if (type.ends_with("[]")) {
		return "Array";
	}
	if (type == "int" || type == "long" || type == "short" || type == "byte" || type == "uint") {
		return "int";
	}
	if (type == "float" || type == "double" || type == "decimal") {
		return "float";
	}
	if (type == "bool") {
		return "bool";
	}
	if (type == "string" || type == "String") {
		return "String";
	}
	if (type == "Vector2") {
		return "Vector2";
	}
	if (type == "Vector3") {
		return "Vector3";
	}
	if (type == "Vector4") {
		return "Vector4";
	}
	if (type == "Quaternion") {
		return "Quaternion";
	}
	if (type == "Color") {
		return "Color";
	}
	if (type == "GameObject" || type == "Transform" || type == "MonoBehaviour") {
		return "Node";
	}
	if (type == "Rigidbody") {
		return "RigidBody3D";
	}
	if (type == "CharacterController") {
		return "CharacterBody3D";
	}
	if (type == "AudioSource") {
		return "AudioStreamPlayer3D";
	}
	if (type == "Animator") {
		return "AnimationPlayer";
	}
	if (type == "Camera") {
		return "Camera3D";
	}
	if (type == "Light") {
		// Light3D is abstract; a script that creates a light usually wants a
		// plain point light.
		return "OmniLight3D";
	}
	if (type == "Collider" || type == "BoxCollider" || type == "SphereCollider" || type == "CapsuleCollider" || type == "MeshCollider" || type == "Collision") {
		return "CollisionShape3D";
	}
	if (type == "ScriptableObject") {
		return "Resource";
	}
	if (type.contains("[") || type.begins_with("Dictionary<") || type.begins_with("IDictionary<") ||
			type.begins_with("HashSet<") || type.begins_with("Queue<") || type.begins_with("Stack<")) {
		return type.begins_with("Dictionary<") || type.begins_with("IDictionary<") ? "Dictionary" : "Array";
	}
	if (type == "var" || type == "object" || type == "Object") {
		return String();
	}
	// Unknown user-defined classes, structs and enums cannot be referenced from
	// the generated script. Returning an empty mapping lets callers omit the
	// type annotation, which keeps the result parseable for manual porting.
	return String();
}

String _default_value_for_type(const String &p_type) {
	if (p_type == "int") {
		return "0";
	}
	if (p_type == "float") {
		return "0.0";
	}
	if (p_type == "bool") {
		return "false";
	}
	if (p_type == "String") {
		return "\"\"";
	}
	if (p_type == "Vector2") {
		return "Vector2.ZERO";
	}
	if (p_type == "Vector3") {
		return "Vector3.ZERO";
	}
	if (p_type == "Vector4") {
		return "Vector4.ZERO";
	}
	if (p_type == "Quaternion") {
		return "Quaternion.IDENTITY";
	}
	if (p_type == "Color") {
		return "Color.WHITE";
	}
	if (p_type == "Array") {
		return "[]";
	}
	return "null";
}

String _convert_interpolated(const String &p_expr) {
	String result;
	int i = 0;
	bool in_string = false;
	bool in_single = false;
	while (i < p_expr.length()) {
		if (in_string || in_single) {
			const char32_t sc = p_expr[i];
			result += sc;
			if (sc == '\\' && i + 1 < p_expr.length()) {
				result += p_expr[++i];
			} else if ((in_string && sc == '"') || (in_single && sc == '\'')) {
				in_string = false;
				in_single = false;
			}
			i++;
			continue;
		}
		if (p_expr[i] == '\'') {
			in_single = true;
			result += p_expr[i++];
			continue;
		}
		if (p_expr[i] == '"') {
			in_string = true;
			result += p_expr[i++];
			continue;
		}
		if (p_expr[i] == '$' && i + 1 < p_expr.length() && p_expr[i + 1] == '"') {
			int j = i + 2;
			String literal;
			Array parts;
			while (j < p_expr.length() && p_expr[j] != '"') {
				if (p_expr[j] == '\\' && j + 1 < p_expr.length()) {
					literal += p_expr[j];
					literal += p_expr[j + 1];
					j += 2;
					continue;
				}
				if (p_expr[j] == '{' && j + 1 < p_expr.length() && p_expr[j + 1] == '{') {
					literal += '{';
					j += 2;
					continue;
				}
				if (p_expr[j] == '}' && j + 1 < p_expr.length() && p_expr[j + 1] == '}') {
					literal += '}';
					j += 2;
					continue;
				}
				if (p_expr[j] == '{') {
					int end = j + 1;
					int depth = 1;
					while (end < p_expr.length() && depth > 0) {
						if (p_expr[end] == '{') {
							depth++;
						} else if (p_expr[end] == '}') {
							depth--;
						}
						end++;
					}
					if (!literal.is_empty()) {
						parts.push_back("\"" + literal + "\"");
						literal = String();
					}
					String inner = p_expr.substr(j + 1, end - j - 2);
					// Drop alignment/format specifiers (`{value:0.00}`, `{value,5}`).
					int inner_depth = 0;
					bool inner_string = false;
					int cut = -1;
					for (int k = 0; k < inner.length(); k++) {
						const char32_t ic = inner[k];
						if (inner_string) {
							if (ic == '\\' && k + 1 < inner.length()) {
								k++;
							} else if (ic == '"') {
								inner_string = false;
							}
							continue;
						}
						if (ic == '"') {
							inner_string = true;
						} else if (ic == '(' || ic == '[') {
							inner_depth++;
						} else if (ic == ')' || ic == ']') {
							if (inner_depth > 0) {
								inner_depth--;
							}
						} else if (inner_depth == 0 && (ic == ':' || ic == ',')) {
							cut = k;
							break;
						}
					}
					if (cut != -1) {
						inner = inner.substr(0, cut);
					}
					inner = inner.strip_edges();
					if (inner.is_empty()) {
						inner = "\"\"";
					}
					parts.push_back("str(" + inner + ")");
					j = end;
					continue;
				}
				literal += p_expr[j];
				j++;
			}
			if (!literal.is_empty() || parts.is_empty()) {
				parts.push_back("\"" + literal + "\"");
			}
			if (parts.size() == 1) {
				result += String(parts[0]);
			} else {
				result += "(";
				for (int p = 0; p < parts.size(); p++) {
					if (p > 0) {
						result += " + ";
					}
					result += String(parts[p]);
				}
				result += ")";
			}
			i = (j < p_expr.length()) ? j + 1 : j;
			continue;
		}
		result += p_expr[i];
		i++;
	}
	return result;
}

String _convert_expression(const String &p_expr);
String _convert_statement(const String &p_statement, int p_indent, Vector<String> &r_out, bool p_in_method);
String _convert_block_lambdas(const String &p_expr);
String _convert_body(const String &p_body, int p_base_indent);
int _receiver_start(const String &p_expr, int p_dot);
String _sanitize_lambda_param(const String &p_param);
String _sanitize_lambda_params(const String &p_params);

// Like `_split_top_level`, but also treats balanced generic type argument
// lists (`Dictionary<string, Transform>` or `Action<Transform, float>`) as a
// single unit so commas inside them do not split parameters or declarators.
Array _split_top_level_types(const String &p_text, char32_t p_separator) {
	Array result;
	String current;
	int depth = 0;
	int angle = 0;
	bool in_single = false;
	bool in_double = false;
	for (int i = 0; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_double) {
			current += c;
			if (c == '\\' && i + 1 < p_text.length()) {
				current += p_text[++i];
			} else if (c == '"') {
				in_double = false;
			}
			continue;
		}
		if (in_single) {
			current += c;
			if (c == '\'') {
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_double = true;
			current += c;
		} else if (c == '\'') {
			in_single = true;
			current += c;
		} else if (c == '(' || c == '[' || c == '{') {
			depth++;
			current += c;
		} else if (c == ')' || c == ']' || c == '}') {
			depth--;
			current += c;
		} else if (c == '<' && i > 0 && _is_identifier_char(p_text[i - 1])) {
			angle++;
			current += c;
		} else if (c == '>' && angle > 0) {
			angle--;
			current += c;
		} else if (c == p_separator && depth == 0 && angle == 0) {
			result.push_back(current.strip_edges());
			current = String();
		} else {
			current += c;
		}
	}
	if (!current.strip_edges().is_empty()) {
		result.push_back(current.strip_edges());
	}
	return result;
}

// Splits a declaration (`Dictionary<string, Transform> map`) into its type and
// declared name, only breaking at whitespace outside `<...>`, `[...]` and
// `(...)`. Returns false when there is no separate type and name.
bool _split_type_and_name(const String &p_text, String &r_type, String &r_name) {
	const String text = p_text.strip_edges();
	int angle = 0;
	int paren = 0;
	int square = 0;
	bool in_string = false;
	int split = -1;
	for (int i = 0; i < text.length(); i++) {
		const char32_t c = text[i];
		if (in_string) {
			if (c == '\\' && i + 1 < text.length()) {
				i++;
			} else if (c == '"') {
				in_string = false;
			}
			continue;
		}
		if (c == '"') {
			in_string = true;
		} else if (c == '<') {
			angle++;
		} else if (c == '>') {
			if (angle > 0) {
				angle--;
			}
		} else if (c == '(') {
			paren++;
		} else if (c == ')') {
			if (paren > 0) {
				paren--;
			}
		} else if (c == '[') {
			square++;
		} else if (c == ']') {
			if (square > 0) {
				square--;
			}
		} else if (c == ' ' || c == '\t') {
			if (angle == 0 && paren == 0 && square == 0) {
				split = i;
			}
		}
	}
	if (split == -1) {
		r_type = String();
		r_name = text;
		return false;
	}
	r_type = text.substr(0, split).strip_edges();
	r_name = text.substr(split + 1).strip_edges();
	return !r_type.is_empty() && !r_name.is_empty();
}

// Strips C# parameter modifiers (`ref`, `out`, `in`, `params`, `this`) only
// when they are standalone leading words; a plain substring replace would
// corrupt types such as `CityLayout layout` ("Lay[out ]layout").
String _strip_param_modifiers(const String &p_text) {
	String text = p_text.strip_edges();
	static const char *const modifiers[] = { "ref", "out", "in", "params", "this" };
	bool stripped = true;
	while (stripped) {
		stripped = false;
		for (const char *modifier : modifiers) {
			const String token = String(modifier) + " ";
			if (text.begins_with(token)) {
				text = text.substr(token.length()).strip_edges();
				stripped = true;
			}
		}
	}
	return text;
}

// Rewrites `receiver.Name(args)` into `helper(receiver, args)`. With
// `p_self_if_bare`, a call without an explicit receiver (`Name(args)`) is
// treated as a call on `self`.
String _rewrite_method_call(const String &p_expr, const String &p_method, const String &p_helper, bool p_self_if_bare = false) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find(p_method + "(", search);
		if (pos == -1) {
			break;
		}
		const bool boundary_before = pos == 0 || !_is_identifier_char(expr[pos - 1]);
		if (!boundary_before) {
			search = pos + p_method.length();
			continue;
		}
		const int open = pos + p_method.length();
		const int close = _find_matching_paren(expr, open);
		if (close == -1) {
			break;
		}
		int before = pos - 1;
		while (before >= 0 && (expr[before] == ' ' || expr[before] == '\t')) {
			before--;
		}
		String replacement;
		int replace_start = pos;
		if (before >= 0 && expr[before] == '.') {
			const int recv_start = _receiver_start(expr, before);
			if (recv_start == -1) {
				search = pos + p_method.length();
				continue;
			}
			const String receiver = expr.substr(recv_start, before - recv_start).strip_edges();
			const String args = expr.substr(open + 1, close - open - 1).strip_edges();
			replacement = args.is_empty() ? vformat("%s(%s)", p_helper, receiver) : vformat("%s(%s, %s)", p_helper, receiver, args);
			replace_start = recv_start;
		} else if (p_self_if_bare) {
			const String args = expr.substr(open + 1, close - open - 1).strip_edges();
			replacement = args.is_empty() ? vformat("%s(self)", p_helper) : vformat("%s(self, %s)", p_helper, args);
		} else {
			search = pos + p_method.length();
			continue;
		}
		expr = expr.substr(0, replace_start) + replacement + expr.substr(close + 1);
		search = replace_start + replacement.length();
	}
	return expr;
}

// Converts `receiver.ToString(args)` / `receiver.ToString()` into `str(receiver)`
// because Redot has no per-type `ToString` method with format arguments.
String _convert_to_string_calls(const String &p_expr) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find(".ToString(", search);
		if (pos == -1) {
			break;
		}
		const int open = pos + 9;
		const int close = _find_matching_paren(expr, open);
		if (close == -1) {
			break;
		}
		const int recv_start = _receiver_start(expr, pos);
		if (recv_start == -1) {
			search = pos + 10;
			continue;
		}
		const String receiver = expr.substr(recv_start, pos - recv_start).strip_edges();
		const String replacement = "str(" + receiver + ")";
		expr = expr.substr(0, recv_start) + replacement + expr.substr(close + 1);
		search = recv_start + replacement.length();
	}
	return expr;
}

// Rewrites `nameof(symbol)` to the symbol's string name.
String _convert_nameof_calls(const String &p_expr) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find("nameof(", search);
		if (pos == -1) {
			break;
		}
		const bool boundary_before = pos == 0 || !_is_identifier_char(expr[pos - 1]);
		if (!boundary_before) {
			search = pos + 7;
			continue;
		}
		const int open = pos + 6;
		const int close = _find_matching_paren(expr, open);
		if (close == -1) {
			break;
		}
		String inner = expr.substr(open + 1, close - open - 1).strip_edges();
		const int dot = inner.rfind(".");
		if (dot != -1) {
			inner = inner.substr(dot + 1);
		}
		const String replacement = "\"" + inner + "\"";
		expr = expr.substr(0, pos) + replacement + expr.substr(close + 1);
		search = pos + replacement.length();
	}
	return expr;
}

// Replaces a member access such as `.Count` only when it is not the prefix of
// a longer identifier (`.Countdown` must stay untouched).
String _replace_member_access(const String &p_expr, const String &p_member, const String &p_replacement) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find(p_member, search);
		if (pos == -1) {
			break;
		}
		const int after = pos + p_member.length();
		if (after < expr.length() && _is_identifier_char(expr[after])) {
			search = after;
			continue;
		}
		expr = expr.substr(0, pos) + p_replacement + expr.substr(after);
		search = pos + p_replacement.length();
	}
	return expr;
}

// Drops C# `expr as Type` casts, keeping the expression. GDScript is
// dynamically typed, so the cast only adds syntax the parser rejects.
String _strip_as_casts(const String &p_expr) {
	String out;
	bool in_string = false;
	bool in_single = false;
	for (int i = 0; i < p_expr.length(); i++) {
		const char32_t c = p_expr[i];
		if (in_string || in_single) {
			out += c;
			if (c == '\\' && i + 1 < p_expr.length()) {
				out += p_expr[++i];
			} else if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_string = true;
			out += c;
			continue;
		}
		if (c == '\'') {
			in_single = true;
			out += c;
			continue;
		}
		if (c == ' ' && p_expr.substr(i, 4) == " as " && i + 4 < p_expr.length() && _is_identifier_start(p_expr[i + 4])) {
			int k = i + 4;
			int angle = 0;
			int end = k;
			while (end < p_expr.length()) {
				const char32_t d = p_expr[end];
				if (_is_identifier_char(d) || d == '.' || d == '?' || d == '[' || d == ']') {
					end++;
				} else if (d == '<') {
					angle++;
					end++;
				} else if (d == '>') {
					if (angle > 0) {
						angle--;
					}
					end++;
				} else if (d == ',' && angle > 0) {
					end++;
				} else if (d == ' ' && angle > 0) {
					end++;
				} else {
					break;
				}
			}
			if (end > k) {
				i = end - 1;
				continue;
			}
		}
		out += c;
	}
	return out;
}

// Rewrites calls to Unity lifecycle methods (`base.Awake()`, `Update()`)
// to the Redot callbacks the converter emits (`super._ready()`, `_process()`).
String _rename_lifecycle_calls(const String &p_expr) {
	static const char *const map[][2] = {
		{ "Awake", "_ready" },
		{ "Start", "_ready" },
		{ "OnEnable", "_enter_tree" },
		{ "OnDisable", "_exit_tree" },
		{ "OnDestroy", "_exit_tree" },
		{ "Update", "_process" },
		{ "LateUpdate", "_process" },
		{ "FixedUpdate", "_physics_process" }
	};
	String out;
	bool in_string = false;
	bool in_single = false;
	int i = 0;
	while (i < p_expr.length()) {
		const char32_t c = p_expr[i];
		if (in_string || in_single) {
			out += c;
			if (c == '\\' && i + 1 < p_expr.length()) {
				out += p_expr[++i];
			} else if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			i++;
			continue;
		}
		if (c == '"') {
			in_string = true;
			out += c;
			i++;
			continue;
		}
		if (c == '\'') {
			in_single = true;
			out += c;
			i++;
			continue;
		}
		if (_is_identifier_start(c)) {
			int end = i;
			while (end < p_expr.length() && _is_identifier_char(p_expr[end])) {
				end++;
			}
			const String word = p_expr.substr(i, end - i);
			int after = end;
			while (after < p_expr.length() && p_expr[after] == ' ') {
				after++;
			}
			bool renamed = false;
			if (after < p_expr.length() && p_expr[after] == '(') {
				for (const auto &entry : map) {
					if (word == entry[0]) {
						out += entry[1];
						renamed = true;
						break;
					}
				}
			}
			if (!renamed) {
				out += word;
			}
			i = end;
			continue;
		}
		out += c;
		i++;
	}
	return out;
}

// Converts `GetComponentsInChildren<T>(args)` / `GetComponents<T>(args)` into
// a helper call that receives the receiver explicitly.
String _convert_components_call(const String &p_expr, const String &p_csharp_name, const String &p_helper) {
	String expr = p_expr;
	const String needle = p_csharp_name + "<";
	int start = 0;
	while (true) {
		const int pos = expr.find(needle, start);
		if (pos == -1) {
			break;
		}
		int depth = 0;
		int end = pos + needle.length() - 1;
		for (; end < expr.length(); end++) {
			if (expr[end] == '<') {
				depth++;
			} else if (expr[end] == '>') {
				depth--;
				if (depth == 0) {
					break;
				}
			}
		}
		if (end >= expr.length()) {
			break;
		}
		const String type = expr.substr(pos + needle.length(), end - pos - needle.length()).strip_edges();
		int tail = end + 1;
		while (tail < expr.length() && (expr[tail] == ' ' || expr[tail] == '\t')) {
			tail++;
		}
		String args;
		if (tail < expr.length() && expr[tail] == '(') {
			const int close = _find_matching_paren(expr, tail);
			if (close == -1) {
				break;
			}
			args = expr.substr(tail + 1, close - tail - 1).strip_edges();
			tail = close + 1;
		}
		int before = pos - 1;
		while (before >= 0 && (expr[before] == ' ' || expr[before] == '\t')) {
			before--;
		}
		String receiver = "self";
		int replace_start = pos;
		if (before >= 0 && expr[before] == '.') {
			const int recv_start = _receiver_start(expr, before);
			if (recv_start == -1) {
				start = end + 1;
				continue;
			}
			receiver = expr.substr(recv_start, before - recv_start).strip_edges();
			replace_start = recv_start;
		}
		String replacement = vformat("%s(%s, \"%s\"", p_helper, receiver, type);
		if (!args.is_empty()) {
			replacement += ", " + args;
		}
		replacement += ")";
		expr = expr.substr(0, replace_start) + replacement + expr.substr(tail);
		start = replace_start + replacement.length();
	}
	return expr;
}

// Converts inline postfix increments/decrements (`guard-- > 0`) into pure
// expressions so they parse inside conditions. Standalone statements already
// take the more faithful `+= 1` / `-= 1` path before this runs.
String _convert_postfix_ops(const String &p_expr) {
	String expr;
	bool in_string = false;
	bool in_single = false;
	for (int i = 0; i < p_expr.length(); i++) {
		const char32_t c = p_expr[i];
		if (in_string || in_single) {
			expr += c;
			if (c == '\\' && i + 1 < p_expr.length()) {
				expr += p_expr[++i];
			} else if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_string = true;
			expr += c;
			continue;
		}
		if (c == '\'') {
			in_single = true;
			expr += c;
			continue;
		}
		if ((c == '+' || c == '-') && i + 1 < p_expr.length() && p_expr[i + 1] == c && i > 0 && _is_identifier_char(p_expr[i - 1])) {
			int start = i - 1;
			while (start > 0 && _is_identifier_char(p_expr[start - 1])) {
				start--;
			}
			// Only rewrite simple identifier postfix expressions; the
			// identifier has already been emitted at the end of `expr`.
			const String ident = p_expr.substr(start, i - start);
			const String op = c == '+' ? " + 1" : " - 1";
			expr = expr.substr(0, expr.length() - ident.length()) + "(" + ident + op + ")";
			i++;
			continue;
		}
		expr += c;
	}
	return expr;
}

// Rewrites C# null-conditional access. Event invokes (`Handler?.Invoke(...)`)
// go through a callable-safe helper; other member accesses become a guarded
// ternary expression so the right-hand side is not evaluated when null.
String _rewrite_null_conditional(const String &p_expr) {
	String expr = p_expr;
	for (int guard = 0; guard < 64; guard++) {
		const int pos = expr.find("?.");
		if (pos == -1) {
			break;
		}
		int recv_start = _receiver_start(expr, pos);
		if (recv_start == -1) {
			expr = expr.substr(0, pos) + "." + expr.substr(pos + 2);
			continue;
		}
		const String receiver = expr.substr(recv_start, pos - recv_start).strip_edges();
		int name_start = pos + 2;
		while (name_start < expr.length() && (expr[name_start] == ' ' || expr[name_start] == '\t')) {
			name_start++;
		}
		int name_end = name_start;
		while (name_end < expr.length() && _is_identifier_char(expr[name_end])) {
			name_end++;
		}
		const String member = expr.substr(name_start, name_end - name_start);
		int tail = name_end;
		bool has_call = false;
		String args;
		if (tail < expr.length() && expr[tail] == '(') {
			const int close = _find_matching_paren(expr, tail);
			if (close == -1) {
				break;
			}
			has_call = true;
			args = expr.substr(tail + 1, close - tail - 1).strip_edges();
			tail = close + 1;
		}
		String replacement;
		if (member == "Invoke" && has_call) {
			replacement = args.is_empty() ? vformat("_redot_invoke(%s)", receiver) : vformat("_redot_invoke(%s, [%s])", receiver, args);
		} else if (has_call) {
			replacement = vformat("(%s.%s(%s) if %s != null else null)", receiver, member, args, receiver);
		} else {
			replacement = vformat("(%s.%s if %s != null else null)", receiver, member, receiver);
		}
		expr = expr.substr(0, recv_start) + replacement + expr.substr(tail);
	}
	return expr;
}

// Splits a one-line C# block (`if (x) { a(); } b();`) into separate lines so
// the normal block converter can handle nested braces and trailing statements.
String _break_inline_block(const String &p_text) {
	String out;
	bool in_string = false;
	bool in_single = false;
	int paren = 0;
	for (int i = 0; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_string || in_single) {
			out += c;
			if (c == '\\' && i + 1 < p_text.length()) {
				out += p_text[++i];
			} else if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			continue;
		}
		if (c == '"') {
			in_string = true;
			out += c;
			continue;
		}
		if (c == '\'') {
			in_single = true;
			out += c;
			continue;
		}
		if (c == '(') {
			paren++;
		} else if (c == ')') {
			if (paren > 0) {
				paren--;
			}
		}
		if (paren == 0 && c == '}') {
			if (!out.is_empty() && out[out.length() - 1] != '\n') {
				out += '\n';
			}
			out += c;
			out += '\n';
		} else {
			out += c;
			if (paren == 0 && (c == ';' || c == '{')) {
				out += '\n';
			}
		}
	}
	return out;
}

// Converts inline C# lambdas (`x => expr`, `() => { a; b; }`) into single-line
// GDScript lambdas. GDScript accepts semicolon-separated statements inside a
// lambda body, so block lambdas used as call arguments stay parseable.
String _convert_block_lambdas(const String &p_expr) {
	String expr = p_expr;
	for (int guard = 0; guard < 32; guard++) {
		const int arrow = expr.find("=>");
		if (arrow == -1) {
			break;
		}
		int param_end = arrow;
		while (param_end > 0 && (expr[param_end - 1] == ' ' || expr[param_end - 1] == '\t')) {
			param_end--;
		}
		int param_start = param_end;
		String raw_params;
		if (param_end > 0 && expr[param_end - 1] == ')') {
			int depth = 0;
			int open = -1;
			for (int i = param_end - 1; i >= 0; i--) {
				if (expr[i] == ')') {
					depth++;
				} else if (expr[i] == '(') {
					depth--;
					if (depth == 0) {
						open = i;
						break;
					}
				}
			}
			if (open == -1) {
				break;
			}
			param_start = open;
			raw_params = expr.substr(open + 1, param_end - open - 2);
		} else {
			while (param_start > 0 && _is_identifier_char(expr[param_start - 1])) {
				param_start--;
			}
			if (param_start == param_end) {
				break;
			}
			raw_params = expr.substr(param_start, param_end - param_start);
		}
		int body_start = arrow + 2;
		while (body_start < expr.length() && (expr[body_start] == ' ' || expr[body_start] == '\t' || expr[body_start] == '\n' || expr[body_start] == '\r')) {
			body_start++;
		}
		if (body_start >= expr.length()) {
			break;
		}
		String params = _sanitize_lambda_params(raw_params.strip_edges());
		String lambda_body;
		int body_end = body_start;
		if (expr[body_start] == '{') {
			int depth = 0;
			bool in_string = false;
			for (int i = body_start; i < expr.length(); i++) {
				const char32_t c = expr[i];
				if (in_string) {
					if (c == '\\' && i + 1 < expr.length()) {
						i++;
					} else if (c == '"') {
						in_string = false;
					}
					continue;
				}
				if (c == '"') {
					in_string = true;
				} else if (c == '{') {
					depth++;
				} else if (c == '}') {
					depth--;
					if (depth == 0) {
						body_end = i + 1;
						break;
					}
				}
			}
			if (body_end <= body_start) {
				break;
			}
			const String inner = expr.substr(body_start + 1, body_end - body_start - 2);
			const String converted = _convert_body(_break_inline_block(inner), 1);
			String flat;
			const Vector<String> lines = converted.split("\n");
			bool pending_block = false;
			for (int i = 0; i < lines.size(); i++) {
				const String text = lines[i].strip_edges();
				if (text.is_empty() || text.begins_with("#")) {
					continue;
				}
				if (pending_block) {
					if (!flat.ends_with(" ")) {
						flat += " ";
					}
					flat += text;
					pending_block = false;
				} else {
					if (!flat.is_empty()) {
						const bool branch = text.begins_with("else") || text.begins_with("elif ") ||
								text.begins_with("catch") || text.begins_with("finally");
						flat += branch ? " " : "; ";
					}
					flat += text;
				}
				if (text.ends_with(":")) {
					pending_block = true;
				}
			}
			if (flat.is_empty()) {
				flat = "pass";
			}
			lambda_body = flat;
		} else {
			int depth = 0;
			bool in_string = false;
			bool in_single = false;
			for (int i = body_start; i < expr.length(); i++) {
				const char32_t c = expr[i];
				if (in_string) {
					if (c == '\\' && i + 1 < expr.length()) {
						i++;
					} else if (c == '"') {
						in_string = false;
					}
					continue;
				}
				if (in_single) {
					if (c == '\\' && i + 1 < expr.length()) {
						i++;
					} else if (c == '\'') {
						in_single = false;
					}
					continue;
				}
				if (c == '"') {
					in_string = true;
				} else if (c == '\'') {
					in_single = true;
				} else if (c == '(' || c == '[' || c == '{') {
					depth++;
				} else if (c == ')' || c == ']' || c == '}') {
					if (depth == 0) {
						break;
					}
					depth--;
				} else if (c == ',' || c == ';') {
					if (depth == 0) {
						break;
					}
				}
				body_end = i + 1;
			}
			String body = expr.substr(body_start, body_end - body_start).strip_edges();
			if (body.is_empty()) {
				break;
			}
			lambda_body = "return " + _convert_expression(body);
			// Skip the body when patching below; block bodies are already
			// consumed up to body_end.
		}
		const String replacement = "func(" + params + "): " + lambda_body;
		expr = expr.substr(0, param_start) + replacement + expr.substr(body_end);
	}
	return expr;
}

struct ConditionalSpan {
	int start = 0;
	int question = -1;
	int colon = -1;
	int end = -1;
};

// Finds a ternary (`? :`) or null-coalescing (`??`) operator at any nesting
// depth. The condition starts at the beginning of the current call argument,
// not at the beginning of the whole expression, so `f(a, b ? c : d)` converts
// into `f(a, (c if b else d))` instead of swallowing the call prefix.
bool _find_conditional_span(const String &p_expr, ConditionalSpan &r_span, bool p_coalesce) {
	Vector<int> arg_start;
	arg_start.push_back(0);
	int depth = 0;
	bool in_string = false;
	bool escaped = false;
	for (int i = 0; i < p_expr.length(); i++) {
		const char32_t c = p_expr[i];
		if (in_string) {
			if (escaped) {
				escaped = false;
			} else if (c == '\\') {
				escaped = true;
			} else if (c == '"') {
				in_string = false;
			}
			continue;
		}
		if (c == '"') {
			in_string = true;
			continue;
		}
		if (c == '(' || c == '[' || c == '{') {
			depth++;
			if (arg_start.size() < depth + 1) {
				arg_start.resize(depth + 1);
			}
			arg_start.write[depth] = i + 1;
			continue;
		}
		if (c == ')' || c == ']' || c == '}') {
			if (depth > 0) {
				depth--;
			}
			if (arg_start.size() > depth + 1) {
				arg_start.resize(depth + 1);
			}
			continue;
		}
		if (c == ',') {
			if (depth < arg_start.size()) {
				arg_start.write[depth] = i + 1;
			}
			continue;
		}
		if (c != '?') {
			continue;
		}
		if (p_coalesce) {
			if (i + 1 >= p_expr.length() || p_expr[i + 1] != '?') {
				continue;
			}
			const int start = depth < arg_start.size() ? arg_start[depth] : 0;
			int end = p_expr.length();
			int end_depth = depth;
			bool s2 = false;
			bool e2 = false;
			for (int j = i + 2; j < p_expr.length(); j++) {
				const char32_t d = p_expr[j];
				if (s2) {
					if (e2) {
						e2 = false;
					} else if (d == '\\') {
						e2 = true;
					} else if (d == '"') {
						s2 = false;
					}
					continue;
				}
				if (d == '"') {
					s2 = true;
					continue;
				}
				if (d == '(' || d == '[' || d == '{') {
					end_depth++;
				} else if (d == ')' || d == ']' || d == '}') {
					if (end_depth == depth) {
						end = j;
						break;
					}
					end_depth--;
					if (end_depth < depth) {
						end = j;
						break;
					}
				} else if (end_depth == depth && d == ',') {
					end = j;
					break;
				}
			}
			r_span.start = start;
			r_span.question = i;
			r_span.colon = i + 1;
			r_span.end = end;
			return true;
		}
		if (i + 1 < p_expr.length() && (p_expr[i + 1] == '?' || p_expr[i + 1] == '.' || p_expr[i + 1] == '[')) {
			continue;
		}
		const int start = depth < arg_start.size() ? arg_start[depth] : 0;
		int colon = -1;
		int nested = 0;
		int scan_depth = depth;
		bool s2 = false;
		bool e2 = false;
		for (int j = i + 1; j < p_expr.length(); j++) {
			const char32_t d = p_expr[j];
			if (s2) {
				if (e2) {
					e2 = false;
				} else if (d == '\\') {
					e2 = true;
				} else if (d == '"') {
					s2 = false;
				}
				continue;
			}
			if (d == '"') {
				s2 = true;
				continue;
			}
			if (d == '(' || d == '[' || d == '{') {
				scan_depth++;
			} else if (d == ')' || d == ']' || d == '}') {
				if (scan_depth == depth) {
					break;
				}
				scan_depth--;
				if (scan_depth < depth) {
					break;
				}
			} else if (scan_depth == depth && d == '?') {
				if (!(j + 1 < p_expr.length() && (p_expr[j + 1] == '?' || p_expr[j + 1] == '.' || p_expr[j + 1] == '['))) {
					nested++;
				}
			} else if (scan_depth == depth && d == ':') {
				if (nested == 0) {
					colon = j;
					break;
				}
				nested--;
			}
		}
		if (colon == -1) {
			continue;
		}
		int end = p_expr.length();
		int end_depth = depth;
		bool s3 = false;
		bool e3 = false;
		for (int j = colon + 1; j < p_expr.length(); j++) {
			const char32_t d = p_expr[j];
			if (s3) {
				if (e3) {
					e3 = false;
				} else if (d == '\\') {
					e3 = true;
				} else if (d == '"') {
					s3 = false;
				}
				continue;
			}
			if (d == '"') {
				s3 = true;
				continue;
			}
			if (d == '(' || d == '[' || d == '{') {
				end_depth++;
			} else if (d == ')' || d == ']' || d == '}') {
				if (end_depth == depth) {
					end = j;
					break;
				}
				end_depth--;
				if (end_depth < depth) {
					end = j;
					break;
				}
			} else if (end_depth == depth && d == ',') {
				end = j;
				break;
			}
		}
		r_span.start = start;
		r_span.question = i;
		r_span.colon = colon;
		r_span.end = end;
		return true;
	}
	return false;
}

String _convert_ternary(const String &p_expr) {
	String expr = p_expr;
	for (int guard = 0; guard < 64; guard++) {
		ConditionalSpan span;
		if (!_find_conditional_span(expr, span, true)) {
			break;
		}
		const String left = expr.substr(span.start, span.question - span.start).strip_edges();
		const String right = expr.substr(span.question + 2, span.end - span.question - 2).strip_edges();
		const String converted_left = _convert_expression(left);
		const String replacement = vformat("(%s if %s != null else %s)", converted_left, converted_left, _convert_expression(right));
		expr = expr.substr(0, span.start) + replacement + expr.substr(span.end);
	}
	for (int guard = 0; guard < 64; guard++) {
		ConditionalSpan span;
		if (!_find_conditional_span(expr, span, false)) {
			break;
		}
		const String condition = expr.substr(span.start, span.question - span.start).strip_edges();
		const String when_true = expr.substr(span.question + 1, span.colon - span.question - 1).strip_edges();
		const String when_false = expr.substr(span.colon + 1, span.end - span.colon - 1).strip_edges();
		const String replacement = vformat("(%s if %s else %s)", _convert_expression(when_true), _convert_expression(condition), _convert_expression(when_false));
		expr = expr.substr(0, span.start) + replacement + expr.substr(span.end);
	}
	return expr;
}

String _convert_generic_call(const String &p_expr, const String &p_csharp_name, const String &p_godot_name, bool p_find_child = false) {
	String result = p_expr;
	const String needle = p_csharp_name + "<";
	int start = 0;
	while (true) {
		const int pos = result.find(needle, start);
		if (pos == -1) {
			break;
		}
		int depth = 0;
		int end = pos + needle.length() - 1;
		for (; end < result.length(); end++) {
			if (result[end] == '<') {
				depth++;
			} else if (result[end] == '>') {
				depth--;
				if (depth == 0) {
					break;
				}
			}
		}
		if (end >= result.length()) {
			break;
		}
		const String type = result.substr(pos + needle.length(), end - pos - needle.length()).strip_edges();
		const String replacement = p_find_child
				? vformat("%s(\"%s\", true, false)", p_godot_name, type)
				: vformat("%s(\"%s\")", p_godot_name, type);
		int tail = end + 1;
		while (tail < result.length() && (result[tail] == ' ' || result[tail] == '\t')) {
			tail++;
		}
		// The C# call already carries `()`; the replacement includes its own
		// argument list, so consume the original argument list as well.
		if (tail < result.length() && result[tail] == '(') {
			const int close = _find_matching_paren(result, tail);
			tail = close == -1 ? tail + 1 : close + 1;
		}
		result = result.substr(0, pos) + replacement + result.substr(tail);
		start = pos + replacement.length();
	}
	return result;
}

// Rewrites C# array allocation syntax into GDScript literals. Unity code often
// uses `new T[] { ... }` and `new T[x, y]`; Redot only understands `[...]`, so
// keep the initializer when present and fall back to an empty array otherwise.
String _replace_generic_new(const String &p_expr, const String &p_prefix, const String &p_replacement) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find(p_prefix, search);
		if (pos == -1) {
			break;
		}
		int depth = 0;
		int end = pos + p_prefix.length() - 1;
		for (; end < expr.length(); end++) {
			if (expr[end] == '<') {
				depth++;
			} else if (expr[end] == '>') {
				depth--;
				if (depth == 0) {
					break;
				}
			}
		}
		if (end >= expr.length()) {
			break;
		}
		int tail = end + 1;
		while (tail < expr.length() && expr[tail] == ' ') {
			tail++;
		}
		String replacement = p_replacement;
		if (tail < expr.length() && expr[tail] == '(') {
			const int close = _find_matching_paren(expr, tail);
			if (close == -1) {
				break;
			}
			const String inner = expr.substr(tail + 1, close - tail - 1).strip_edges();
			if (!inner.is_empty() && p_replacement == "[]") {
				replacement = inner;
			}
			tail = close + 1;
		}
		expr = expr.substr(0, pos) + replacement + expr.substr(tail);
		search = pos + replacement.length();
	}
	return expr;
}

String _convert_new_arrays(const String &p_expr) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find("new", search);
		if (pos == -1) {
			break;
		}
		const int after_new = pos + 3;
		if ((pos > 0 && _is_identifier_char(expr[pos - 1])) ||
				(after_new < expr.length() && _is_identifier_char(expr[after_new]))) {
			search = after_new;
			continue;
		}
		int open = after_new;
		while (open < expr.length() && (expr[open] == ' ' || expr[open] == '\t')) {
			open++;
		}
		int scan = open;
		while (scan < expr.length() && expr[scan] != '[' && expr[scan] != '(' && expr[scan] != ')' &&
				expr[scan] != ';' && expr[scan] != '{' && expr[scan] != '=') {
			scan++;
		}
		if (scan >= expr.length() || expr[scan] != '[') {
			search = after_new;
			continue;
		}
		open = scan;
		const String between = expr.substr(after_new, open - after_new);
		if (between.contains("(") || between.contains(")") || between.contains(";")) {
			search = after_new;
			continue;
		}
		const int close = expr.find("]", open + 1);
		if (close == -1) {
			search = after_new;
			continue;
		}
		int tail = close + 1;
		while (tail < expr.length() && (expr[tail] == ' ' || expr[tail] == '\t')) {
			tail++;
		}
		String replacement = "[]";
		if (tail < expr.length() && expr[tail] == '{') {
			const int brace_close = _find_matching_brace_string(expr, tail);
			if (brace_close == -1) {
				search = after_new;
				continue;
			}
			replacement = "[" + expr.substr(tail + 1, brace_close - tail - 1) + "]";
			tail = brace_close + 1;
		}
		expr = expr.substr(0, pos) + replacement + expr.substr(tail);
		search = pos + replacement.length();
	}
	return expr;
}

// Replaces a C# call expression such as `GameObject("Name")` with a GDScript
// constructor, dropping constructor arguments that have no Redot equivalent.
String _replace_constructor_calls(const String &p_expr, const String &p_name, const String &p_replacement) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find(p_name + "(", search);
		if (pos == -1) {
			break;
		}
		if (pos > 0 && (_is_identifier_char(expr[pos - 1]) || expr[pos - 1] == '.')) {
			search = pos + p_name.length();
			continue;
		}
		int depth = 1;
		int end = pos + p_name.length() + 1;
		for (; end < expr.length(); end++) {
			if (expr[end] == '(') {
				depth++;
			} else if (expr[end] == ')') {
				depth--;
				if (depth == 0) {
					break;
				}
			}
		}
		if (end >= expr.length()) {
			break;
		}
		const String replacement = p_replacement + "()";
		expr = expr.substr(0, pos) + replacement + expr.substr(end + 1);
		search = pos + replacement.length();
	}
	return expr;
}

// Converts multi-dimensional subscripts (`grid[x, y]`) into nested GDScript
// indexing (`grid[x][y]`). Single-dimensional subscripts are left untouched.
String _convert_multi_subscripts(const String &p_expr) {
	String out;
	bool in_single = false;
	bool in_double = false;
	for (int i = 0; i < p_expr.length(); i++) {
		const char32_t c = p_expr[i];
		if (c == '\'' && !in_double) {
			in_single = !in_single;
		} else if (c == '"' && !in_single) {
			in_double = !in_double;
		}
		if (!in_single && !in_double && c == '[') {
			// Only a subscript follows an expression. An array literal appears
			// after `=`, `(`, `,`, `return`, etc.; treating its commas as
			// multi-dimensional indices would corrupt it.
			bool is_subscript = false;
			int before = i - 1;
			while (before >= 0 && (p_expr[before] == ' ' || p_expr[before] == '\t')) {
				before--;
			}
			if (before >= 0 && (_is_identifier_char(p_expr[before]) || p_expr[before] == ')' || p_expr[before] == ']')) {
				if (_is_identifier_char(p_expr[before])) {
					int word_start = before;
					while (word_start > 0 && _is_identifier_char(p_expr[word_start - 1])) {
						word_start--;
					}
					const String word = p_expr.substr(word_start, before - word_start + 1);
					is_subscript = !(word == "return" || word == "in" || word == "if" || word == "elif" ||
							word == "while" || word == "not" || word == "and" || word == "or" ||
							word == "else" || word == "match" || word == "await" || word == "yield");
				} else {
					is_subscript = true;
				}
			}
			if (!is_subscript) {
				out += c;
				continue;
			}
			int depth = 1;
			int j = i + 1;
			bool inner_single = false;
			bool inner_double = false;
			bool has_comma = false;
			for (; j < p_expr.length(); j++) {
				const char32_t d = p_expr[j];
				if (d == '\'' && !inner_double) {
					inner_single = !inner_single;
				} else if (d == '"' && !inner_single) {
					inner_double = !inner_double;
				}
				if (inner_single || inner_double) {
					continue;
				}
				if (d == '[') {
					depth++;
				} else if (d == ']') {
					depth--;
					if (depth == 0) {
						break;
					}
				} else if (d == ',' && depth == 1) {
					has_comma = true;
				}
			}
			if (j < p_expr.length() && has_comma) {
				const String inner = p_expr.substr(i + 1, j - i - 1);
				const Array parts = _split_top_level(inner, ',');
				out += "[";
				for (int k = 0; k < parts.size(); k++) {
					if (k > 0) {
						out += "][";
					}
					out += _convert_multi_subscripts(String(parts[k]));
				}
				out += "]";
				i = j;
				continue;
			}
		}
		out += c;
	}
	return out;
}

String _normalize_call_spacing(const String &p_expr) {
	String out;
	for (int i = 0; i < p_expr.length(); i++) {
		const char32_t c = p_expr[i];
		if (c == ' ' && i + 1 < p_expr.length() && p_expr[i + 1] == '(') {
			int j = i - 1;
			while (j >= 0 && (_is_identifier_char(p_expr[j]) || p_expr[j] == '.')) {
				j--;
			}
			const String token = p_expr.substr(j + 1, i - j - 1);
			static const char *keywords[] = {
				"if", "elif", "else", "while", "for", "in", "not", "and", "or",
				"match", "return", "assert", "await", "is", "as", "func", "var"
			};
			bool is_keyword = false;
			for (const char *keyword : keywords) {
				if (token == keyword) {
					is_keyword = true;
					break;
				}
			}
			if (!token.is_empty() && !is_keyword) {
				continue;
			}
		}
		out += c;
	}
	return out;
}

String _replace_identifier_word(const String &p_expr, const String &p_from, const String &p_to) {
	String out;
	int i = 0;
	while (i < p_expr.length()) {
		const int pos = p_expr.find(p_from, i);
		if (pos == -1) {
			out += p_expr.substr(i);
			break;
		}
		const bool start_ok = pos == 0 || !_is_identifier_char(p_expr[pos - 1]);
		const int after = pos + p_from.length();
		const bool end_ok = after >= p_expr.length() || !_is_identifier_char(p_expr[after]);
		out += p_expr.substr(i, pos - i);
		out += (start_ok && end_ok) ? p_to : p_from;
		i = after;
	}
	return out;
}

// Removes C# generic arguments from calls (`AddComponent<Light>()` ->
// `AddComponent()`). GDScript has no generic call syntax, but keeping the
// call itself preserves the surrounding expression for a manual port.
String _strip_generic_arguments(const String &p_expr) {
	String expr = p_expr;
	int i = 0;
	while (i < expr.length()) {
		if (expr[i] != '<' || i == 0 || !_is_identifier_char(expr[i - 1])) {
			i++;
			continue;
		}
		int type_start = i - 1;
		while (type_start > 0 && (_is_identifier_char(expr[type_start - 1]) || expr[type_start - 1] == '.')) {
			type_start--;
		}
		int before = type_start - 1;
		while (before >= 0 && (expr[before] == ' ' || expr[before] == '\t')) {
			before--;
		}
		// Keep collection constructors (`new List<T>()`, `new Dictionary<K, V>()`)
		// intact so the dedicated constructor rewrites below can convert them to
		// GDScript literals instead of leaving `List()` / `Dictionary()` calls.
		if (before >= 2 && expr.substr(before - 2, 3) == "new" &&
				(before - 3 < 0 || !_is_identifier_char(expr[before - 3]))) {
			i++;
			continue;
		}
		int depth = 0;
		int end = i;
		bool valid = true;
		for (; end < expr.length(); end++) {
			const char32_t c = expr[end];
			if (c == '<') {
				depth++;
			} else if (c == '>') {
				depth--;
				if (depth == 0) {
					break;
				}
			} else if (!(_is_identifier_char(c) || c == ',' || c == '.' || c == '[' || c == ']' || c == ' ' || c == '?' || c == '*')) {
				valid = false;
				break;
			}
		}
		if (!valid || end >= expr.length()) {
			i++;
			continue;
		}
		int tail = end + 1;
		while (tail < expr.length() && expr[tail] == ' ') {
			tail++;
		}
		// Only calls; comparisons such as `a < b` never reach `(` here.
		if (tail >= expr.length() || expr[tail] != '(') {
			i++;
			continue;
		}
		expr = expr.substr(0, i) + expr.substr(end + 1);
		i++;
	}
	return expr;
}

// Returns true when the inside of a parenthesised group looks like a C# type
// rather than an ordinary expression, so `(SteamId)lobbyId` can be reduced to
// `lobbyId`. Qualified names (`Foo.Bar`) and primitives are both accepted.
bool _looks_like_cast_type(const String &p_inner) {
	String inner = p_inner.strip_edges();
	if (inner.is_empty()) {
		return false;
	}
	while (inner.ends_with("?") || inner.ends_with("[]")) {
		inner = inner.substr(0, inner.length() - (inner.ends_with("?") ? 1 : 2)).strip_edges();
	}
	if (inner.is_empty()) {
		return false;
	}
	static const char *const primitives[] = {
		"bool", "byte", "char", "decimal", "double", "float", "int", "long",
		"object", "sbyte", "short", "string", "uint", "ulong", "ushort"
	};
	for (const char *primitive : primitives) {
		if (inner == primitive) {
			return true;
		}
	}
	const Vector<String> parts = inner.split(".", false);
	if (parts.is_empty()) {
		return false;
	}
	for (const String &part : parts) {
		if (!part.is_valid_identifier() || part.is_empty() || !(part[0] >= 'A' && part[0] <= 'Z')) {
			return false;
		}
	}
	return true;
}

// Drops C# casts (`(Type)value`). GDScript is dynamically typed, so the value
// itself is all that is needed and the cast would otherwise break parsing.
String _strip_casts(const String &p_expr) {
	String expr = p_expr;
	int i = 0;
	while (i < expr.length()) {
		if (expr[i] != '(') {
			i++;
			continue;
		}
		int depth = 0;
		int close = -1;
		for (int j = i; j < expr.length(); j++) {
			if (expr[j] == '(') {
				depth++;
			} else if (expr[j] == ')') {
				depth--;
				if (depth == 0) {
					close = j;
					break;
				}
			}
		}
		if (close == -1) {
			break;
		}
		const String inner = expr.substr(i + 1, close - i - 1);
		int next = close + 1;
		while (next < expr.length() && (expr[next] == ' ' || expr[next] == '\t')) {
			next++;
		}
		const bool followed = next < expr.length() &&
				(_is_identifier_start(expr[next]) || expr[next] == '"' || expr[next] == '\'' ||
						expr[next] == '(' || (expr[next] >= '0' && expr[next] <= '9'));
		if (followed && _looks_like_cast_type(inner)) {
			expr = expr.substr(0, i) + expr.substr(close + 1);
			continue;
		}
		i++;
	}
	return expr;
}

// Reduces `out <Type> <name>` / `ref <Type> <name>` to `<name>`. C# callers
// declare the variable inline; GDScript callers just pass an existing one.
String _strip_out_type_keyword(const String &p_expr, const String &p_keyword) {
	String expr = p_expr;
	int pos = 0;
	while (pos < expr.length()) {
		const int found = expr.find(p_keyword, pos);
		if (found == -1) {
			break;
		}
		const bool boundary_before = found == 0 || !_is_identifier_char(expr[found - 1]);
		const bool boundary_after = found + p_keyword.length() >= expr.length() ||
				!_is_identifier_char(expr[found + p_keyword.length()]);
		if (!boundary_before || !boundary_after) {
			pos = found + p_keyword.length();
			continue;
		}
		int type_start = found + p_keyword.length();
		while (type_start < expr.length() && (expr[type_start] == ' ' || expr[type_start] == '\t')) {
			type_start++;
		}
		int type_end = type_start;
		while (type_end < expr.length() &&
				(_is_identifier_char(expr[type_end]) || expr[type_end] == '.' || expr[type_end] == '<' ||
						expr[type_end] == '>' || expr[type_end] == '[' || expr[type_end] == ']' ||
						expr[type_end] == '?')) {
			type_end++;
		}
		int name_start = type_end;
		while (name_start < expr.length() && (expr[name_start] == ' ' || expr[name_start] == '\t')) {
			name_start++;
		}
		int name_end = name_start;
		while (name_end < expr.length() && _is_identifier_char(expr[name_end])) {
			name_end++;
		}
		if (type_end == type_start) {
			pos = found + p_keyword.length();
			continue;
		}
		if (name_end == name_start) {
			// `out x` / `ref x`: the single token is the variable name, so only
			// the keyword (and whitespace after it) is dropped.
			const String single = expr.substr(type_start, type_end - type_start);
			const String replacement = single == "_" ? String("null") : single;
			expr = expr.substr(0, found) + replacement + expr.substr(type_end);
			pos = found + replacement.length();
			continue;
		}
		expr = expr.substr(0, found) + expr.substr(name_start);
		pos = found + (name_end - name_start);
	}
	return expr;
}

// `new Action(...)` / `new UnityAction<T>(...)` only wrap a callable in C#.
// GDScript already treats methods and lambdas as Callables, so the wrapper is
// dropped and the inner callable is kept.
String _strip_delegate_constructors(const String &p_expr) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find("new ", search);
		if (pos == -1) {
			break;
		}
		int i = pos + 4;
		while (i < expr.length() && (expr[i] == ' ' || expr[i] == '\t')) {
			i++;
		}
		const int name_start = i;
		while (i < expr.length() && (_is_identifier_char(expr[i]) || expr[i] == '.')) {
			i++;
		}
		String type = expr.substr(name_start, i - name_start);
		if (type.begins_with("System.")) {
			type = type.substr(7);
		}
		if (i < expr.length() && expr[i] == '<') {
			int depth = 0;
			while (i < expr.length()) {
				if (expr[i] == '<') {
					depth++;
				} else if (expr[i] == '>') {
					depth--;
					if (depth == 0) {
						i++;
						break;
					}
				}
				i++;
			}
		}
		const bool is_delegate = type == "Action" || type == "UnityAction" || type == "Func" ||
				type == "Predicate" || type == "Comparison" || type == "Converter" ||
				type == "EventHandler" || type == "UnityEvent";
		if (!is_delegate) {
			search = pos + 4;
			continue;
		}
		while (i < expr.length() && (expr[i] == ' ' || expr[i] == '\t')) {
			i++;
		}
		if (i >= expr.length() || expr[i] != '(') {
			search = pos + 4;
			continue;
		}
		const int close = _find_matching_paren(expr, i);
		if (close == -1) {
			search = pos + 4;
			continue;
		}
		String inner = expr.substr(i + 1, close - i - 1).strip_edges();
		if (inner.is_empty()) {
			inner = "null";
		}
		expr = expr.substr(0, pos) + inner + expr.substr(close + 1);
		search = pos + inner.length();
	}
	return expr;
}

// `new MyType(...)` -> `MyType.new(...)` so user-defined classes are
// instantiated the GDScript way.
String _convert_generic_new(const String &p_expr) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find("new ", search);
		if (pos == -1) {
			break;
		}
		int name_end = pos + 4;
		while (name_end < expr.length() && (_is_identifier_char(expr[name_end]) || expr[name_end] == '.')) {
			name_end++;
		}
		if (name_end == pos + 4 || name_end >= expr.length() || expr[name_end] != '(') {
			search = pos + 4;
			continue;
		}
		const String type = expr.substr(pos + 4, name_end - pos - 4);
		expr = expr.substr(0, pos) + type + ".new" + expr.substr(name_end);
		search = pos + type.length() + 4;
	}
	return expr;
}

// `Quaternion.Euler(x, y, z)` builds a rotation from degrees, while Redot's
// `Quaternion.from_euler` wants a Vector3 (in radians). Degrees are converted
// so authored rotations keep their meaning.
String _convert_euler_calls(const String &p_expr) {
	String expr = p_expr;
	int search = 0;
	while (true) {
		const int pos = expr.find("Quaternion.Euler(", search);
		if (pos == -1) {
			break;
		}
		const int open = pos + String("Quaternion.Euler").length();
		const int close = _find_matching_paren(expr, open);
		if (close == -1) {
			break;
		}
		const Array parts = _split_top_level(expr.substr(open + 1, close - open - 1), ',');
		String replacement;
		if (parts.size() == 3) {
			replacement = vformat("Quaternion.from_euler(Vector3(deg_to_rad(%s), deg_to_rad(%s), deg_to_rad(%s)))",
					String(parts[0]).strip_edges(), String(parts[1]).strip_edges(), String(parts[2]).strip_edges());
		} else if (parts.size() == 1) {
			replacement = vformat("Quaternion.from_euler(%s)", String(parts[0]).strip_edges());
		} else {
			search = close + 1;
			continue;
		}
		expr = expr.substr(0, pos) + replacement + expr.substr(close + 1);
		search = pos + replacement.length();
	}
	return expr;
}

// Replaces a bare identifier without touching longer names or string literals
// (`transform` must not rewrite `localTransform`).
String _replace_identifier(const String &p_expr, const String &p_from, const String &p_to) {
	String result;
	bool in_string = false;
	bool escaped = false;
	for (int i = 0; i < p_expr.length();) {
		const char32_t c = p_expr[i];
		if (in_string) {
			result += c;
			if (escaped) {
				escaped = false;
			} else if (c == '\\') {
				escaped = true;
			} else if (c == '"') {
				in_string = false;
			}
			i++;
			continue;
		}
		if (c == '"') {
			in_string = true;
			result += c;
			i++;
			continue;
		}
		if (_is_identifier_start(c)) {
			int end = i;
			while (end < p_expr.length() && _is_identifier_char(p_expr[end])) {
				end++;
			}
			const String identifier = p_expr.substr(i, end - i);
			result += identifier == p_from ? p_to : identifier;
			i = end;
			continue;
		}
		result += c;
		i++;
	}
	return result;
}

// Normalizes one lambda parameter. C# allows `_` as a discarded parameter name
// and inline type annotations; GDScript needs a real identifier.
String _sanitize_lambda_param(const String &p_param) {
	String param = p_param.strip_edges();
	if (param.is_empty()) {
		return param;
	}
	const int space = param.rfind(" ");
	if (space != -1) {
		param = param.substr(space + 1).strip_edges();
	}
	if (param == "_") {
		return "_unused";
	}
	return param;
}

String _sanitize_lambda_params(const String &p_params) {
	const Array parts = _split_top_level_types(p_params, ',');
	String result;
	for (int i = 0; i < parts.size(); i++) {
		const String param = _sanitize_lambda_param(parts[i]);
		if (param.is_empty()) {
			continue;
		}
		if (!result.is_empty()) {
			result += ", ";
		}
		result += param;
	}
	return result;
}

// Finds the start of a simple receiver chain (`foo`, `a.b.c`) immediately before
// the dot at p_dot. Returns -1 for complex expressions that are left alone.
int _receiver_start(const String &p_expr, int p_dot) {
	int i = p_dot;
	while (i > 0 && (_is_identifier_char(p_expr[i - 1]) || p_expr[i - 1] == '.' || p_expr[i - 1] == ']' || p_expr[i - 1] == '[' || p_expr[i - 1] == ')')) {
		if (p_expr[i - 1] == ']') {
			int depth = 0;
			int j = i - 1;
			for (; j >= 0; j--) {
				if (p_expr[j] == ']') {
					depth++;
				} else if (p_expr[j] == '[') {
					depth--;
					if (depth == 0) {
						break;
					}
				}
			}
			if (j < 0) {
				return -1;
			}
			i = j;
			continue;
		}
		if (p_expr[i - 1] == ')') {
			int depth = 0;
			int j = i - 1;
			for (; j >= 0; j--) {
				if (p_expr[j] == ')') {
					depth++;
				} else if (p_expr[j] == '(') {
					depth--;
					if (depth == 0) {
						break;
					}
				}
			}
			if (j < 0) {
				return -1;
			}
			i = j;
			continue;
		}
		i--;
	}
	if (i < p_expr.length() && p_expr[i] == '.') {
		return -1;
	}
	return i;
}

// Unity's `.Length` is a property that exists on both strings and collections.
// GDScript splits those into `String.length()` and `Array/Dictionary.size()`,
// so route property reads through a small runtime helper.
String _replace_length_access(const String &p_expr) {
	String expr = p_expr;
	int search = 0;
	bool in_string = false;
	bool in_single = false;
	while (search < expr.length()) {
		const char32_t c = expr[search];
		if (in_string || in_single) {
			if (c == '\\' && search + 1 < expr.length()) {
				search += 2;
				continue;
			}
			if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			search++;
			continue;
		}
		if (c == '"') {
			in_string = true;
			search++;
			continue;
		}
		if (c == '\'') {
			in_single = true;
			search++;
			continue;
		}
		const int pos = expr.find(".Length", search);
		if (pos == -1) {
			break;
		}
		const int after = pos + 7;
		if (after < expr.length() && _is_identifier_char(expr[after])) {
			search = after;
			continue;
		}
		const int recv = _receiver_start(expr, pos);
		if (recv == -1) {
			search = after;
			continue;
		}
		const String receiver = expr.substr(recv, pos - recv).strip_edges();
		const String replacement = vformat("_redot_len(%s)", receiver);
		expr = expr.substr(0, recv) + replacement + expr.substr(after);
		search = recv + replacement.length();
	}
	return expr;
}

// Rewrites C# `%` modulo expressions to `_redot_mod(...)`: GDScript's `%`
// operator rejects floats at both parse and runtime, while C# allows float
// modulo. The helper dispatches to `%` for integers and `fmod` otherwise.
String _rewrite_modulo(const String &p_expr) {
	String expr = p_expr;
	for (int guard = 0; guard < 128; guard++) {
		int percent = -1;
		bool in_string = false;
		bool in_single = false;
		for (int i = 0; i < expr.length(); i++) {
			const char32_t c = expr[i];
			if (in_string || in_single) {
				if (c == '\\' && i + 1 < expr.length()) {
					i++;
					continue;
				}
				if ((in_string && c == '"') || (in_single && c == '\'')) {
					in_string = false;
					in_single = false;
				}
				continue;
			}
			if (c == '"') {
				in_string = true;
				continue;
			}
			if (c == '\'') {
				in_single = true;
				continue;
			}
			if (c == '%') {
				if (i + 1 < expr.length() && expr[i + 1] == '=') {
					continue;
				}
				if (i > 0 && expr[i - 1] == '%') {
					continue;
				}
				percent = i;
				break;
			}
		}
		if (percent == -1) {
			break;
		}
		int left = percent - 1;
		while (true) {
			while (left >= 0 && (expr[left] == ' ' || expr[left] == '\t')) {
				left--;
			}
			if (left < 0) {
				break;
			}
			const char32_t c = expr[left];
			if (c == ')' || c == ']') {
				const char32_t open_c = c == ')' ? '(' : '[';
				int depth = 0;
				int j = left;
				for (; j >= 0; j--) {
					if (expr[j] == c) {
						depth++;
					} else if (expr[j] == open_c) {
						depth--;
						if (depth == 0) {
							break;
						}
					}
				}
				if (j < 0) {
					break;
				}
				left = j - 1;
				continue;
			}
			if (_is_identifier_char(c) || c == '.') {
				while (left >= 0 && (_is_identifier_char(expr[left]) || expr[left] == '.')) {
					left--;
				}
				break;
			}
			if (c == '-' || c == '+') {
				int k = left - 1;
				while (k >= 0 && (expr[k] == ' ' || expr[k] == '\t')) {
					k--;
				}
				const bool unary = k < 0 || expr[k] == '(' || expr[k] == '[' || expr[k] == ',' || expr[k] == '=' ||
						expr[k] == '+' || expr[k] == '-' || expr[k] == '*' || expr[k] == '/' || expr[k] == '%' ||
						expr[k] == '&' || expr[k] == '|' || expr[k] == '!' || expr[k] == '?' || expr[k] == ':' ||
						expr[k] == '<' || expr[k] == '>';
				if (unary) {
					left = k;
					continue;
				}
				break;
			}
			break;
		}
		int start = left + 1;
		while (start < percent && (expr[start] == ' ' || expr[start] == '\t')) {
			start++;
		}
		int right = percent + 1;
		while (true) {
			while (right < expr.length() && (expr[right] == ' ' || expr[right] == '\t')) {
				right++;
			}
			if (right >= expr.length()) {
				break;
			}
			const char32_t c = expr[right];
			if (c == '(' || c == '[') {
				const char32_t close_c = c == '(' ? ')' : ']';
				int depth = 0;
				int j = right;
				for (; j < expr.length(); j++) {
					if (expr[j] == c) {
						depth++;
					} else if (expr[j] == close_c) {
						depth--;
						if (depth == 0) {
							break;
						}
					}
				}
				if (j >= expr.length()) {
					right = expr.length();
					break;
				}
				right = j + 1;
				continue;
			}
			if (_is_identifier_char(c) || c == '.') {
				while (right < expr.length() && (_is_identifier_char(expr[right]) || expr[right] == '.')) {
					right++;
				}
				int probe = right;
				while (probe < expr.length() && (expr[probe] == ' ' || expr[probe] == '\t')) {
					probe++;
				}
				if (probe < expr.length() && (expr[probe] == '(' || expr[probe] == '[' || expr[probe] == '.')) {
					right = probe;
					continue;
				}
				break;
			}
			if (c == '-' || c == '+') {
				right++;
				continue;
			}
			break;
		}
		int end = right;
		while (end > percent + 1 && (expr[end - 1] == ' ' || expr[end - 1] == '\t')) {
			end--;
		}
		if (start >= percent || end <= percent + 1) {
			break;
		}
		const String left_text = expr.substr(start, percent - start).strip_edges();
		const String right_text = expr.substr(percent + 1, end - percent - 1).strip_edges();
		if (left_text.is_empty() || right_text.is_empty()) {
			break;
		}
		const String replacement = vformat("_redot_mod(%s, %s)", left_text, right_text);
		expr = expr.substr(0, start) + replacement + expr.substr(end);
	}
	return expr;
}

// Rewrites C# string comparison helpers into equivalent GDScript:
// `string.Equals(a, b, StringComparison.OrdinalIgnoreCase)` and
// `a.Equals(b)` / `a.Equals(b, ...)`, plus `EndsWith`/`StartsWith` with a
// comparison argument.
String _rewrite_string_comparison(const String &p_expr) {
	String expr = p_expr;

	// Static `string.Equals(...)`.
	while (true) {
		const int pos = expr.find("string.Equals(");
		if (pos == -1) {
			break;
		}
		const int open = pos + String("string.Equals").length();
		const int close = _find_matching_paren(expr, open);
		if (close == -1) {
			break;
		}
		const Array args = _split_top_level(expr.substr(open + 1, close - open - 1), ',');
		if (args.size() < 2) {
			break;
		}
		const bool ignore_case = args.size() >= 3 && String(args[2]).to_lower().contains("ignorecase");
		const String left = _convert_expression(String(args[0]));
		const String right = _convert_expression(String(args[1]));
		const String replacement = ignore_case
				? "(str(" + left + ").to_lower() == str(" + right + ").to_lower())"
				: "(str(" + left + ") == str(" + right + "))";
		expr = expr.substr(0, pos) + replacement + expr.substr(close + 1);
	}

	// Instance `receiver.Equals(...)`, `receiver.EndsWith(...)`, `receiver.StartsWith(...)`.
	for (int i = 0; i < expr.length(); i++) {
		if (expr[i] != '.') {
			continue;
		}
		String method;
		int after = -1;
		if (expr.substr(i, 8) == ".Equals(") {
			method = "Equals";
			after = i + 7;
		} else if (expr.substr(i, 10) == ".EndsWith(") {
			method = "EndsWith";
			after = i + 9;
		} else if (expr.substr(i, 12) == ".StartsWith(") {
			method = "StartsWith";
			after = i + 11;
		} else {
			continue;
		}
		if (after < 0 || expr[after] != '(') {
			continue;
		}
		const int close = _find_matching_paren(expr, after);
		if (close == -1) {
			continue;
		}
		const Array args = _split_top_level(expr.substr(after + 1, close - after - 1), ',');
		const int recv_start = _receiver_start(expr, i);
		if (recv_start == -1 || args.is_empty()) {
			continue;
		}
		const String receiver = expr.substr(recv_start, i - recv_start);
		const bool has_comparison = args.size() >= 2;
		const bool ignore_case = has_comparison && String(args[1]).to_lower().contains("ignorecase");
		const String arg0 = _convert_expression(String(args[0]));
		String replacement;
		if (method == "Equals") {
			replacement = ignore_case
					? "(str(" + receiver + ").to_lower() == str(" + arg0 + ").to_lower())"
					: "(str(" + receiver + ") == str(" + arg0 + "))";
		} else if (ignore_case) {
			replacement = "str(" + receiver + ").to_lower()." + (method == "EndsWith" ? "ends_with" : "begins_with") + "(str(" + arg0 + ").to_lower())";
		} else {
			replacement = receiver + "." + (method == "EndsWith" ? "ends_with" : "begins_with") + "(" + arg0 + ")";
		}
		expr = expr.substr(0, recv_start) + replacement + expr.substr(close + 1);
		i = recv_start + replacement.length() - 1;
	}
	return expr;
}

// Rewrites `int.TryParse(text, out value)` and friends into a GDScript validity
// check. The parsed value is not extracted because GDScript has no `out`
// parameters; callers typically only branch on success.
String _rewrite_try_parse(const String &p_expr) {
	static const char *const numeric_types[] = {
		"int", "long", "short", "byte", "uint", "ulong", "ushort", "sbyte",
		"float", "double", "decimal", "bool", "Int32", "Int64", "UInt32", "UInt64", "Single", "Double", "Boolean"
	};
	String expr = p_expr;
	for (const char *type_name : numeric_types) {
		const String needle = String(type_name) + ".TryParse(";
		int pos = 0;
		while (true) {
			pos = expr.find(needle, pos);
			if (pos == -1) {
				break;
			}
			// `long.TryParse` also matches inside `ulong.TryParse`; require a
			// token boundary before the type name.
			if (pos > 0 && _is_identifier_char(expr[pos - 1])) {
				pos += String(type_name).length();
				continue;
			}
			const int open = pos + String(type_name).length() + String(".TryParse").length();
			const int close = _find_matching_paren(expr, open);
			if (close == -1) {
				break;
			}
			const Array args = _split_top_level(expr.substr(open + 1, close - open - 1), ',');
			if (args.is_empty()) {
				pos = close + 1;
				continue;
			}
			const String arg = _convert_expression(String(args[0]));
			const String lowered = String(type_name).to_lower();
			String replacement;
			if (lowered == "bool" || lowered == "boolean") {
				replacement = "(str(" + arg + ").strip_edges().to_lower() in [\"true\", \"false\"])";
			} else if (lowered == "float" || lowered == "double" || lowered == "decimal" || lowered == "single") {
				replacement = "str(" + arg + ").strip_edges().is_valid_float()";
			} else {
				replacement = "str(" + arg + ").strip_edges().is_valid_int()";
			}
			expr = expr.substr(0, pos) + replacement + expr.substr(close + 1);
			pos += replacement.length();
		}
	}
	return expr;
}

String _convert_mouse_button_literals(const String &p_expr) {
	String expr = p_expr;
	const String call = "Input.is_mouse_button_pressed(";
	int pos = 0;
	while (true) {
		const int found = expr.find(call, pos);
		if (found == -1) {
			break;
		}
		const int arg_start = found + call.length();
		int arg_end = arg_start;
		while (arg_end < expr.length()) {
			const char32_t digit = expr[arg_end];
			if (digit < '0' || digit > '9') {
				break;
			}
			arg_end++;
		}
		const String digits = expr.substr(arg_start, arg_end - arg_start);
		int tail = arg_end;
		while (tail < expr.length() && expr[tail] == ' ') {
			tail++;
		}
		if (!digits.is_empty() && tail < expr.length() && expr[tail] == ')') {
			String replacement = "MOUSE_BUTTON_LEFT";
			if (digits == "1") {
				replacement = "MOUSE_BUTTON_RIGHT";
			} else if (digits == "2") {
				replacement = "MOUSE_BUTTON_MIDDLE";
			} else if (digits == "3") {
				replacement = "MOUSE_BUTTON_WHEEL_UP";
			} else if (digits == "4") {
				replacement = "MOUSE_BUTTON_WHEEL_DOWN";
			}
			expr = expr.substr(0, arg_start) + replacement + expr.substr(arg_end);
			pos = arg_start + replacement.length();
		} else {
			pos = arg_start;
		}
	}
	return expr;
}

String _convert_keycode_names(const String &p_expr) {
	struct Mapping {
		const char *from;
		const char *to;
	};
	static const Mapping mappings[] = {
		{ "KeyCode.Alpha0", "KEY_0" },
		{ "KeyCode.Alpha1", "KEY_1" },
		{ "KeyCode.Alpha2", "KEY_2" },
		{ "KeyCode.Alpha3", "KEY_3" },
		{ "KeyCode.Alpha4", "KEY_4" },
		{ "KeyCode.Alpha5", "KEY_5" },
		{ "KeyCode.Alpha6", "KEY_6" },
		{ "KeyCode.Alpha7", "KEY_7" },
		{ "KeyCode.Alpha8", "KEY_8" },
		{ "KeyCode.Alpha9", "KEY_9" },
		{ "KeyCode.Keypad0", "KEY_KP_0" },
		{ "KeyCode.Keypad1", "KEY_KP_1" },
		{ "KeyCode.Keypad2", "KEY_KP_2" },
		{ "KeyCode.Keypad3", "KEY_KP_3" },
		{ "KeyCode.Keypad4", "KEY_KP_4" },
		{ "KeyCode.Keypad5", "KEY_KP_5" },
		{ "KeyCode.Keypad6", "KEY_KP_6" },
		{ "KeyCode.Keypad7", "KEY_KP_7" },
		{ "KeyCode.Keypad8", "KEY_KP_8" },
		{ "KeyCode.Keypad9", "KEY_KP_9" },
		{ "KeyCode.Return", "KEY_ENTER" },
		{ "KeyCode.KeypadEnter", "KEY_KP_ENTER" },
		{ "KeyCode.LeftShift", "KEY_SHIFT" },
		{ "KeyCode.RightShift", "KEY_SHIFT" },
		{ "KeyCode.LeftControl", "KEY_CTRL" },
		{ "KeyCode.RightControl", "KEY_CTRL" },
		{ "KeyCode.LeftAlt", "KEY_ALT" },
		{ "KeyCode.RightAlt", "KEY_ALT" },
		{ "KeyCode.LeftCommand", "KEY_META" },
		{ "KeyCode.RightCommand", "KEY_META" },
		{ "KeyCode.LeftArrow", "KEY_LEFT" },
		{ "KeyCode.RightArrow", "KEY_RIGHT" },
		{ "KeyCode.UpArrow", "KEY_UP" },
		{ "KeyCode.DownArrow", "KEY_DOWN" },
		{ "KeyCode.Backspace", "KEY_BACKSPACE" },
		{ "KeyCode.Escape", "KEY_ESCAPE" },
		{ "KeyCode.Tab", "KEY_TAB" },
		{ "KeyCode.Space", "KEY_SPACE" },
		{ "KeyCode.Delete", "KEY_DELETE" },
		{ "KeyCode.Insert", "KEY_INSERT" },
		{ "KeyCode.Home", "KEY_HOME" },
		{ "KeyCode.End", "KEY_END" },
		{ "KeyCode.PageUp", "KEY_PAGEUP" },
		{ "KeyCode.PageDown", "KEY_PAGEDOWN" },
		{ "KeyCode.Equals", "KEY_EQUAL" },
		{ "KeyCode.Minus", "KEY_MINUS" },
		{ "KeyCode.Comma", "KEY_COMMA" },
		{ "KeyCode.Period", "KEY_PERIOD" },
		{ "KeyCode.Slash", "KEY_SLASH" },
		{ "KeyCode.Backslash", "KEY_BACKSLASH" },
		{ "KeyCode.Semicolon", "KEY_SEMICOLON" },
		{ "KeyCode.Quote", "KEY_APOSTROPHE" },
		{ "KeyCode.LeftBracket", "KEY_BRACKETLEFT" },
		{ "KeyCode.RightBracket", "KEY_BRACKETRIGHT" },
		{ "KeyCode.BackQuote", "KEY_QUOTELEFT" },
		{ "KeyCode.Minus", "KEY_MINUS" },
		{ "KeyCode.Mouse0", "MOUSE_BUTTON_LEFT" },
		{ "KeyCode.Mouse1", "MOUSE_BUTTON_RIGHT" },
		{ "KeyCode.Mouse2", "MOUSE_BUTTON_MIDDLE" },
		{ "KeyCode.None", "KEY_NONE" },
	};
	String expr = p_expr;
	for (const Mapping &mapping : mappings) {
		expr = expr.replace(mapping.from, mapping.to);
	}
	return expr;
}

int _find_group_end(const String &p_text, int p_open) {
	const char32_t open = p_text[p_open];
	const char32_t close = open == '(' ? ')' : (open == '[' ? ']' : '}');
	bool in_string = false;
	char32_t quote = 0;
	bool escape = false;
	int depth = 0;
	for (int i = p_open; i < p_text.length(); i++) {
		const char32_t c = p_text[i];
		if (in_string) {
			if (escape) {
				escape = false;
			} else if (c == '\\') {
				escape = true;
			} else if (c == quote) {
				in_string = false;
			}
			continue;
		}
		if (c == '"' || c == '\'') {
			in_string = true;
			quote = c;
		} else if (c == open) {
			depth++;
		} else if (c == close) {
			depth--;
			if (depth == 0) {
				return i;
			}
		}
	}
	return -1;
}

String _rewrite_string_concatenation(const String &p_expr) {
	// First rewrite every parenthesized/bracketed group so arguments and
	// conditions get their own concatenation chains.
	String expr;
	bool in_string = false;
	char32_t quote = 0;
	bool escape = false;
	for (int i = 0; i < p_expr.length(); i++) {
		const char32_t c = p_expr[i];
		if (in_string) {
			if (escape) {
				escape = false;
			} else if (c == '\\') {
				escape = true;
			} else if (c == quote) {
				in_string = false;
			}
			expr += (char32_t)c;
			continue;
		}
		if (c == '"' || c == '\'') {
			in_string = true;
			quote = c;
			expr += (char32_t)c;
		} else if (c == '(' || c == '[' || c == '{') {
			const int end = _find_group_end(p_expr, i);
			if (end == -1) {
				expr += (char32_t)c;
			} else {
				const String inner = p_expr.substr(i + 1, end - i - 1);
				expr += (char32_t)c;
				expr += _rewrite_string_concatenation(inner);
				expr += p_expr[end];
				i = end;
			}
		} else {
			expr += (char32_t)c;
		}
	}

	// Rewrite each top-level comma-separated argument independently.
	String result;
	bool changed = false;
	int chunk_start = 0;
	Vector<String> chunks;
	in_string = false;
	quote = 0;
	escape = false;
	int depth = 0;
	for (int i = 0; i <= expr.length(); i++) {
		const char32_t c = i < expr.length() ? expr[i] : ',';
		if (in_string) {
			if (escape) {
				escape = false;
			} else if (c == '\\') {
				escape = true;
			} else if (c == quote) {
				in_string = false;
			}
			continue;
		}
		if (c == '"' || c == '\'') {
			in_string = true;
			quote = c;
		} else if (c == '(' || c == '[' || c == '{') {
			depth++;
		} else if (c == ')' || c == ']' || c == '}') {
			depth--;
		} else if (c == ',' && depth == 0) {
			chunks.push_back(expr.substr(chunk_start, i - chunk_start));
			chunk_start = i + 1;
		}
	}

	for (int chunk_index = 0; chunk_index < chunks.size(); chunk_index++) {
		if (chunk_index > 0) {
			result += ",";
		}
		const String chunk = chunks[chunk_index];
		Vector<String> operands;
		in_string = false;
		quote = 0;
		escape = false;
		depth = 0;
		int start = 0;
		for (int i = 0; i < chunk.length(); i++) {
			const char32_t c = chunk[i];
			if (in_string) {
				if (escape) {
					escape = false;
				} else if (c == '\\') {
					escape = true;
				} else if (c == quote) {
					in_string = false;
				}
				continue;
			}
			if (c == '"' || c == '\'') {
				in_string = true;
				quote = c;
			} else if (c == '(' || c == '[' || c == '{') {
				depth++;
			} else if (c == ')' || c == ']' || c == '}') {
				depth--;
			} else if (c == '+' && depth == 0) {
				const bool next_plus = i + 1 < chunk.length() && chunk[i + 1] == '+';
				const bool prev_plus = i > 0 && chunk[i - 1] == '+';
				if (!next_plus && !prev_plus) {
					operands.push_back(chunk.substr(start, i - start).strip_edges());
					start = i + 1;
				}
			}
		}
		operands.push_back(chunk.substr(start).strip_edges());
		if (operands.size() < 2) {
			result += chunk;
			continue;
		}

		auto is_string_operand = [](const String &p_operand) {
			return p_operand.begins_with("\"") || p_operand.begins_with("'") ||
					p_operand.begins_with("str(") || p_operand.begins_with("String(") ||
					p_operand.contains(".to_string(");
		};
		bool has_string = false;
		for (const String &operand : operands) {
			if (is_string_operand(operand)) {
				has_string = true;
				break;
			}
		}
		if (!has_string) {
			result += chunk;
			continue;
		}
		changed = true;
		for (int i = 0; i < operands.size(); i++) {
			if (i > 0) {
				result += " + ";
			}
			const String &operand = operands[i];
			if (is_string_operand(operand)) {
				result += operand;
			} else {
				result += "str(" + operand + ")";
			}
		}
	}

	return changed ? result : expr;
}

String _convert_clamp01_calls(const String &p_expr) {
	String expr = p_expr;
	while (true) {
		const int pos = expr.find("Mathf.Clamp01(");
		if (pos == -1) {
			break;
		}
		const int open = pos + String("Mathf.Clamp01").length();
		const int close = _find_matching_paren(expr, open);
		if (close == -1) {
			break;
		}
		const String inner = expr.substr(open + 1, close - open - 1).strip_edges();
		const String replacement = "clampf(" + inner + ", 0.0, 1.0)";
		expr = expr.substr(0, pos) + replacement + expr.substr(close + 1);
	}
	return expr;
}

String _convert_property_id_calls(const String &p_expr) {
	String expr = p_expr;
	while (true) {
		const int pos = expr.find("Shader.PropertyToID(");
		if (pos == -1) {
			break;
		}
		const int open = pos + String("Shader.PropertyToID").length();
		const int close = _find_matching_paren(expr, open);
		if (close == -1) {
			break;
		}
		const String inner = expr.substr(open + 1, close - open - 1).strip_edges();
		expr = expr.substr(0, pos) + inner + expr.substr(close + 1);
	}
	return expr;
}

String _convert_expression(const String &p_expr) {
	String expr = _normalize_call_spacing(p_expr);
	expr = _rewrite_string_comparison(expr);
	expr = _rewrite_try_parse(expr);
	expr = _rewrite_null_conditional(expr);
	expr = _convert_block_lambdas(expr);
	expr = _convert_nameof_calls(expr);
	expr = _convert_to_string_calls(expr);

	expr = _convert_interpolated(expr);
	expr = _convert_ternary(expr);

	expr = _convert_generic_call(expr, "GetComponentInChildren", "find_child", true);
	expr = _convert_generic_call(expr, "GetComponentInParent", "get_node_or_null");
	expr = _convert_generic_call(expr, "GetComponent", "get_node_or_null");
	expr = _convert_generic_call(expr, "FindObjectOfType", "get_tree().get_first_node_in_group");
	expr = _convert_components_call(expr, "GetComponentsInChildren", "_redot_components_in_children");
	expr = _convert_components_call(expr, "GetComponentsInParent", "_redot_components_in_children");
	expr = _convert_components_call(expr, "GetComponents", "_redot_components_in_children");
	expr = _strip_generic_arguments(expr);
	expr = _strip_casts(expr);
	// C# out/ref parameters have no GDScript equivalent; pass the variable and
	// let the generated method mutate it directly. The declaration (`out ulong
	// lobbyId`, `out var lobbyId`) is reduced to just the variable name so the
	// call parses as ordinary GDScript.
	expr = _strip_out_type_keyword(expr, "out");
	expr = _strip_out_type_keyword(expr, "ref");
	expr = _strip_as_casts(expr);

	// Constructors and object creation.
	expr = expr.replace("System.Collections.Generic.", "");
	expr = expr.replace("new Vector2(", "Vector2(");
	expr = expr.replace("new Vector3(", "Vector3(");
	expr = expr.replace("new Vector4(", "Vector4(");
	expr = expr.replace("new Quaternion(", "Quaternion(");
	expr = expr.replace("new Color(", "Color(");
	// `new List<T>()` / `new T[]` -> `[]`
	while (true) {
		const int list_pos = expr.find("new List<");
		if (list_pos == -1) {
			break;
		}
		int depth = 0;
		int end = list_pos + 8;
		for (; end < expr.length(); end++) {
			if (expr[end] == '<') {
				depth++;
			} else if (expr[end] == '>') {
				depth--;
				if (depth == 0) {
					break;
				}
			}
		}
		if (end >= expr.length()) {
			break;
		}
		int tail = end + 1;
		while (tail < expr.length() && expr[tail] == ' ') {
			tail++;
		}
		String list_replacement = "[]";
		if (tail < expr.length() && expr[tail] == '(') {
			const int close = _find_matching_paren(expr, tail);
			if (close == -1) {
				break;
			}
			const String inner = expr.substr(tail + 1, close - tail - 1).strip_edges();
			if (!inner.is_empty()) {
				list_replacement = "_redot_list(" + inner + ")";
			}
			tail = close + 1;
		}
		expr = expr.substr(0, list_pos) + list_replacement + expr.substr(tail);
	}
	expr = _convert_new_arrays(expr);
	expr = _replace_generic_new(expr, "new Dictionary<", "{}");
	expr = _replace_generic_new(expr, "new HashSet<", "[]");
	expr = _replace_generic_new(expr, "new Queue<", "[]");
	expr = _replace_generic_new(expr, "new Stack<", "[]");
	expr = _strip_delegate_constructors(expr);
	expr = _convert_generic_new(expr);
	expr = _replace_identifier_word(expr, "StringBuilder.new(", "_RedotStringBuilder.new(");
	// Keep the GameObject name argument (the first one) by routing through the
	// compatibility helper before the generic `new ` stripping below.
	expr = expr.replace("new GameObject(", "_redot_gameobject(");
	expr = expr.replace("new ", "");
	expr = _replace_constructor_calls(expr, "GameObject.CreatePrimitive", "MeshInstance3D.new");
	expr = _replace_constructor_calls(expr, "GameObject", "Node3D.new");
	expr = _replace_constructor_calls(expr, "Material", "StandardMaterial3D.new");
	expr = _replace_constructor_calls(expr, "Texture2D", "ImageTexture.new");

	// Unity API -> Godot API.
	expr = expr.replace("Debug.LogWarning(", "push_warning(");
	expr = expr.replace("Debug.LogError(", "push_error(");
	expr = expr.replace("Debug.Log(", "print(");
	expr = expr.replace("Debug.Assert(", "assert(");
	expr = expr.replace("Debug.DrawLine(", "# Debug.DrawLine(");

	expr = expr.replace("Time.deltaTime", "get_process_delta_time()");
	expr = expr.replace("Time.fixedDeltaTime", "get_process_delta_time()");
	expr = expr.replace("Time.unscaledDeltaTime", "get_process_delta_time()");
	// Longer names first: `Time.timeScale` must not be cut by `Time.time`.
	expr = expr.replace("Time.timeScale", "Engine.time_scale");
	expr = expr.replace("Time.fixedTime", "(Time.get_ticks_msec() / 1000.0)");
	expr = expr.replace("Time.unscaledTime", "(Time.get_ticks_msec() / 1000.0)");
	expr = expr.replace("Time.realtimeSinceStartup", "(Time.get_ticks_msec() / 1000.0)");
	expr = expr.replace("Time.frameCount", "Engine.get_frames_drawn()");
	expr = expr.replace("Time.time", "(Time.get_ticks_msec() / 1000.0)");

	expr = expr.replace("Mathf.Abs(", "abs(");
	expr = expr.replace("Mathf.Clamp(", "clampf(");
	expr = _convert_clamp01_calls(expr);
	expr = expr.replace("Mathf.Lerp(", "lerpf(");
	expr = expr.replace("Mathf.Min(", "minf(");
	expr = expr.replace("Mathf.Max(", "maxf(");
	expr = expr.replace("Mathf.Sin(", "sin(");
	expr = expr.replace("Mathf.Cos(", "cos(");
	expr = expr.replace("Mathf.Tan(", "tan(");
	expr = expr.replace("Mathf.Sqrt(", "sqrt(");
	expr = expr.replace("Mathf.Pow(", "pow(");
	expr = expr.replace("Mathf.Round(", "roundf(");
	expr = expr.replace("Mathf.Floor(", "floorf(");
	expr = expr.replace("Mathf.Ceil(", "ceilf(");
	expr = expr.replace("Mathf.RoundToInt(", "roundi(");
	expr = expr.replace("Mathf.FloorToInt(", "floori(");
	expr = expr.replace("Mathf.CeilToInt(", "ceili(");
	expr = expr.replace("Mathf.Sign(", "sign(");
	expr = expr.replace("Mathf.SmoothDamp(", "_redot_smooth_damp(");
	expr = expr.replace("Mathf.SmoothStep(", "smoothstep(");
	expr = expr.replace("Mathf.MoveTowards(", "move_toward(");
	expr = expr.replace("Mathf.Deg2Rad", "DEG_TO_RAD");
	expr = expr.replace("Mathf.Rad2Deg", "RAD_TO_DEG");
	expr = expr.replace("Mathf.PI", "PI");
	expr = expr.replace("Mathf.Infinity", "INF");
	expr = expr.replace("Vector3.SmoothDamp(", "_redot_smooth_damp(");

	expr = expr.replace("Vector3.zero", "Vector3.ZERO");
	expr = expr.replace("Vector3.one", "Vector3.ONE");
	expr = expr.replace("Vector3.forward", "Vector3.FORWARD");
	expr = expr.replace("Vector3.back", "Vector3.BACK");
	expr = expr.replace("Vector3.up", "Vector3.UP");
	expr = expr.replace("Vector3.down", "Vector3.DOWN");
	expr = expr.replace("Vector3.left", "Vector3.LEFT");
	expr = expr.replace("Vector3.right", "Vector3.RIGHT");
	expr = expr.replace("Vector2.zero", "Vector2.ZERO");
	expr = expr.replace("Vector2.one", "Vector2.ONE");
	expr = expr.replace("Vector2.up", "Vector2.UP");
	expr = expr.replace("Vector2.down", "Vector2.DOWN");
	expr = expr.replace("Vector2.left", "Vector2.LEFT");
	expr = expr.replace("Vector2.right", "Vector2.RIGHT");
	expr = expr.replace("Quaternion.identity", "Quaternion.IDENTITY");
	expr = _convert_euler_calls(expr);
	expr = expr.replace("Quaternion.LookRotation(", "Basis.looking_at(");
	expr = expr.replace("Quaternion.Slerp(", "_redot_quaternion_slerp(");
	expr = expr.replace("Vector3.Distance(", "_redot_vector3_distance(");
	expr = expr.replace("Vector3.Lerp(", "_redot_vector3_lerp(");
	expr = expr.replace("Vector3.ProjectOnPlane(", "_redot_project_on_plane(");
	expr = expr.replace("Vector3.SmoothDamp(", "_redot_smooth_damp(");
	expr = expr.replace("Vector2.Angle(", "_redot_vector2_angle(");
	expr = expr.replace("Vector2.Distance(", "_redot_vector3_distance(");
	expr = expr.replace("Vector2.Lerp(", "_redot_vector3_lerp(");
	expr = expr.replace("Vector3.Cross(", "_redot_cross(");
	expr = expr.replace("Vector3.Dot(", "_redot_dot(");
	expr = expr.replace("Vector2.Dot(", "_redot_dot(");
	expr = expr.replace("Color.Lerp(", "_redot_color_lerp(");
	expr = expr.replace("Texture2D.new(", "_redot_texture2d(");

	// Unity named colors are uppercase constants in Redot.
	expr = expr.replace("Color.white", "Color.WHITE");
	expr = expr.replace("Color.black", "Color.BLACK");
	expr = expr.replace("Color.red", "Color.RED");
	expr = expr.replace("Color.green", "Color.GREEN");
	expr = expr.replace("Color.blue", "Color.BLUE");
	expr = expr.replace("Color.yellow", "Color.YELLOW");
	expr = expr.replace("Color.cyan", "Color.CYAN");
	expr = expr.replace("Color.magenta", "Color.MAGENTA");
	expr = expr.replace("Color.gray", "Color.GRAY");
	// Keep both spellings Unity accepts without tripping the spell checker on
	// the source of this converter itself.
	expr = expr.replace("Color.gr"
						"ey",
			"Color.GRAY");
	expr = expr.replace("Color.clear", "Color.TRANSPARENT");
	expr = expr.replace("string.Empty", "\"\"");
	expr = expr.replace("String.Empty", "\"\"");

	// Unity code often qualifies names with its own namespaces; Redot has no
	// equivalent, so the prefix is dropped and the type mapping comes after.
	expr = expr.replace("UnityEngine.UI.", "");
	expr = expr.replace("UnityEngine.", "");

	// Unity component references to a node's transform are the node itself in
	// Redot (`gameObject.transform.position` is just `position`). Full
	// `transform.<member>` forms are mapped before the remaining prefix is
	// stripped, otherwise `transform.forward` would turn into `forward`.
	expr = expr.replace("transform.parent", "get_parent()");
	expr = expr.replace(".transform.parent", ".get_parent()");
	expr = expr.replace("transform.childCount", "get_child_count()");
	expr = expr.replace(".transform.childCount", ".get_child_count()");
	expr = expr.replace("transform.GetChild(", "get_child(");
	expr = expr.replace(".transform.GetChild(", ".get_child(");
	expr = expr.replace("transform.localPosition", "position");
	expr = expr.replace("transform.localRotation", "quaternion");
	expr = expr.replace("transform.localScale", "scale");
	expr = expr.replace("transform.localEulerAngles", "rotation");
	expr = expr.replace("transform.eulerAngles", "global_rotation");
	expr = expr.replace("transform.position", "position");
	expr = expr.replace("transform.rotation", "quaternion");
	expr = expr.replace(".transform.forward", ".basis.z * -1.0");
	expr = expr.replace(".transform.right", ".basis.x");
	expr = expr.replace(".transform.up", ".basis.y");
	expr = expr.replace("transform.forward", "(-basis.z)");
	expr = expr.replace("transform.right", "basis.x");
	expr = expr.replace("transform.up", "basis.y");
	expr = expr.replace("transform.gameObject", "");
	expr = expr.replace(".transform.position", ".position");
	expr = expr.replace(".transform.rotation", ".quaternion");
	expr = expr.replace("this.transform.", "");
	expr = expr.replace(".transform.", ".");
	expr = expr.replace("transform.", "");
	expr = expr.replace(".transform", "");
	// Unity transform properties keep their Unity spelling when `this.transform`
	// or the `transform.` prefix was stripped above.
	expr = _replace_identifier(expr, "localPosition", "position");
	expr = _replace_identifier(expr, "localRotation", "quaternion");
	expr = _replace_identifier(expr, "localScale", "scale");
	expr = _replace_identifier(expr, "localEulerAngles", "rotation");
	expr = _replace_identifier(expr, "eulerAngles", "global_rotation");
	expr = _replace_identifier(expr, "transform", "self");
	expr = _replace_identifier(expr, "gameObject", "self");
	expr = expr.replace("Rendering.", "");

	expr = expr.replace("GameObject.FindWithTag(", "get_tree().get_first_node_in_group(");
	expr = expr.replace("FindWithTag(", "get_tree().get_first_node_in_group(");
	expr = expr.replace("GameObject.Find(", "get_node_or_null(");
	expr = _rewrite_method_call(expr, "Find", "_redot_find_child", true);
	expr = _rewrite_method_call(expr, "SetParent", "_redot_set_parent", true);
	expr = _rewrite_method_call(expr, "SetActive", "_redot_set_active", true);
	expr = _rewrite_method_call(expr, "Rotate", "_redot_rotate", true);
	expr = _rewrite_method_call(expr, "Translate", "_redot_translate", true);
	expr = _rewrite_method_call(expr, "LookAt", "_redot_look_at", true);
	expr = _rewrite_method_call(expr, "InverseTransformDirection", "_redot_inverse_transform_direction", true);
	expr = _rewrite_method_call(expr, "IsChildOf", "_redot_is_child_of", true);

	expr = expr.replace("gameObject.activeSelf", "visible");
	expr = expr.replace("gameObject.name", "name");
	expr = expr.replace(".activeSelf", ".visible");
	expr = expr.replace(".enabled", ".visible");
	expr = _replace_identifier(expr, "isActiveAndEnabled", "is_visible_in_tree()");
	expr = _rename_lifecycle_calls(expr);

	expr = expr.replace("Object.DestroyImmediate(", "_redot_destroy(");
	expr = expr.replace("Object.Destroy(", "_redot_destroy(");
	expr = expr.replace("DestroyImmediate(", "_redot_destroy(");
	expr = expr.replace("Destroy(", "_redot_destroy(");
	expr = expr.replace("Instantiate(", "_redot_instantiate(");
	expr = expr.replace("FindObjectOfType<", "find_object_of_type<");
	expr = expr.replace("Application.Quit()", "get_tree().quit()");
	expr = expr.replace("DontDestroyOnLoad(", "_redot_dont_destroy_on_load(");
	expr = expr.replace("SceneManager.LoadScene(", "_redot_load_scene(");
	expr = expr.replace("SceneUtility.GetBuildIndexByScenePath(", "_redot_build_index(");
	expr = expr.replace("System.IO.Path.GetFileNameWithoutExtension(", "_redot_file_stem(");
	expr = expr.replace("Path.GetFileNameWithoutExtension(", "_redot_file_stem(");

	expr = expr.replace("Input.GetAxisRaw(\"Horizontal\")", "Input.get_axis(\"ui_left\", \"ui_right\")");
	expr = expr.replace("Input.GetAxis(\"Horizontal\")", "Input.get_axis(\"ui_left\", \"ui_right\")");
	expr = expr.replace("Input.GetAxisRaw(\"Vertical\")", "Input.get_axis(\"ui_up\", \"ui_down\")");
	expr = expr.replace("Input.GetAxis(\"Vertical\")", "Input.get_axis(\"ui_up\", \"ui_down\")");
	expr = expr.replace("Input.GetKeyDown(", "Input.is_key_pressed(");
	expr = expr.replace("Input.GetKeyUp(", "Input.is_key_pressed(");
	expr = expr.replace("Input.GetKey(", "Input.is_key_pressed(");
	expr = expr.replace("Input.GetMouseButtonDown(", "Input.is_mouse_button_pressed(");
	expr = expr.replace("Input.GetMouseButtonUp(", "Input.is_mouse_button_pressed(");
	expr = expr.replace("Input.GetMouseButton(", "Input.is_mouse_button_pressed(");
	expr = expr.replace("Input.GetButtonDown(", "_redot_button_down(");
	expr = expr.replace("Input.GetButtonUp(", "_redot_button_up(");
	expr = expr.replace("Input.GetButton(", "_redot_button_down(");
	expr = expr.replace("Input.GetAxisRaw(", "Input.get_action_strength(");
	expr = expr.replace("Input.GetAxis(", "Input.get_action_strength(");
	// Unity UI enums collide with native Redot class names (`Image`, `Slider`),
	// so replace them with the numeric values Unity assigns.
	static const char *const ui_enums[][2] = {
		{ "Image.Type.Simple", "0" },
		{ "Image.Type.Sliced", "1" },
		{ "Image.Type.Tiled", "2" },
		{ "Image.Type.Filled", "3" },
		{ "Image.FillMethod.Horizontal", "0" },
		{ "Image.FillMethod.Vertical", "1" },
		{ "Image.FillMethod.Radial90", "2" },
		{ "Image.FillMethod.Radial180", "3" },
		{ "Image.FillMethod.Radial360", "4" },
		{ "Slider.Direction.LeftToRight", "0" },
		{ "Slider.Direction.RightToLeft", "1" },
		{ "Slider.Direction.BottomToTop", "2" },
		{ "Slider.Direction.TopToBottom", "3" },
		{ "Selectable.Transition.None", "0" },
		{ "Selectable.Transition.ColorTint", "1" },
		{ "Selectable.Transition.SpriteSwap", "2" },
		{ "Selectable.Transition.Animation", "3" },
		{ "TextAnchor.UpperLeft", "0" },
		{ "TextAnchor.UpperCenter", "1" },
		{ "TextAnchor.UpperRight", "2" },
		{ "TextAnchor.MiddleLeft", "3" },
		{ "TextAnchor.MiddleCenter", "4" },
		{ "TextAnchor.MiddleRight", "5" },
		{ "TextAnchor.LowerLeft", "6" },
		{ "TextAnchor.LowerCenter", "7" },
		{ "TextAnchor.LowerRight", "8" },
		{ "FontStyle.Normal", "0" },
		{ "FontStyle.Bold", "1" },
		{ "FontStyle.Italic", "2" },
		{ "FontStyle.BoldAndItalic", "3" },
		{ "HorizontalWrapMode.Wrap", "0" },
		{ "HorizontalWrapMode.Overflow", "1" },
		{ "VerticalWrapMode.Truncate", "0" },
		{ "VerticalWrapMode.Overflow", "1" },
		{ "Navigation.Mode.None", "0" },
		{ "Navigation.Mode.Horizontal", "1" },
		{ "Navigation.Mode.Vertical", "2" },
		{ "Navigation.Mode.Automatic", "3" },
		{ "Navigation.Mode.Explicit", "4" },
	};
	for (const auto &entry : ui_enums) {
		expr = expr.replace(entry[0], entry[1]);
	}
	expr = expr.replace("Input.mousePosition", "get_viewport().get_mouse_position()");
	expr = expr.replace("Input.anyKeyDown", "Input.is_anything_pressed()");
	expr = expr.replace("Screen.width", "get_viewport().get_visible_rect().size.x");
	expr = expr.replace("Screen.height", "get_viewport().get_visible_rect().size.y");
	expr = _convert_mouse_button_literals(expr);
	expr = _convert_keycode_names(expr);
	expr = expr.replace("KeyCode.", "KEY_");
	expr = expr.replace("MOUSE_BUTTON_LEFT", "MOUSE_BUTTON_LEFT");
	expr = expr.replace("Random.Range(", "randf_range(");
	expr = expr.replace("Random.value", "randf()");
	expr = expr.replace("Random.rotation", "_redot_random_rotation()");
	expr = expr.replace("PlayerPrefs.GetInt(", "_redot_prefs_get(");
	expr = expr.replace("PlayerPrefs.GetFloat(", "_redot_prefs_get(");
	expr = expr.replace("PlayerPrefs.GetString(", "_redot_prefs_get(");
	expr = expr.replace("PlayerPrefs.SetInt(", "_redot_prefs_set(");
	expr = expr.replace("PlayerPrefs.SetFloat(", "_redot_prefs_set(");
	expr = expr.replace("PlayerPrefs.SetString(", "_redot_prefs_set(");
	expr = expr.replace("PlayerPrefs.HasKey(", "_redot_prefs_has(");
	expr = expr.replace("PlayerPrefs.Save()", "pass");
	expr = expr.replace("Physics.Raycast(", "_redot_raycast(");

	expr = expr.replace("string.Format(", "_redot_format(");
	expr = expr.replace("String.Format(", "_redot_format(");
	expr = expr.replace("string.IsNullOrEmpty(", "_redot_is_empty(");
	expr = expr.replace("string.IsNullOrWhiteSpace(", "_redot_is_empty(");
	expr = expr.replace("int.MaxValue", "2147483647");
	expr = expr.replace("int.MinValue", "-2147483648");
	expr = expr.replace("float.MaxValue", "3.4028235e38");
	expr = expr.replace("float.MinValue", "-3.4028235e38");
	expr = _replace_length_access(expr);
	expr = _replace_member_access(expr, ".Count", ".size()");
	expr = expr.replace(".Contains(", ".has(");
	expr = expr.replace(".Clear()", ".clear()");
	expr = expr.replace(".Add(", ".append(");
	expr = expr.replace(".AddRange(", ".append_array(");
	expr = expr.replace(".RemoveAt(", ".remove_at(");
	expr = expr.replace(".Remove(", ".erase(");
	expr = expr.replace(".ToArray()", ".duplicate()");
	expr = expr.replace(".EndsWith(", ".ends_with(");
	expr = expr.replace(".StartsWith(", ".begins_with(");
	expr = expr.replace(".Replace(", ".replace(");
	expr = expr.replace(".Substring(", ".substr(");
	expr = expr.replace(".ToLower()", ".to_lower()");
	expr = expr.replace(".ToUpper()", ".to_upper()");
	expr = expr.replace(".Trim()", ".strip_edges()");
	expr = expr.replace(".TrimEnd()", ".strip_edges(false, true)");
	expr = expr.replace(".TrimStart()", ".strip_edges(true, false)");
	expr = expr.replace(".IndexOf(", ".find(");
	expr = expr.replace(".LastIndexOf(", ".rfind(");
	expr = expr.replace(".CopyTo(", ".assign(");
	expr = expr.replace(".ToLowerInvariant()", ".to_lower()");
	expr = expr.replace(".ToUpperInvariant()", ".to_upper()");
	expr = expr.replace(".sqrMagnitude", ".length_squared()");
	expr = expr.replace(".magnitude", ".length()");
	expr = _replace_member_access(expr, ".Keys", ".keys()");
	expr = _replace_member_access(expr, ".Values", ".values()");
	{
		// Unity's `vector.normalized` is a property; Redot exposes `normalized()`.
		String normalized = expr;
		String rebuilt;
		int search_pos = 0;
		while (true) {
			const int pos = normalized.find(".normalized", search_pos);
			if (pos == -1) {
				rebuilt += normalized.substr(search_pos);
				break;
			}
			const int after = pos + 11;
			if (after < normalized.length() && (_is_identifier_char(normalized[after]) || normalized[after] == '(')) {
				rebuilt += normalized.substr(search_pos, after - search_pos);
				search_pos = after;
				continue;
			}
			rebuilt += normalized.substr(search_pos, pos - search_pos) + ".normalized()";
			search_pos = after;
		}
		expr = rebuilt;
	}
	{
		String rebuilt;
		int search_pos = 0;
		while (true) {
			const int pos = expr.find(".GetLength(", search_pos);
			if (pos == -1) {
				rebuilt += expr.substr(search_pos);
				break;
			}
			const int open = pos + String(".GetLength").length();
			const int close = _find_matching_paren(expr, open);
			if (close == -1) {
				rebuilt += expr.substr(search_pos);
				break;
			}
			rebuilt += expr.substr(search_pos, pos - search_pos) + ".size()";
			search_pos = close + 1;
		}
		expr = rebuilt;
	}
	expr = expr.replace(".ContainsKey(", ".has(");
	expr = expr.replace("GameObject.new(", "_redot_gameobject(");
	expr = expr.replace("Shader.Find(", "_redot_find_shader(");
	expr = _convert_property_id_calls(expr);
	expr = expr.replace("Shader.SetGlobalFloat(", "RenderingServer.global_shader_parameter_set(");
	expr = expr.replace("Shader.SetGlobalInt(", "RenderingServer.global_shader_parameter_set(");
	expr = expr.replace("Shader.SetGlobalVector(", "RenderingServer.global_shader_parameter_set(");
	expr = expr.replace("Shader.SetGlobalColor(", "RenderingServer.global_shader_parameter_set(");
	expr = expr.replace("Shader.SetGlobalTexture(", "RenderingServer.global_shader_parameter_set(");
	expr = expr.replace("Shader.EnableKeyword(", "_redot_shader_keyword(");
	expr = expr.replace("Shader.DisableKeyword(", "_redot_shader_keyword(");
	expr = expr.replace("Shader.EnableKeyword (", "_redot_shader_keyword(");
	expr = expr.replace("Shader.DisableKeyword (", "_redot_shader_keyword(");
	expr = expr.replace("Quaternion.AngleAxis(", "_redot_angle_axis(");
	expr = expr.replace("Quaternion.AngleAxis (", "_redot_angle_axis(");
	expr = expr.replace("Material.new(", "_redot_material(");
	expr = expr.replace("FindObjectsOfType(", "_redot_find_objects(");
	expr = expr.replace("HashSet.new()", "[]");
	expr = expr.replace("Dictionary.new()", "{}");
	expr = expr.replace("Queue.new()", "[]");
	expr = expr.replace("Stack.new()", "[]");
	expr = _replace_identifier(expr, "base", "super");
	expr = _replace_identifier(expr, "this", "self");
	expr = _replace_identifier(expr, "gameObject", "self");
	expr = expr.replace("null", "null");

	// Operators.
	expr = expr.replace("!=", "__REDOT_NE__");
	expr = expr.replace(" && ", " and ");
	expr = expr.replace(" || ", " or ");
	expr = expr.replace("!", "not ");
	expr = expr.replace("__REDOT_NE__", "!=");
	expr = _convert_postfix_ops(expr);

	expr = _convert_multi_subscripts(expr);
	expr = _rewrite_string_concatenation(expr);
	expr = _rewrite_modulo(expr);

	return expr.strip_edges();
}

String _convert_condition(const String &p_condition) {
	String condition = p_condition.strip_edges();
	while (condition.begins_with("(") && condition.ends_with(")")) {
		condition = condition.substr(1, condition.length() - 2).strip_edges();
	}
	return _convert_expression(condition);
}

String _convert_parameter(const String &p_param) {
	String param = p_param.strip_edges();
	if (param.is_empty()) {
		return String();
	}
	// Preserve default values so callers relying on them keep working.
	String default_value;
	const int equals = _find_top_level(param, '=');
	if (equals != -1) {
		default_value = _convert_expression(param.substr(equals + 1).strip_edges());
		param = param.substr(0, equals).strip_edges();
	}
	param = _strip_param_modifiers(param);
	String type;
	String name;
	if (!_split_type_and_name(param, type, name)) {
		String fallback = name.is_empty() ? param : name;
		if (fallback == "_") {
			fallback = "_unused";
		}
		return default_value.is_empty() ? fallback : vformat("%s = %s", fallback, default_value);
	}
	if (name == "_") {
		name = "_unused";
	}
	// Parameter type hints are omitted: C# callers frequently pass `null` or
	// interface-derived values that GDScript's static checks reject.
	const String result = name;
	if (!default_value.is_empty()) {
		return result + " = " + default_value;
	}
	return result;
}

// Builds a GDScript parameter list from a C# parameter list. A `params T[]`
// parameter becomes a fixed set of optional arguments collected into an array
// at the start of the method body, preserving call sites with any arity.
String _convert_method_params(const String &p_raw, String &r_prefix) {
	r_prefix = String();
	String params;
	const Array param_list = _split_top_level_types(p_raw, ',');
	for (int i = 0; i < param_list.size(); i++) {
		String raw = String(param_list[i]).strip_edges();
		if (raw.is_empty()) {
			continue;
		}
		if (raw.begins_with("params ") || raw.contains(" params ")) {
			raw = raw.replace("params ", "").strip_edges();
			String type;
			String name;
			if (!_split_type_and_name(raw, type, name)) {
				name = raw;
			}
			if (name.is_empty() || name == "_") {
				name = "args";
			}
			String call_args;
			for (int a = 0; a < 8; a++) {
				if (!params.is_empty()) {
					params += ", ";
				}
				params += vformat("_redot_arg%d = null", a);
				if (a > 0) {
					call_args += ", ";
				}
				call_args += vformat("_redot_arg%d", a);
			}
			r_prefix += vformat("\tvar %s = [%s]\n", name, call_args);
			continue;
		}
		const String converted = _convert_parameter(raw);
		if (converted.is_empty()) {
			continue;
		}
		if (!params.is_empty()) {
			params += ", ";
		}
		params += converted;
	}
	return params;
}

bool _compound_assignment_op(const String &p_statement, int p_equals, String &r_op) {
	if (p_equals <= 0) {
		return false;
	}
	const char32_t prev = p_statement[p_equals - 1];
	if (prev == '+' || prev == '-' || prev == '*' || prev == '/' || prev == '%' ||
			prev == '&' || prev == '|' || prev == '^') {
		r_op = String::chr(prev);
		return true;
	}
	if ((prev == '<' || prev == '>') && p_equals > 1 && p_statement[p_equals - 2] == prev) {
		r_op = String::chr(prev) + String::chr(prev);
		return true;
	}
	return false;
}

String _convert_loop_increment(const String &p_increment);

String _start_coroutine_expression(const String &p_args) {
	const Array args = _split_top_level(p_args, ',');
	if (args.is_empty()) {
		return String();
	}
	const String first = String(args[0]).strip_edges();
	if (first.begins_with("\"") && first.ends_with("\"")) {
		String extra;
		for (int i = 1; i < args.size(); i++) {
			if (!extra.is_empty()) {
				extra += ", ";
			}
			extra += _convert_expression(String(args[i]).strip_edges());
		}
		return vformat("await _redot_start_coroutine(self, %s, [%s])", first, extra);
	}
	return "await " + _convert_expression(p_args);
}

// Emits one GDScript `var`/`const` per declarator when a C# local declaration
// introduces several variables (`int w = Screen.width, h = Screen.height;`).
// Returns false without emitting when the statement is not such a declaration.
bool _convert_multi_declarator_statement(const String &p_statement, int p_indent, bool p_is_const, Vector<String> &r_out) {
	const Array parts = _split_top_level_types(p_statement, ',');
	if (parts.size() < 2) {
		return false;
	}
	const String first = String(parts[0]).strip_edges();
	const int first_equals = _find_top_level(first, '=');
	const String first_left = (first_equals != -1 ? first.substr(0, first_equals) : first).strip_edges();
	String first_type;
	String first_name;
	if (!_split_type_and_name(first_left, first_type, first_name)) {
		return false;
	}
	if (first_type.contains("(") || first_type.contains("=") || first_type.find(" ") != -1) {
		return false;
	}
	static const char *const non_type_keywords[] = {
		"return", "throw", "new", "if", "else", "for", "foreach", "while", "do", "switch",
		"case", "default", "using", "lock", "yield", "await", "typeof", "sizeof"
	};
	for (const char *keyword : non_type_keywords) {
		if (first_type == keyword) {
			return false;
		}
	}
	const String mapped = _map_type(first_type);
	Vector<String> emitted;
	for (int i = 0; i < parts.size(); i++) {
		const String part = String(parts[i]).strip_edges();
		if (part.is_empty()) {
			return false;
		}
		const int equals = _find_top_level(part, '=');
		const String left = (equals != -1 ? part.substr(0, equals) : part).strip_edges();
		const String right = equals != -1 ? part.substr(equals + 1).strip_edges() : String();
		String name;
		if (i == 0) {
			name = first_name;
		} else if (!left.is_empty() && left.find(" ") == -1 && left.find(".") == -1 && left.find("(") == -1 && left.find("[") == -1) {
			name = left;
		} else {
			String ignored_type;
			if (!_split_type_and_name(left, ignored_type, name) || name.find(" ") != -1) {
				return false;
			}
		}
		if (name.is_empty()) {
			return false;
		}
		if (equals != -1) {
			emitted.push_back(_tabs(p_indent) + vformat("%s %s = %s", p_is_const ? "const" : "var", name, _convert_expression(right)));
		} else if (p_is_const) {
			return false;
		} else if (mapped.is_empty()) {
			emitted.push_back(_tabs(p_indent) + vformat("var %s = null", name));
		} else {
			emitted.push_back(_tabs(p_indent) + vformat("var %s = %s", name, _default_value_for_type(mapped)));
		}
	}
	for (const String &line : emitted) {
		r_out.push_back(line);
	}
	return true;
}

String _convert_statement(const String &p_statement, int p_indent, Vector<String> &r_out, bool p_in_method) {
	String line = p_statement.strip_edges();
	if (line.is_empty()) {
		r_out.push_back(String());
		return String();
	}
	if (line.begins_with("//")) {
		r_out.push_back(_tabs(p_indent) + "#" + line.substr(2));
		return String();
	}
	if (line.begins_with("#")) {
		r_out.push_back(_tabs(p_indent) + "# " + line);
		return String();
	}
	// Normalize C# control keywords written without a space (`if(x)`, `for(;;)`).
	line = line.replace("if(", "if (").replace("for(", "for (").replace("foreach(", "foreach (").replace("while(", "while (").replace("switch(", "switch (");
	if (line.begins_with("[")) {
		return String();
	}
	if (line.begins_with("throw ")) {
		// GDScript has no exceptions; surface the message as an error instead.
		const String value = line.substr(6).trim_suffix(";").strip_edges();
		const int open = value.find("(");
		const int close = open != -1 ? _find_matching_paren(value, open) : -1;
		if (open != -1 && close != -1) {
			const String args = value.substr(open + 1, close - open - 1).strip_edges();
			r_out.push_back(_tabs(p_indent) + "push_error(" + _convert_expression(args) + ")");
		} else {
			r_out.push_back(_tabs(p_indent) + "push_error(" + _convert_expression(value) + ")");
		}
		return String();
	}

	// C# inline `out`/`ref` declarations (`int.TryParse(s, out int id)`)
	// introduce a variable. Emit it as a local first; GDScript has no `out`
	// parameters, so `_convert_expression` strips the declaration to the name.
	{
		static const char *const out_keywords[] = { "out ", "ref " };
		for (const char *keyword : out_keywords) {
			int pos = 0;
			while ((pos = line.find(keyword, pos)) != -1) {
				const bool boundary = pos == 0 || !_is_identifier_char(line[pos - 1]);
				if (!boundary) {
					pos += String(keyword).length();
					continue;
				}
				int type_start = pos + String(keyword).length();
				while (type_start < line.length() && (line[type_start] == ' ' || line[type_start] == '\t')) {
					type_start++;
				}
				int type_end = type_start;
				while (type_end < line.length() && (_is_identifier_char(line[type_end]) || line[type_end] == '.' || line[type_end] == '<' || line[type_end] == '>' || line[type_end] == '[' || line[type_end] == ']')) {
					type_end++;
				}
				int name_start = type_end;
				while (name_start < line.length() && (line[name_start] == ' ' || line[name_start] == '\t')) {
					name_start++;
				}
				int name_end = name_start;
				while (name_end < line.length() && _is_identifier_char(line[name_end])) {
					name_end++;
				}
				const bool has_type = type_end > type_start;
				const bool has_name = name_end > name_start && name_start > type_end;
				if (has_type && has_name) {
					const String name = line.substr(name_start, name_end - name_start);
					const String decl_type = line.substr(type_start, type_end - type_start).strip_edges();
					if (decl_type == "RaycastHit" || decl_type == "UnityEngine.RaycastHit") {
						r_out.push_back(_tabs(p_indent) + "var " + name + " = _RedotRaycastHit.new()");
					} else {
						r_out.push_back(_tabs(p_indent) + "var " + name + " = null");
					}
					pos = name_end;
				} else {
					pos += String(keyword).length();
				}
			}
		}
	}

	if (line.begins_with("if ") || line.begins_with("else if")) {
		const bool is_else = line.begins_with("else if");
		String rest = line.substr(is_else ? 7 : 3).strip_edges();
		String condition;
		String tail;
		if (rest.begins_with("(")) {
			const int close = _find_matching_paren(rest, 0);
			if (close != -1) {
				condition = rest.substr(1, close - 1).strip_edges();
				tail = rest.substr(close + 1).strip_edges();
			} else {
				condition = rest;
			}
		} else {
			const int brace = rest.find("{");
			condition = brace != -1 ? rest.substr(0, brace).strip_edges() : rest;
			if (brace != -1) {
				tail = rest.substr(brace);
			}
		}
		r_out.push_back(_tabs(p_indent) + (is_else ? "elif " : "if ") + _convert_condition(condition) + ":");
		tail = tail.trim_prefix("{").trim_suffix("}").strip_edges();
		if (!tail.is_empty()) {
			// Single-line C# bodies (`if (x) return;`) become an indented block.
			(void)_convert_statement(tail, p_indent + 1, r_out, p_in_method);
		}
		return String();
	}
	if (line.begins_with("else")) {
		r_out.push_back(_tabs(p_indent) + "else:");
		const String tail = line.substr(4).strip_edges().trim_prefix("{").trim_suffix("}").strip_edges();
		if (!tail.is_empty()) {
			(void)_convert_statement(tail, p_indent + 1, r_out, p_in_method);
		}
		return String();
	}
	if (line == "do" || line == "do {") {
		r_out.push_back(_tabs(p_indent) + "while true:");
		return String();
	}
	if (line.begins_with("while ")) {
		if (line.ends_with(";")) {
			// Trailing `while (condition);` of a C# do/while loop.
			const int open = line.find("(");
			const int close = line.rfind(")");
			if (open != -1 && close > open) {
				const String condition = line.substr(open + 1, close - open - 1).strip_edges();
				r_out.push_back(_tabs(p_indent) + "if not (" + _convert_condition(condition) + "): break");
				return String();
			}
		}
		String rest = line.substr(6).strip_edges();
		String condition;
		String tail;
		if (rest.begins_with("(")) {
			const int close = _find_matching_paren(rest, 0);
			if (close != -1) {
				condition = rest.substr(1, close - 1).strip_edges();
				tail = rest.substr(close + 1).strip_edges();
			} else {
				condition = rest;
			}
		} else {
			const int brace = rest.find("{");
			condition = brace != -1 ? rest.substr(0, brace).strip_edges() : rest;
		}
		r_out.push_back(_tabs(p_indent) + "while " + _convert_condition(condition) + ":");
		tail = tail.trim_prefix("{").trim_suffix("}").strip_edges();
		if (!tail.is_empty()) {
			(void)_convert_statement(tail, p_indent + 1, r_out, p_in_method);
		}
		return String();
	}
	if (line.begins_with("for ")) {
		const int open = line.find("(");
		const int close = open != -1 ? _find_matching_paren(line, open) : -1;
		if (open != -1 && close > open) {
			const String header = line.substr(open + 1, close - open - 1);
			// `for (...) DoThing();` keeps the body on the header line.
			const String body = line.substr(close + 1).strip_edges().trim_prefix("{").trim_suffix("}").strip_edges();
			const Array parts = _split_top_level(header, ';');
			if (parts.size() == 3) {
				String init = String(parts[0]).strip_edges();
				const String cond = String(parts[1]).strip_edges();
				const String incr = String(parts[2]).strip_edges();
				const int equals = init.find("=");
				String var_name;
				String start_value;
				bool declares_var = false;
				if (equals != -1) {
					const String init_left = init.substr(0, equals).strip_edges();
					declares_var = init_left.find(" ") != -1 || init_left.find("\t") != -1;
					var_name = init_left.split(" ", false)[init_left.split(" ", false).size() - 1];
					start_value = _convert_expression(init.substr(equals + 1));
				}
				const bool ascending = incr.begins_with(var_name + "++") || incr.begins_with("++" + var_name) ||
						incr.begins_with(var_name + " += 1") || incr.begins_with(var_name + " = " + var_name + " + 1");
				const bool descending = incr.begins_with(var_name + "--") || incr.begins_with("--" + var_name) ||
						incr.begins_with(var_name + " -= 1") || incr.begins_with(var_name + " = " + var_name + " - 1");
				const bool simple_cond = !cond.contains("&&") && !cond.contains("||") && !cond.contains(" and ") && !cond.contains(" or ");
				if (!var_name.is_empty() && declares_var && simple_cond && cond.contains(var_name) && (ascending || descending)) {
					String limit;
					bool inclusive = false;
					if (cond.contains("<=")) {
						inclusive = true;
						limit = cond.substr(cond.find("<=") + 2).strip_edges();
					} else if (cond.contains(">=")) {
						inclusive = true;
						limit = cond.substr(cond.find(">=") + 2).strip_edges();
					} else if (cond.contains("<")) {
						limit = cond.substr(cond.find("<") + 1).strip_edges();
					} else if (cond.contains(">")) {
						limit = cond.substr(cond.find(">") + 1).strip_edges();
					}
					limit = _convert_expression(limit);
					if (!limit.is_empty()) {
						if (ascending) {
							if (inclusive) {
								limit = vformat("(%s + 1)", limit);
							}
							if (start_value == "0") {
								r_out.push_back(_tabs(p_indent) + vformat("for %s in range(%s):", var_name, limit));
							} else {
								r_out.push_back(_tabs(p_indent) + vformat("for %s in range(%s, %s):", var_name, start_value, limit));
							}
						} else {
							if (inclusive) {
								limit = vformat("(%s - 1)", limit);
							}
							r_out.push_back(_tabs(p_indent) + vformat("for %s in range(%s, %s, -1):", var_name, start_value, limit));
						}
						if (!body.is_empty()) {
							(void)_convert_statement(body, p_indent + 1, r_out, p_in_method);
						}
						return String();
					}
				}
				// General C# for loop: emit the initializer, then a while loop.
				// The caller appends the increment at the end of the body.
				if (!init.is_empty()) {
					(void)_convert_statement(init + ";", p_indent, r_out, p_in_method);
				}
				const String converted_cond = _convert_condition(cond);
				r_out.push_back(_tabs(p_indent) + "while " + (converted_cond.is_empty() ? "true" : converted_cond) + ":");
				if (!body.is_empty()) {
					(void)_convert_statement(body, p_indent + 1, r_out, p_in_method);
					const String increment = _convert_loop_increment(incr);
					if (!increment.is_empty()) {
						r_out.push_back(_tabs(p_indent + 1) + increment);
					}
				}
				return String();
			}
		}
		r_out.push_back(_tabs(p_indent) + "# TODO: convert for loop: " + line);
		return String();
	}
	if (line.begins_with("foreach ")) {
		const int open = line.find("(");
		const int close = open != -1 ? _find_matching_paren(line, open) : -1;
		if (open != -1 && close > open) {
			String header = line.substr(open + 1, close - open - 1).strip_edges();
			header = header.replace("var ", "");
			const int in_pos = header.find(" in ");
			if (in_pos != -1) {
				String var_part = header.substr(0, in_pos).strip_edges();
				const Vector<String> bits = var_part.split(" ", false);
				const String var_name = bits[bits.size() - 1];
				const String iterable = _convert_expression(header.substr(in_pos + 4));
				r_out.push_back(_tabs(p_indent) + vformat("for %s in %s:", var_name, iterable));
				const String tail = line.substr(close + 1).strip_edges().trim_prefix("{").trim_suffix("}").strip_edges();
				if (!tail.is_empty()) {
					(void)_convert_statement(tail, p_indent + 1, r_out, p_in_method);
				}
				return String();
			}
		}
		r_out.push_back(_tabs(p_indent) + "# TODO: convert foreach: " + line);
		return String();
	}
	if (line.begins_with("switch ")) {
		const int open = line.find("(");
		const int close = open != -1 ? _find_matching_paren(line, open) : -1;
		String value = (open != -1 && close != -1) ? line.substr(open + 1, close - open - 1) : "value";
		r_out.push_back(_tabs(p_indent) + "match " + _convert_expression(value) + ":");
		return String();
	}
	if (line.begins_with("case ")) {
		// `case X: return value;` keeps the body on the same line; GDScript
		// match arms need the body on the next indented line.
		// Find the case-label colon outside parentheses/brackets/strings.
		int colon = -1;
		int depth = 0;
		bool in_str = false;
		for (int i = 5; i < line.length(); i++) {
			const char32_t c = line[i];
			if (in_str) {
				if (c == '\\' && i + 1 < line.length()) {
					i++;
				} else if (c == '"') {
					in_str = false;
				}
				continue;
			}
			if (c == '"') {
				in_str = true;
			} else if (c == '(' || c == '[' || c == '{') {
				depth++;
			} else if (c == ')' || c == ']' || c == '}') {
				if (depth > 0) {
					depth--;
				}
			} else if (c == ':' && depth == 0) {
				colon = i;
				break;
			}
		}
		if (colon == -1) {
			r_out.push_back(_tabs(p_indent) + "# TODO: convert case: " + line);
			return String();
		}
		const String value = line.substr(5, colon - 5).strip_edges();
		r_out.push_back(_tabs(p_indent) + _convert_expression(value) + ":");
		String tail = line.substr(colon + 1).strip_edges();
		// `break;` ends a C# switch arm; GDScript match arms end implicitly.
		while (tail == "break" || tail.ends_with("break;") || tail.ends_with(" break")) {
			if (tail == "break") {
				tail = String();
			} else if (tail.ends_with("break;")) {
				tail = tail.substr(0, tail.length() - 6).strip_edges();
			} else {
				tail = tail.substr(0, tail.length() - 5).strip_edges();
			}
		}
		if (!tail.is_empty()) {
			const Array tail_parts = _split_top_level(tail, ';');
			for (int p = 0; p < tail_parts.size(); p++) {
				const String part = String(tail_parts[p]).strip_edges();
				if (!part.is_empty()) {
					(void)_convert_statement(part + ";", p_indent + 1, r_out, p_in_method);
				}
			}
		}
		return String();
	}
	if (line.begins_with("default:")) {
		r_out.push_back(_tabs(p_indent) + "_:");
		const String tail = line.substr(8).strip_edges();
		if (!tail.is_empty()) {
			(void)_convert_statement(tail, p_indent + 1, r_out, p_in_method);
		}
		return String();
	}
	if (line.begins_with("try") || line.begins_with("catch") || line.begins_with("finally")) {
		// GDScript has no exceptions, so the blocks are kept for review but
		// cannot be reproduced faithfully. Wrapping them keeps the body
		// indented under a real block instead of leaving invalid indentation.
		if (line.begins_with("catch") && line.contains("(")) {
			const int open = line.find("(");
			const int close = line.find(")", open + 1);
			if (close > open) {
				const String declaration = line.substr(open + 1, close - open - 1).strip_edges();
				const Vector<String> bits = declaration.split(" ", false);
				if (!bits.is_empty()) {
					r_out.push_back(_tabs(p_indent) + "var " + bits[bits.size() - 1].strip_edges() + " = null # " + line);
				}
			}
			r_out.push_back(_tabs(p_indent) + "if false: # catch blocks cannot run without exceptions");
		} else {
			r_out.push_back(_tabs(p_indent) + "if " + (line.begins_with("catch") ? "false" : "true") + ": # " + line);
		}
		return String();
	}
	if (line.begins_with("return")) {
		const String value = line.substr(6).strip_edges().trim_suffix(";");
		if (value.is_empty()) {
			r_out.push_back(_tabs(p_indent) + "return");
		} else {
			r_out.push_back(_tabs(p_indent) + "return " + _convert_expression(value));
		}
		return String();
	}
	if (line == "break;" || line == "continue;") {
		r_out.push_back(_tabs(p_indent) + line.trim_suffix(";"));
		return String();
	}
	if (line.begins_with("yield break")) {
		r_out.push_back(_tabs(p_indent) + "return");
		return String();
	}
	// Coroutines: `StartCoroutine(name)` / `StartCoroutine(name, args)` and
	// `yield return StartCoroutine(...)`. String-named coroutines need a
	// helper because the method name is only known at runtime.
	{
		int start = -1;
		int search = 0;
		while ((search = line.find("StartCoroutine", search)) != -1) {
			if (search == 0 || !_is_identifier_char(line[search - 1])) {
				start = search;
				break;
			}
			search += String("StartCoroutine").length();
		}
		if (start != -1) {
			const String prefix = line.substr(0, start).strip_edges();
			if (prefix.is_empty() || prefix == "yield return" || prefix == "yield" || prefix == "return") {
				int open = start + String("StartCoroutine").length();
				while (open < line.length() && (line[open] == ' ' || line[open] == '\t')) {
					open++;
				}
				if (open < line.length() && line[open] == '(') {
					const int close = _find_matching_paren(line, open);
					if (close != -1) {
						const String args = line.substr(open + 1, close - open - 1).strip_edges();
						r_out.push_back(_tabs(p_indent) + _start_coroutine_expression(args));
						return String();
					}
				}
			}
		}
	}
	// Unity coroutine waits. `WaitForSeconds`/`WaitForSecondsRealtime` map to a
	// timer; end-of-frame/fixed-update map to the matching tree signal.
	if (line.begins_with("yield return ")) {
		const String waited = line.substr(String("yield return ").length()).strip_edges().trim_suffix(";");
		if (waited.begins_with("new WaitForSeconds") || waited.begins_with("new WaitForSecondsRealtime")) {
			const int open = waited.find("(");
			const int close = open != -1 ? _find_matching_paren(waited, open) : -1;
			if (open != -1 && close != -1) {
				const String seconds = waited.substr(open + 1, close - open - 1).strip_edges();
				r_out.push_back(_tabs(p_indent) + vformat("await get_tree().create_timer(%s).timeout", _convert_expression(seconds)));
				return String();
			}
		}
		if (waited.begins_with("new WaitForEndOfFrame")) {
			r_out.push_back(_tabs(p_indent) + "await get_tree().process_frame");
			return String();
		}
		if (waited.begins_with("new WaitForFixedUpdate")) {
			r_out.push_back(_tabs(p_indent) + "await get_tree().physics_frame");
			return String();
		}
	}
	if (line.begins_with("yield return null")) {
		r_out.push_back(_tabs(p_indent) + "await get_tree().process_frame");
		return String();
	}
	if (line.begins_with("yield return ")) {
		const String value = line.substr(String("yield return ").length()).strip_edges().trim_suffix(";");
		r_out.push_back(_tabs(p_indent) + "await " + _convert_expression(value));
		return String();
	}
	if (line.begins_with("using ") || line.begins_with("namespace ") || line.begins_with("#region") || line.begins_with("#endregion")) {
		return String();
	}

	// Variable declaration.
	const int semicolon = line.rfind(";");
	String statement = semicolon != -1 ? line.substr(0, semicolon) : line;
	const bool is_const = statement.begins_with("const ");
	if (is_const) {
		statement = statement.substr(6).strip_edges();
	}

	// Unity component creation. `node.AddComponent<T>()` becomes a new node
	// added as a child of `node`, which is the closest Redot equivalent.
	const int add_component = statement.find(".AddComponent<");
	if (add_component != -1) {
		const int assign = _find_top_level(statement, '=');
		const int type_start = add_component + String(".AddComponent<").length();
		const int type_end = statement.find(">", type_start);
		if (assign != -1 && assign < add_component && type_end != -1) {
			const String target = _convert_expression(statement.substr(assign + 1, add_component - assign - 1).strip_edges());
			const String type_name = statement.substr(type_start, type_end - type_start).strip_edges();
			String lhs = statement.substr(0, assign).strip_edges();
			const Vector<String> lhs_bits = lhs.split(" ", false);
			const bool declaration = lhs_bits.size() >= 2;
			const String var_name = declaration ? lhs_bits[lhs_bits.size() - 1] : lhs;
			const String mapped = _map_type(type_name);
			const String ctor = mapped.is_empty() ? "Node3D.new()" : (mapped + ".new()");
			r_out.push_back(_tabs(p_indent) + (declaration ? "var " + var_name : var_name) + " = " + ctor);
			r_out.push_back(_tabs(p_indent) + vformat("%s.add_child(%s)", target, var_name));
			return String();
		}
	}

	// Parenting: `child.transform.SetParent(parent, false)`.
	const int set_parent = statement.find(".transform.SetParent(");
	if (set_parent != -1) {
		const int paren = statement.find("(", set_parent);
		const int close = _find_matching_paren(statement, paren);
		if (paren != -1 && close != -1) {
			const Array args = _split_top_level(statement.substr(paren + 1, close - paren - 1), ',');
			String parent = args.size() > 0 ? _convert_expression(String(args[0]).strip_edges()) : "self";
			if (parent.is_empty() || parent == "null") {
				parent = "self";
			}
			const String child = _convert_expression(statement.substr(0, set_parent).strip_edges());
			r_out.push_back(_tabs(p_indent) + vformat("%s.add_child(%s)", parent, child));
			return String();
		}
	}

	// `Instantiate(prefab, position, rotation)` must keep the spawn transform,
	// so expand it into explicit node setup.
	if (statement.begins_with("Instantiate(") || statement.begins_with("Instantiate (")) {
		const int paren = statement.find("(");
		const int close = paren != -1 ? _find_matching_paren(statement, paren) : -1;
		if (paren != -1 && close != -1) {
			const Array args = _split_top_level(statement.substr(paren + 1, close - paren - 1), ',');
			if (args.size() > 0) {
				String spawned = "_spawned";
				int suffix = 2;
				bool used = true;
				while (used) {
					used = false;
					for (const String &existing : r_out) {
						if (existing.contains("var " + spawned + " ")) {
							used = true;
							break;
						}
					}
					if (used) {
						spawned = vformat("_spawned_%d", suffix++);
					}
				}
				r_out.push_back(_tabs(p_indent) + vformat("var %s = %s.instantiate()", spawned, _convert_expression(String(args[0]).strip_edges())));
				if (args.size() > 1) {
					r_out.push_back(_tabs(p_indent) + vformat("%s.position = %s", spawned, _convert_expression(String(args[1]).strip_edges())));
				}
				if (args.size() > 2) {
					r_out.push_back(_tabs(p_indent) + vformat("%s.quaternion = %s", spawned, _convert_expression(String(args[2]).strip_edges())));
				}
				r_out.push_back(_tabs(p_indent) + vformat("add_child(%s)", spawned));
				return String();
			}
		}
	}
	{
		const int parent_equals = _find_top_level(statement, '=');
		if (parent_equals != -1) {
			const String left_text = statement.substr(0, parent_equals).strip_edges();
			const String left_converted = _convert_expression(left_text);
			if (left_converted == "get_parent()" || left_converted.ends_with(".get_parent()")) {
				const String owner = left_converted == "get_parent()" ? "self" : left_converted.substr(0, left_converted.length() - 13);
				const String parent = _convert_expression(statement.substr(parent_equals + 1).strip_edges());
				r_out.push_back(_tabs(p_indent) + vformat("_redot_set_parent(%s, %s)", owner, parent));
				return String();
			}
		}
	}
	if (_convert_multi_declarator_statement(statement, p_indent, is_const, r_out)) {
		return String();
	}
	const int equals = _find_top_level(statement, '=');
	if (equals != -1) {
		String compound_op;
		if (_compound_assignment_op(statement, equals, compound_op)) {
			const String left = statement.substr(0, equals - compound_op.length()).strip_edges();
			const String right = _convert_expression(statement.substr(equals + 1));
			r_out.push_back(_tabs(p_indent) + _convert_expression(left) + " " + compound_op + "= " + right);
			return String();
		}
		// C# chained assignment (`a = b = value`) is not a GDScript expression;
		// emit the inner assignment first, then assign its result outward.
		const int chained = _find_plain_assignment(statement, equals + 1);
		if (chained != -1) {
			const String inner_left = statement.substr(equals + 1, chained - equals - 1).strip_edges();
			const String inner_right = statement.substr(chained + 1).strip_edges();
			(void)_convert_statement(inner_left + " = " + inner_right + ";", p_indent, r_out, p_in_method);
			(void)_convert_statement(statement.substr(0, equals).strip_edges() + " = " + _convert_expression(inner_left) + ";", p_indent, r_out, p_in_method);
			return String();
		}
		const String left = statement.substr(0, equals).strip_edges();
		const String right = _convert_expression(statement.substr(equals + 1));
		// C# array declaration: `Renderer[] renderers = ...`.
		{
			const int bracket = left.find("[");
			const int close = bracket != -1 ? left.find("]", bracket) : -1;
			if (close != -1 && !left.contains("(") && !left.contains(".")) {
				const String inside = left.substr(bracket + 1, close - bracket - 1).replace(",", "").strip_edges();
				if (inside.is_empty()) {
					const String name = left.substr(close + 1).strip_edges();
					if (!name.is_empty() && !name.contains("[")) {
						r_out.push_back(_tabs(p_indent) + vformat("%s%s = %s", is_const ? "const " : "var ", name, right));
						return String();
					}
				}
			}
		}
		const Vector<String> left_bits = left.split(" ", false);
		// `System.Text.StringBuilder sb` and other namespaced type names are
		// declarations even though the type contains a dot.
		const bool namespaced_type = left_bits.size() >= 2 && left_bits[left_bits.size() - 1].find(".") == -1 &&
				left_bits[0].contains(".") && !left.contains("(") && !left.contains("[");
		if ((left_bits.size() >= 2 && !left.contains(".") && !left.contains("(") && !left.contains("[")) || namespaced_type) {
			const String name = left_bits[left_bits.size() - 1];
			String type;
			for (int i = 0; i < left_bits.size() - 1; i++) {
				if (!type.is_empty()) {
					type += " ";
				}
				type += left_bits[i];
			}
			if (is_const) {
				r_out.push_back(_tabs(p_indent) + vformat("const %s = %s", name, right));
			} else if (!type.is_empty() && type != "var") {
				// Type hints are intentionally omitted: C# allows null and
				// mismatched assignments that GDScript's static checks reject.
				r_out.push_back(_tabs(p_indent) + vformat("var %s = %s", name, right));
			} else {
				r_out.push_back(_tabs(p_indent) + vformat("var %s = %s", name, right));
			}
			return String();
		}
		r_out.push_back(_tabs(p_indent) + _convert_expression(statement.substr(0, equals)) + " = " + right);
		return String();
	}

	// A declaration without initializer (`MoveResult reply;`).
	{
		// `Renderer[] renderers;` declares an empty array.
		const int bracket = statement.find("[");
		const int close = bracket != -1 ? statement.find("]", bracket) : -1;
		if (close != -1 && !statement.contains("=") && !statement.contains("(")) {
			const String inside = statement.substr(bracket + 1, close - bracket - 1).replace(",", "").strip_edges();
			const String name = statement.substr(close + 1).strip_edges();
			if (inside.is_empty() && !name.is_empty()) {
				r_out.push_back(_tabs(p_indent) + vformat("var %s = []", name));
				return String();
			}
		}
		const Vector<String> declaration_bits = statement.split(" ", false);
		if (declaration_bits.size() == 2 && !statement.contains(".") && !statement.contains("(") &&
				!statement.contains("[") && !statement.begins_with("return ") && !statement.begins_with("throw ")) {
			const String mapped = _map_type(declaration_bits[0]);
			if (!mapped.is_empty()) {
				r_out.push_back(_tabs(p_indent) + vformat("var %s = %s", declaration_bits[1], _default_value_for_type(mapped)));
			} else {
				r_out.push_back(_tabs(p_indent) + vformat("var %s = null", declaration_bits[1]));
			}
			return String();
		}
	}

	if (statement.ends_with("++")) {
		r_out.push_back(_tabs(p_indent) + statement.substr(0, statement.length() - 2).strip_edges() + " += 1");
		return String();
	}
	if (statement.ends_with("--")) {
		r_out.push_back(_tabs(p_indent) + statement.substr(0, statement.length() - 2).strip_edges() + " -= 1");
		return String();
	}

	r_out.push_back(_tabs(p_indent) + _convert_expression(statement));
	return String();
}

String _convert_loop_increment(const String &p_increment) {
	String incr = p_increment.strip_edges();
	if (incr.ends_with("++")) {
		return incr.substr(0, incr.length() - 2).strip_edges() + " += 1";
	}
	if (incr.ends_with("--")) {
		return incr.substr(0, incr.length() - 2).strip_edges() + " -= 1";
	}
	if (incr.begins_with("++")) {
		return incr.substr(2).strip_edges() + " += 1";
	}
	if (incr.begins_with("--")) {
		return incr.substr(2).strip_edges() + " -= 1";
	}
	return _convert_expression(incr);
}

bool _is_block_header(const String &p_line) {
	static const char *prefixes[] = {
		"if ", "if(", "else", "for ", "for(", "foreach ", "foreach(",
		"while ", "while(", "do", "switch ", "switch(", "try", "catch", "finally"
	};
	for (const char *prefix : prefixes) {
		if (p_line.begins_with(prefix)) {
			return true;
		}
	}
	return false;
}

// Local functions inside a C# method (`TMP_Dropdown MakeDropdown(string name) {`)
// become lambda-valued variables, the only nested callable GDScript supports.
bool _looks_like_local_function(const String &p_line) {
	const String line = p_line.strip_edges();
	if (!line.ends_with("{") && !line.ends_with(")")) {
		return false;
	}
	const int open = line.find("(");
	const int close = line.rfind(")");
	if (open == -1 || close < open) {
		return false;
	}
	const String before = line.substr(0, open).strip_edges();
	if (before.is_empty() || before.contains("=") || before.contains(".") || before.contains("<")) {
		return false;
	}
	const Vector<String> bits = before.split(" ", false);
	if (bits.size() < 2) {
		return false;
	}
	const String type = bits[0];
	if (type == "if" || type == "for" || type == "foreach" || type == "while" || type == "switch") {
		return false;
	}
	if (type == "int" || type == "float" || type == "bool" || type == "string" || type == "void" ||
			type == "double" || type == "long" || type == "var" || (!type.is_empty() && type[0] >= 'A' && type[0] <= 'Z')) {
		return true;
	}
	return false;
}

// Replaces C# object initializers (`new T { A = 1, B = 2 }`, including the
// multi-line form) with a plain constructor call. Redot has no object
// initializer syntax, and dropping the member assignments is far better than
// emitting code that does not parse; the fields keep their default values and
// the conversion report flags the script for review.
String _strip_object_initializers(const String &p_source) {
	String out;
	int i = 0;
	bool in_string = false;
	bool escaped = false;
	while (i < p_source.length()) {
		const char32_t c = p_source[i];
		if (in_string) {
			out += c;
			if (escaped) {
				escaped = false;
			} else if (c == '\\') {
				escaped = true;
			} else if (c == '"') {
				in_string = false;
			}
			i++;
			continue;
		}
		if (c == '"') {
			in_string = true;
			out += c;
			i++;
			continue;
		}
		// C# array initializer without `new`: `Color[] palette = { a, b };`.
		if (c == '=') {
			const bool prev_ok = i == 0 || (p_source[i - 1] != '=' && p_source[i - 1] != '!' && p_source[i - 1] != '<' && p_source[i - 1] != '>');
			int brace = i + 1;
			while (brace < p_source.length() && (p_source[brace] == ' ' || p_source[brace] == '\t' || p_source[brace] == '\n' || p_source[brace] == '\r')) {
				brace++;
			}
			if (prev_ok && brace < p_source.length() && p_source[brace] == '{' &&
					!(brace + 1 < p_source.length() && p_source[brace + 1] == '}')) {
				const int close = _find_matching_brace_string(p_source, brace);
				if (close != -1) {
					const String inner = p_source.substr(brace + 1, close - brace - 1);
					out += "= [" + _strip_object_initializers(inner) + "]";
					i = close + 1;
					continue;
				}
			}
		}
		if (c == 'n' && p_source.substr(i, 4) == "new " && (i == 0 || !_is_identifier_char(p_source[i - 1]))) {
			int j = i + 4;
			int angle = 0;
			int brace = -1;
			bool ok = true;
			while (j < p_source.length()) {
				const char32_t d = p_source[j];
				if (d == '<') {
					angle++;
				} else if (d == '>') {
					if (angle > 0) {
						angle--;
					}
				} else if (angle == 0) {
					if (d == '(') {
						int depth = 1;
						j++;
						while (j < p_source.length() && depth > 0) {
							if (p_source[j] == '(') {
								depth++;
							} else if (p_source[j] == ')') {
								depth--;
							}
							j++;
						}
						continue;
					}
					if (d == '{') {
						brace = j;
						break;
					}
					if (d == ';' || d == '=' || d == '}') {
						ok = false;
						break;
					}
				}
				j++;
			}
			if (ok && brace != -1) {
				int type_end = brace - 1;
				while (type_end > i && (p_source[type_end] == ' ' || p_source[type_end] == '\t' || p_source[type_end] == '\n' || p_source[type_end] == '\r')) {
					type_end--;
				}
				// `new int[] { ... }` / `new[] { ... }` must stay for the
				// array converter, but nested object initializers still need
				// stripping.
				if (p_source[type_end] == ']') {
					int depth = 0;
					int close = brace;
					for (; close < p_source.length(); close++) {
						if (p_source[close] == '{') {
							depth++;
						} else if (p_source[close] == '}') {
							depth--;
							if (depth == 0) {
								break;
							}
						}
					}
					if (close >= p_source.length()) {
						out += c;
						i++;
						continue;
					}
					const String inner = p_source.substr(brace + 1, close - brace - 1);
					out += p_source.substr(i, brace - i + 1) + _strip_object_initializers(inner) + "}";
					i = close + 1;
					continue;
				}
				const int close = _find_matching_brace_string(p_source, brace);
				if (close != -1) {
					const String inner = p_source.substr(brace + 1, close - brace - 1);
					const String raw_type = p_source.substr(i, brace - i);
					const bool collection = raw_type.contains("List<") || raw_type.contains("HashSet<") ||
							raw_type.contains("Queue<") || raw_type.contains("Stack<") ||
							raw_type.contains("IEnumerable<") || raw_type.contains("IList<") ||
							raw_type.contains("Dictionary<") || raw_type.contains("Collection<");
					if (collection) {
						if (raw_type.contains("Dictionary<") || raw_type.contains("IDictionary<")) {
							String dict = "{";
							bool first_entry = true;
							int k = 0;
							while (k < inner.length()) {
								if (inner[k] == '{') {
									const int pair_close = _find_matching_brace_string(inner, k);
									if (pair_close == -1) {
										break;
									}
									const String pair = inner.substr(k + 1, pair_close - k - 1);
									const Array parts = _split_top_level_types(pair, ',');
									if (parts.size() >= 2) {
										if (!first_entry) {
											dict += ", ";
										}
										dict += _strip_object_initializers(String(parts[0]).strip_edges()) + ": " +
												_strip_object_initializers(String(parts[1]).strip_edges());
										first_entry = false;
									}
									k = pair_close + 1;
								} else {
									k++;
								}
							}
							dict += "}";
							out += dict;
						} else {
							out += "[" + _strip_object_initializers(inner) + "]";
						}
					} else {
						String type_name = raw_type.substr(4).strip_edges();
						String ctor_args;
						const int paren = type_name.find("(");
						if (paren != -1) {
							const int paren_end = _find_matching_paren(type_name, paren);
							if (paren_end != -1) {
								ctor_args = type_name.substr(paren + 1, paren_end - paren - 1).strip_edges();
								type_name = type_name.substr(0, paren).strip_edges();
							}
						}
						out += type_name + ".new(" + ctor_args + ")";
					}
					i = close + 1;
					continue;
				}
			}
		}
		out += c;
		i++;
	}
	return out;
}

// A C# control statement may carry its body on the same line
// (`if (x) return;`). `_convert_statement` already expands that body, so the
// line must not be remembered as a header still waiting for one.
bool _header_body_is_inline(const String &p_line) {
	String line = p_line.strip_edges();
	if (!_is_block_header(line)) {
		return false;
	}
	if (line.begins_with("else")) {
		const String tail = line.substr(4).strip_edges();
		// `else if (...)` is an `if` header; its body follows the same rules.
		if (tail.begins_with("if") && (tail.length() == 2 || tail[2] == ' ' || tail[2] == '(')) {
			line = tail;
		} else {
			return !tail.is_empty() && !tail.begins_with("{");
		}
	}
	const int open = line.find("(");
	if (open == -1) {
		return false;
	}
	const int close = _find_matching_paren(line, open);
	if (close == -1) {
		return false;
	}
	const String tail = line.substr(close + 1).strip_edges();
	if (tail.is_empty() || tail == ";") {
		return false;
	}
	if (tail.begins_with("{")) {
		// `if (x) { a(); }` was already expanded by _convert_statement.
		return tail.ends_with("}");
	}
	return true;
}

// Many C# code bases put the opening brace on its own line. That is still a
// normal braced block, not an unbraced single-statement body.
bool _next_code_line_opens_brace(const Vector<String> &p_lines, int p_index) {
	for (int i = p_index + 1; i < p_lines.size(); i++) {
		const String line = p_lines[i].strip_edges();
		if (line.is_empty() || line.begins_with("//") || line.begins_with("/*")) {
			continue;
		}
		return line.begins_with("{");
	}
	return false;
}

// C# lets a single statement span several lines. A continuation line either
// starts with an operator/member access or follows a line that ends with one.
bool _line_continues_statement(const String &p_line, const String &p_next) {
	const String line = p_line.strip_edges();
	const String next = p_next.strip_edges();
	if (line.is_empty() || next.is_empty() || next.begins_with("//") || next.begins_with("/*")) {
		return false;
	}
	// A finished statement, a block or a `case` label never continues.
	const char32_t last = line[line.length() - 1];
	if (last == ';' || last == '{' || last == '}' || last == ':') {
		return false;
	}
	static const char *const leading[] = { "?", ":", ".", "&&", "||", "=>", "+", "-", "*", "/", "%", "==", "!=", "=", ",", "&", "|" };
	for (const char *prefix : leading) {
		if (next.begins_with(prefix)) {
			return true;
		}
	}
	static const char *const trailing[] = { "?", "&&", "||", "=>", "+", "-", "*", "/", "%", "=", ",", "==", "!=", "&", "|" };
	for (const char *suffix : trailing) {
		if (line.ends_with(suffix)) {
			return true;
		}
	}
	return false;
}

String _convert_body(const String &p_body, int p_base_indent) {
	Vector<String> out;
	const Vector<String> lines = p_body.replace("\r\n", "\n").split("\n");
	int indent = p_base_indent;
	bool pending_switch = false;
	// A switch block pushes a match frame. C# switch bodies share the
	// indentation of their `case` labels, while GDScript match bodies need one
	// extra level, so the label indent is tracked separately. Switches nest.
	struct MatchFrame {
		int label_indent = 0;
		bool has_case = false;
	};
	Vector<MatchFrame> match_stack;
	// Every `{` records the indent to restore at its `}`. The indent is not
	// always `previous + 1`: a match arm body sits one level deeper than the
	// labels that precede it.
	struct BlockFrame {
		int indent = 0;
		bool match = false;
		bool flush_unbraced = false;
	};
	Vector<BlockFrame> block_stack;
	// Block header whose `{` starts on the following line.
	int pending_block_indent = -1;
	bool pending_block_closes_unbraced = false;
	// C# allows a control statement without braces to be followed by exactly
	// one statement. GDScript needs that statement indented, so remember the
	// indents of headers that are still waiting for their body.
	Vector<int> unbraced_headers;
	int last_statement_indent = -1;
	// C# `for` loops become `while` loops when they are not a simple range;
	// remember the increment so it can be appended at the end of the body.
	struct LoopFixup {
		int body_indent = 0;
		String increment;
		bool unbraced = false;
	};
	Vector<LoopFixup> loop_fixups;
	auto flush_unbraced_loops = [&]() {
		while (!loop_fixups.is_empty() && loop_fixups[loop_fixups.size() - 1].unbraced) {
			const LoopFixup fixup = loop_fixups[loop_fixups.size() - 1];
			loop_fixups.remove_at(loop_fixups.size() - 1);
			if (!fixup.increment.is_empty()) {
				out.push_back(_tabs(fixup.body_indent) + fixup.increment);
			}
		}
	};

	for (int i = 0; i < lines.size(); i++) {
		String line = lines[i].strip_edges();
		if (line.is_empty()) {
			out.push_back(String());
			continue;
		}
		if (line.begins_with("//")) {
			out.push_back(_tabs(indent) + "#" + line.substr(2));
			continue;
		}
		if (line.begins_with("/*")) {
			while (i < lines.size() && !lines[i].contains("*/")) {
				i++;
			}
			continue;
		}
		line = _strip_inline_comment(line);
		if (line.is_empty()) {
			continue;
		}
		// A block opened on its own line satisfies the pending unbraced
		// header instead of becoming that header's body statement.
		if (line.begins_with("{")) {
			const int brace_indent = pending_block_indent >= 0 ? pending_block_indent : indent;
			pending_block_indent = -1;
			BlockFrame frame;
			frame.indent = indent;
			frame.match = pending_switch;
			frame.flush_unbraced = pending_block_closes_unbraced;
			pending_block_closes_unbraced = false;
			block_stack.push_back(frame);
			indent = brace_indent + 1;
			if (pending_switch) {
				MatchFrame match;
				match.label_indent = indent;
				match_stack.push_back(match);
				pending_switch = false;
			}
			unbraced_headers.clear();
			last_statement_indent = -1;
			line = line.substr(1).strip_edges();
			if (line.is_empty()) {
				continue;
			}
		}
		if (line.begins_with("}")) {
			while (!loop_fixups.is_empty() && !loop_fixups[loop_fixups.size() - 1].unbraced && loop_fixups[loop_fixups.size() - 1].body_indent == indent) {
				const LoopFixup fixup = loop_fixups[loop_fixups.size() - 1];
				if (!fixup.increment.is_empty()) {
					out.push_back(_tabs(indent) + fixup.increment);
				}
				loop_fixups.remove_at(loop_fixups.size() - 1);
			}
			bool flush_after_close = false;
			if (!block_stack.is_empty()) {
				const BlockFrame frame = block_stack[block_stack.size() - 1];
				block_stack.remove_at(block_stack.size() - 1);
				indent = frame.indent;
				flush_after_close = frame.flush_unbraced;
				if (frame.match && !match_stack.is_empty()) {
					match_stack.remove_at(match_stack.size() - 1);
				}
			} else {
				indent = MAX(0, indent - 1);
			}
			if (flush_after_close) {
				flush_unbraced_loops();
			}
			unbraced_headers.clear();
			last_statement_indent = -1;
			line = line.substr(1).strip_edges();
			if (line.is_empty()) {
				continue;
			}
		}

		const bool is_case = line.begins_with("case ") || line.begins_with("default:");
		if (!match_stack.is_empty() && is_case) {
			match_stack.write[match_stack.size() - 1].has_case = true;
		}
		const bool is_else = line.begins_with("else");
		// C# switch bodies are indented like their `case` labels; GDScript
		// match bodies need one extra level.
		int stmt_indent = indent;
		if (!unbraced_headers.is_empty()) {
			stmt_indent = unbraced_headers[unbraced_headers.size() - 1];
		}
		if (is_else) {
			if (!unbraced_headers.is_empty()) {
				// `else` belongs to the innermost unbraced `if`, not to its body.
				stmt_indent = unbraced_headers[unbraced_headers.size() - 1] - 1;
				unbraced_headers.remove_at(unbraced_headers.size() - 1);
			} else if (last_statement_indent > indent) {
				// Dangling `else` of a nested unbraced `if`: align it with the
				// header, which sits one level above the body statement.
				stmt_indent = MAX(indent, last_statement_indent - 1);
			} else if (!match_stack.is_empty() && match_stack[match_stack.size() - 1].has_case) {
				stmt_indent = indent + 1;
			}
		} else if (unbraced_headers.is_empty() && !match_stack.is_empty() && match_stack[match_stack.size() - 1].has_case && !is_case) {
			stmt_indent = indent + 1;
		}

		if (!match_stack.is_empty() && line == "break;" && indent == match_stack[match_stack.size() - 1].label_indent) {
			continue;
		}

		if (_looks_like_local_function(line)) {
			const int open = line.find("(");
			const int close = line.rfind(")");
			const String before = line.substr(0, open).strip_edges();
			const Vector<String> bits = before.split(" ", false);
			const String name = bits[bits.size() - 1];
			String params;
			const Array param_list = _split_top_level_types(line.substr(open + 1, close - open - 1), ',');
			for (int p = 0; p < param_list.size(); p++) {
				String converted = _convert_parameter(param_list[p]);
				if (converted.is_empty()) {
					continue;
				}
				if (converted == "_") {
					converted = "_unused";
				}
				if (!params.is_empty()) {
					params += ", ";
				}
				params += converted;
			}
			out.push_back(_tabs(stmt_indent) + vformat("var %s = func(%s):", name, params));
			unbraced_headers.clear();
			last_statement_indent = -1;
			if (line.ends_with("{")) {
				indent++;
			}
			continue;
		}

		// Single-line `try { ... } catch {}` has no GDScript equivalent; keep
		// the try body statements and drop the exception wrapper.
		if (line.begins_with("try") && line.contains("{")) {
			const int open = line.find("{");
			const int close = _find_matching_brace_string(line, open);
			if (close != -1) {
				const String inner = line.substr(open + 1, close - open - 1);
				const Array parts = _split_top_level(inner, ';');
				for (int p = 0; p < parts.size(); p++) {
					const String part = String(parts[p]).strip_edges();
					if (!part.is_empty()) {
						(void)_convert_statement(part + ";", stmt_indent, out, true);
					}
				}
				unbraced_headers.clear();
				last_statement_indent = stmt_indent;
				continue;
			}
		}
		// A line such as `if (x) { a(); b(); }` opens and closes its block on
		// the same line. `_convert_statement` already expands the body, so the
		// trailing `}` must not dedent the surrounding code.
		const bool inline_block = line.find("{") != -1 && line.count("{") == line.count("}");
		while (line.ends_with("}")) {
			line = line.substr(0, line.length() - 1).strip_edges();
			if (!line.is_empty()) {
				(void)_convert_statement(line, stmt_indent, out, true);
			}
			if (!inline_block) {
				if (!block_stack.is_empty()) {
					const BlockFrame frame = block_stack[block_stack.size() - 1];
					block_stack.remove_at(block_stack.size() - 1);
					indent = frame.indent;
					if (frame.match && !match_stack.is_empty()) {
						match_stack.remove_at(match_stack.size() - 1);
					}
				} else {
					indent = MAX(0, indent - 1);
				}
			}
			line = String();
			break;
		}
		if (line.is_empty()) {
			continue;
		}
		// A multi-line array initializer (`new[] { ... }`) ends its first line
		// with `{`; gather it before treating that brace as a block opener.
		if (line.contains("new[") || line.contains("new []")) {
			while (i + 1 < lines.size() && (line.count("{") > line.count("}") || line.count("[") > line.count("]"))) {
				i++;
				line += " " + _strip_inline_comment(lines[i].strip_edges());
			}
		}
		// Join continuation lines until the statement is complete. C# wraps
		// long expressions freely, so this must cover both unbalanced calls and
		// operator-led or operator-terminated lines (`? ... : ...`, `&&`, `+`).
		while (i + 1 < lines.size() && (line.count("(") > line.count(")") || line.count("[") > line.count("]") || line.ends_with("new[]") || (line.count("{") > line.count("}") && (line.contains("new[") || line.contains("new []"))) || _line_continues_statement(line, lines[i + 1]))) {
			i++;
			line += " " + _strip_inline_comment(lines[i].strip_edges());
		}
		// A block header may only reach its `{` on a continuation line
		// (`if (a ||` / `b) {`), so the brace check has to run after joining.
		if (line.ends_with("{")) {
			(void)_convert_statement(line, stmt_indent, out, true);
			if (line.begins_with("for ")) {
				const int open = line.find("(");
				const int close = open != -1 ? _find_matching_paren(line, open) : -1;
				if (open != -1 && close > open) {
					const Array parts = _split_top_level(line.substr(open + 1, close - open - 1), ';');
					if (parts.size() == 3) {
						const String last_line = out.is_empty() ? String() : out[out.size() - 1].strip_edges();
						if (last_line.begins_with("while ") && last_line.ends_with(":")) {
							LoopFixup fixup;
							fixup.body_indent = stmt_indent + 1;
							fixup.increment = _convert_loop_increment(String(parts[2]).strip_edges());
							loop_fixups.push_back(fixup);
						}
					}
				}
			}
			unbraced_headers.clear();
			last_statement_indent = -1;
			BlockFrame frame;
			frame.indent = indent;
			frame.match = line.begins_with("switch");
			block_stack.push_back(frame);
			indent = stmt_indent + 1;
			if (frame.match) {
				MatchFrame match;
				match.label_indent = indent;
				match_stack.push_back(match);
			}
			continue;
		}
		// Several C# statements on one line (`a(); b();`) need separate
		// GDScript lines.
		if (!is_case && !_is_block_header(line) && line.count(";") > 1) {
			const Array parts = _split_top_level(line, ';');
			for (int p = 0; p < parts.size(); p++) {
				const String part = String(parts[p]).strip_edges();
				if (!part.is_empty()) {
					(void)_convert_statement(part + ";", stmt_indent, out, true);
				}
			}
			unbraced_headers.clear();
			last_statement_indent = stmt_indent;
			continue;
		}
		if (line == "continue;" && !loop_fixups.is_empty() && !loop_fixups[loop_fixups.size() - 1].increment.is_empty()) {
			// A converted `for` is a `while`; run its increment before
			// continuing so iteration behaves like the original.
			const LoopFixup fixup = loop_fixups[loop_fixups.size() - 1];
			out.push_back(_tabs(stmt_indent) + fixup.increment);
			out.push_back(_tabs(stmt_indent) + "continue");
			if (fixup.unbraced) {
				loop_fixups.remove_at(loop_fixups.size() - 1);
				unbraced_headers.clear();
				last_statement_indent = stmt_indent;
			}
			continue;
		}
		(void)_convert_statement(line, stmt_indent, out, true);
		if (line.begins_with("for ")) {
			const int open = line.find("(");
			const int close = open != -1 ? _find_matching_paren(line, open) : -1;
			if (open != -1 && close > open) {
				const Array parts = _split_top_level(line.substr(open + 1, close - open - 1), ';');
				if (parts.size() == 3) {
					const String last_line = out.is_empty() ? String() : out[out.size() - 1].strip_edges();
					if (last_line.begins_with("while ") && last_line.ends_with(":")) {
						LoopFixup fixup;
						fixup.body_indent = stmt_indent + 1;
						fixup.increment = _convert_loop_increment(String(parts[2]).strip_edges());
						fixup.unbraced = !_next_code_line_opens_brace(lines, i);
						loop_fixups.push_back(fixup);
					}
				}
			}
		}
		if (is_case) {
			continue;
		}
		if (_is_block_header(line) && !_header_body_is_inline(line) && !_next_code_line_opens_brace(lines, i)) {
			unbraced_headers.push_back(stmt_indent + 1);
			last_statement_indent = -1;
			if (line.begins_with("switch")) {
				pending_switch = true;
			}
		} else {
			const bool opens_block = _is_block_header(line) && _next_code_line_opens_brace(lines, i);
			const bool had_outer_unbraced = !unbraced_headers.is_empty();
			if (!opens_block) {
				flush_unbraced_loops();
			}
			unbraced_headers.clear();
			last_statement_indent = stmt_indent;
			if (opens_block) {
				pending_block_indent = stmt_indent;
				pending_block_closes_unbraced = had_outer_unbraced;
			}
			if (_is_block_header(line) && line.begins_with("switch")) {
				pending_switch = true;
			}
		}
	}

	// Drop a trailing blank line.
	while (!out.is_empty() && out[out.size() - 1].strip_edges().is_empty()) {
		out.remove_at(out.size() - 1);
	}

	String result;
	for (int i = 0; i < out.size(); i++) {
		if (i > 0) {
			result += "\n";
		}
		result += out[i];
	}
	return result;
}

struct UnityParsedMethod {
	String name;
	String return_type;
	String params;
	String body;
	String emitted_name;
	bool is_constructor = false;
	bool is_expression = false;
};

struct UnityOverloadSignature {
	String emitted_name;
	int min_args = 0;
	int max_args = 0;
};

// GDScript has no method overloading. Calls to an overload other than the
// first must use the suffixed name emitted for it, so rewrite the C# body
// before conversion based on the call's argument count.
String _rewrite_overloaded_calls(const String &p_code, const String &p_class_name, const HashMap<String, Vector<UnityOverloadSignature>> &p_overloads) {
	if (p_overloads.is_empty()) {
		return p_code;
	}
	String out;
	const int length = p_code.length();
	int i = 0;
	while (i < length) {
		const char32_t c = p_code[i];
		if (c == '"' || c == '\'') {
			const char32_t quote = c;
			out += c;
			i++;
			while (i < length) {
				const char32_t ch = p_code[i];
				out += ch;
				i++;
				if (ch == '\\' && i < length) {
					out += p_code[i];
					i++;
					continue;
				}
				if (ch == quote) {
					break;
				}
			}
			continue;
		}
		if (c == '/' && i + 1 < length && p_code[i + 1] == '/') {
			const int end = p_code.find("\n", i);
			if (end == -1) {
				out += p_code.substr(i);
				break;
			}
			out += p_code.substr(i, end - i + 1);
			i = end + 1;
			continue;
		}
		if (c == '/' && i + 1 < length && p_code[i + 1] == '*') {
			const int end = p_code.find("*/", i + 2);
			if (end == -1) {
				out += p_code.substr(i);
				break;
			}
			out += p_code.substr(i, end + 2 - i);
			i = end + 2;
			continue;
		}
		if (_is_identifier_start(c)) {
			const int start = i;
			while (i < length && _is_identifier_char(p_code[i])) {
				i++;
			}
			const String ident = p_code.substr(start, i - start);
			bool rewritten = false;
			if (p_overloads.has(ident)) {
				int open = i;
				while (open < length && (p_code[open] == ' ' || p_code[open] == '\t' || p_code[open] == '\n' || p_code[open] == '\r')) {
					open++;
				}
				if (open < length && p_code[open] == '(') {
					int k = start - 1;
					while (k >= 0 && (p_code[k] == ' ' || p_code[k] == '\t' || p_code[k] == '\n' || p_code[k] == '\r')) {
						k--;
					}
					bool self_call = false;
					if (k >= 0 && p_code[k] == '.') {
						int r_end = k - 1;
						while (r_end >= 0 && (p_code[r_end] == ' ' || p_code[r_end] == '\t')) {
							r_end--;
						}
						int r_start = r_end;
						while (r_start >= 0 && _is_identifier_char(p_code[r_start])) {
							r_start--;
						}
						const String receiver = p_code.substr(r_start + 1, r_end - r_start);
						if (receiver == "this" || (!p_class_name.is_empty() && receiver == p_class_name)) {
							self_call = true;
						}
					} else if (k < 0 || !(_is_identifier_char(p_code[k]) || p_code[k] == ')' || p_code[k] == ']')) {
						self_call = true;
					}
					if (self_call) {
						const int close = _find_matching_paren(p_code, open);
						if (close != -1) {
							const String arg_text = p_code.substr(open + 1, close - open - 1).strip_edges();
							const int arity = arg_text.is_empty() ? 0 : _split_top_level_types(arg_text, ',').size();
							const Vector<UnityOverloadSignature> *sigs = p_overloads.getptr(ident);
							if (sigs != nullptr) {
								for (int s = 0; s < sigs->size(); s++) {
									if (arity >= (*sigs)[s].min_args && arity <= (*sigs)[s].max_args) {
										out += (*sigs)[s].emitted_name;
										rewritten = true;
										break;
									}
								}
							}
						}
					}
				}
			}
			if (!rewritten) {
				out += ident;
			}
			continue;
		}
		out += c;
		i++;
	}
	return out;
}

Vector<UnityParsedMethod> _extract_methods(const String &p_class_body, const String &p_class_name, Vector<String> &r_fields) {
	Vector<UnityParsedMethod> methods;
	const Vector<String> lines = p_class_body.replace("\r\n", "\n").split("\n");
	int depth = 0;
	int i = 0;

	while (i < lines.size()) {
		String raw = _strip_inline_comment(lines[i]);
		String line = _strip_attributes(raw.strip_edges());

		if (line.is_empty() || line.begins_with("//")) {
			i++;
			continue;
		}
		if (line.begins_with("#")) {
			i++;
			continue;
		}

		const int open_braces = line.count("{");
		const int close_braces = line.count("}");

		// Auto-properties (`public int CellX { get; private set; }`) become
		// plain fields; GDScript has no property syntax to mirror them.
		if (depth == 0 && !line.contains("(") && line.contains("{") && (line.contains(" get") || line.contains("get;"))) {
			const int brace = line.find("{");
			if (brace != -1) {
				r_fields.push_back(line.substr(0, brace).strip_edges());
			}
			i++;
			continue;
		}

		// Fields collapsed onto one line (`public string note = "a" +` /
		// `"b";`) must be gathered before classifying the line; otherwise the
		// trailing fragment is mistaken for a declaration.
		if (depth == 0 && !line.contains("{") && !line.ends_with(";") && !line.ends_with(")") &&
				!line.ends_with(",") && !line.begins_with("if ") && !line.begins_with("for ") &&
				!line.begins_with("foreach ") && !line.begins_with("while ") && !line.begins_with("switch ") &&
				!line.begins_with("else") && !line.begins_with("return ") && !line.begins_with("//")) {
			const int first_paren = line.find("(");
			const int top_equals = _find_top_level(line, '=');
			if (top_equals != -1 && (first_paren == -1 || top_equals < first_paren)) {
				String gathered = raw;
				int j = i;
				while (!gathered.strip_edges().ends_with(";") && j + 1 < lines.size()) {
					j++;
					gathered += "\n" + _strip_inline_comment(lines[j]);
				}
				if (gathered.strip_edges().ends_with(";")) {
					r_fields.push_back(gathered.strip_edges());
					i = j + 1;
					continue;
				}
			}
		}

		// Fields can have initializers that call constructors or helpers
		// (`readonly List<Vector3> path = new List<Vector3>();`), so only treat
		// a parenthesis as a method signature when it appears before any
		// top-level initializer.
		if (depth == 0 && !line.contains("{") && line.ends_with(";")) {
			const int first_paren = line.find("(");
			const int top_equals = _find_top_level(line, '=');
			const bool is_field = first_paren == -1 || (top_equals != -1 && top_equals < first_paren);
			if (is_field) {
				r_fields.push_back(raw.strip_edges());
				i++;
				continue;
			}
		}

		if (depth == 0 && line.contains("(") && !line.begins_with("if ") && !line.begins_with("for ") &&
				!line.begins_with("while ") && !line.begins_with("switch ") && !line.begins_with("using ") &&
				!line.begins_with("return ")) {
			// Gather the full signature, including multi-line parameter lists.
			String signature = line;
			int j = i;
			while (signature.count("(") > signature.count(")") && j + 1 < lines.size()) {
				j++;
				signature += " " + _strip_inline_comment(lines[j].strip_edges());
			}
			const int open = signature.find("(");
			const int close = open != -1 ? _find_matching_paren(signature, open) : -1;
			if (open != -1 && close != -1) {
				const String before = _remove_modifiers(signature.substr(0, open).strip_edges());
				const String after = signature.substr(close + 1).strip_edges();
				const int expression_arrow = after.find("=>");
				const bool has_body = after.contains("{") || (j + 1 < lines.size() && lines[j + 1].strip_edges().begins_with("{"));
				if (has_body || expression_arrow != -1) {
					const Vector<String> before_bits = before.split(" ", false);
					if (!before_bits.is_empty()) {
						UnityParsedMethod method;
						method.name = before_bits[before_bits.size() - 1].strip_edges();
						const int generic_name = method.name.find("<");
						if (generic_name != -1) {
							method.name = method.name.substr(0, generic_name).strip_edges();
						}
						if (before_bits.size() >= 2) {
							String ret;
							for (int b = 0; b < before_bits.size() - 1; b++) {
								if (!ret.is_empty()) {
									ret += " ";
								}
								ret += before_bits[b];
							}
							method.return_type = ret;
						} else {
							method.return_type = "void";
						}
						method.params = signature.substr(open + 1, close - open - 1);
						method.is_constructor = (method.name == p_class_name);
						if (!has_body && expression_arrow != -1) {
							method.is_expression = true;
							method.body = after.substr(expression_arrow + 2).strip_edges().trim_suffix(";");
							methods.push_back(method);
							i = j + 1;
							continue;
						}

						// Find the opening brace and matching close brace.
						int body_start = j;
						while (body_start < lines.size() && !lines[body_start].contains("{")) {
							body_start++;
						}
						if (body_start < lines.size()) {
							String remainder;
							for (int k = body_start; k < lines.size(); k++) {
								if (k > body_start) {
									remainder += "\n";
								}
								remainder += lines[k];
							}
							const int brace_open = remainder.find("{");
							int brace_depth = 0;
							int brace_close = -1;
							for (int c = brace_open; c < remainder.length(); c++) {
								if (remainder[c] == '{') {
									brace_depth++;
								} else if (remainder[c] == '}') {
									brace_depth--;
									if (brace_depth == 0) {
										brace_close = c;
										break;
									}
								}
							}
							if (brace_close != -1) {
								method.body = remainder.substr(brace_open + 1, brace_close - brace_open - 1);
								methods.push_back(method);
								i = body_start + remainder.substr(0, brace_close).count("\n") + 1;
								continue;
							}
						}
					}
				}
			}
		}

		depth += open_braces - close_braces;
		depth = MAX(0, depth);
		i++;
	}

	return methods;
}

String _convert_field(const String &p_field, bool &r_exported) {
	String field = _strip_inline_comment(p_field).trim_suffix(";").strip_edges();
	field = _strip_attributes(field);
	const bool has_serialize = field.contains("SerializeField") || field.begins_with("public ");
	const bool is_const = field.begins_with("const ");
	field = _remove_modifiers(field);

	// Expression-bodied property: `public Camera ViewCamera => cam;`.
	const int arrow = field.find("=>");
	if (arrow != -1) {
		const String arrow_left = field.substr(0, arrow).strip_edges();
		const Vector<String> arrow_bits = arrow_left.split(" ", false);
		if (!arrow_bits.is_empty()) {
			return vformat("var %s = %s", arrow_bits[arrow_bits.size() - 1], _convert_expression(field.substr(arrow + 2)));
		}
	}

	// C# declarations can introduce several names at once, with or without
	// initializers (`int a, b;` / `Vector2 a = new Vector2(1, 1), b = ...`).
	// GDScript needs one variable per statement, so split them and carry the
	// declared type across all the names.
	{
		const Array declarators = _split_top_level_types(field, ',');
		if (declarators.size() > 1) {
			const String first = String(declarators[0]).strip_edges();
			const int first_equals = _find_top_level(first, '=');
			const String first_left = first_equals != -1 ? first.substr(0, first_equals).strip_edges() : first;
			String type;
			String first_name;
			if (_split_type_and_name(first_left, type, first_name)) {
				const String mapped = _map_type(type);
				String out;
				for (int i = 0; i < declarators.size(); i++) {
					const String declarator = String(declarators[i]).strip_edges();
					if (declarator.is_empty()) {
						continue;
					}
					const int eq = _find_top_level(declarator, '=');
					const String decl_left = eq != -1 ? declarator.substr(0, eq).strip_edges() : declarator;
					String decl_value = eq != -1 ? _convert_expression(declarator.substr(eq + 1)) : String();
					String decl_name = first_name;
					if (i > 0) {
						const Vector<String> bits = decl_left.split(" ", false);
						if (bits.is_empty()) {
							continue;
						}
						decl_name = bits[bits.size() - 1];
					}
					if (!out.is_empty()) {
						out += "\n";
					}
					if (is_const) {
						out += vformat("const %s = %s", decl_name, decl_value);
					} else if (mapped.is_empty()) {
						out += vformat("var %s = null", decl_name);
					} else {
						if (decl_value.is_empty()) {
							decl_value = _default_value_for_type(mapped);
						}
						if (has_serialize) {
							out += vformat("@export var %s = %s", decl_name, decl_value);
						} else {
							out += vformat("var %s = %s", decl_name, decl_value);
						}
					}
				}
				if (!out.is_empty()) {
					r_exported = has_serialize && !is_const;
					return out;
				}
			}
		}
	}

	const int equals = _find_top_level(field, '=');
	String left = equals != -1 ? field.substr(0, equals).strip_edges() : field;
	String value = equals != -1 ? _convert_expression(field.substr(equals + 1)) : String();

	String name;
	String type;
	if (!_split_type_and_name(left, type, name)) {
		return String();
	}
	const String mapped = _map_type(type);
	if (value.is_empty()) {
		value = _default_value_for_type(mapped);
	}

	r_exported = has_serialize && !is_const;
	if (is_const) {
		const bool literal = value.is_empty() || value.begins_with("\"") || value.begins_with("'") ||
				value == "true" || value == "false" || value.begins_with("-") ||
				(!value.is_empty() && value[0] >= '0' && value[0] <= '9');
		if (literal) {
			return vformat("const %s = %s", name, value);
		}
		return vformat("var %s = %s", name, value);
	}
	if (mapped.is_empty()) {
		// Custom class/enum fields cannot be typed in GDScript. Drop the
		// initializer as well: it may call a constructor that does not exist.
		return vformat("var %s = null", name);
	}
	if (r_exported) {
		return vformat("@export var %s = %s", name, value);
	}
	return vformat("var %s = %s", name, value);
}

String _lifecycle_name(const String &p_name) {
	if (p_name == "Awake" || p_name == "Start") {
		return "_ready";
	}
	if (p_name == "OnEnable") {
		return "_enter_tree";
	}
	if (p_name == "OnDisable" || p_name == "OnDestroy") {
		return "_exit_tree";
	}
	if (p_name == "Update" || p_name == "LateUpdate") {
		return "_process";
	}
	if (p_name == "FixedUpdate") {
		return "_physics_process";
	}
	if (p_name == "OnCollisionEnter") {
		return "_on_body_entered";
	}
	if (p_name == "OnTriggerEnter") {
		return "_on_area_entered";
	}
	return String();
}

// C# allows numeric literals such as `90f`, `2.5f`, `1d` or `3m`. GDScript
// only understands plain integers and floats, so drop the trailing type
// character and make sure a decimal point is present.
String _normalize_numeric_literals(const String &p_code) {
	String out;
	const int length = p_code.length();
	int i = 0;
	while (i < length) {
		const char32_t c = p_code[i];
		const bool digit = c >= '0' && c <= '9';
		const bool starts_number = digit || (c == '.' && i + 1 < length && p_code[i + 1] >= '0' && p_code[i + 1] <= '9');
		if (!starts_number) {
			out += c;
			i++;
			continue;
		}
		// Don't reinterpret a digit inside an identifier or an existing number
		// (for example the `x1F` part of a hex literal).
		if (i > 0) {
			const char32_t prev = p_code[i - 1];
			if (_is_identifier_char(prev) || prev == '.' || (prev >= '0' && prev <= '9')) {
				out += c;
				i++;
				continue;
			}
		}

		const int start = i;
		bool has_dot = false;
		while (i < length && ((p_code[i] >= '0' && p_code[i] <= '9') || p_code[i] == '.' || p_code[i] == '_')) {
			if (p_code[i] == '.') {
				has_dot = true;
			}
			i++;
		}

		// Exponent part (`1e-3`).
		if (i < length && (p_code[i] == 'e' || p_code[i] == 'E')) {
			const int save = i;
			int j = i + 1;
			if (j < length && (p_code[j] == '+' || p_code[j] == '-')) {
				j++;
			}
			if (j < length && p_code[j] >= '0' && p_code[j] <= '9') {
				while (j < length && p_code[j] >= '0' && p_code[j] <= '9') {
					j++;
				}
				i = j;
			} else {
				i = save;
			}
		}

		if (i < length) {
			const char32_t suffix = p_code[i];
			const bool float_suffix = suffix == 'f' || suffix == 'F' || suffix == 'd' || suffix == 'D';
			const bool decimal_suffix = suffix == 'm' || suffix == 'M';
			const bool suffix_boundary = i + 1 >= length || !_is_identifier_char(p_code[i + 1]);
			if ((float_suffix || decimal_suffix) && suffix_boundary) {
				String number = p_code.substr(start, i - start);
				if (!has_dot && number.is_valid_int()) {
					number += ".0";
				}
				out += number;
				i++;
				continue;
			}
		}

		out += p_code.substr(start, i - start);
	}
	return out;
}

} // namespace

// GDScript reserves words that are ordinary identifiers in C# (`pass`,
// `match`, `self`, ...). Renaming them keeps converted code valid without
// touching string literals or comments.
String _rename_reserved_identifiers(const String &p_source) {
	static const char *const reserved[] = { "pass", "elif", "self", "preload", "match", "when", "breakpoint", "func", "signal", "var" };
	String result;
	bool in_string = false;
	bool in_char = false;
	bool in_line_comment = false;
	bool in_block_comment = false;
	bool escaped = false;
	for (int i = 0; i < p_source.length(); i++) {
		const char32_t c = p_source[i];
		if (in_line_comment) {
			result += c;
			if (c == '\n') {
				in_line_comment = false;
			}
			continue;
		}
		if (in_block_comment) {
			result += c;
			if (c == '*' && i + 1 < p_source.length() && p_source[i + 1] == '/') {
				result += '/';
				i++;
				in_block_comment = false;
			}
			continue;
		}
		if (in_string || in_char) {
			result += c;
			if (escaped) {
				escaped = false;
			} else if (c == '\\') {
				escaped = true;
			} else if ((in_string && c == '"') || (in_char && c == '\'')) {
				in_string = false;
				in_char = false;
			}
			continue;
		}
		if (c == '/' && i + 1 < p_source.length() && p_source[i + 1] == '/') {
			in_line_comment = true;
			result += c;
			continue;
		}
		if (c == '/' && i + 1 < p_source.length() && p_source[i + 1] == '*') {
			in_block_comment = true;
			result += c;
			continue;
		}
		if (c == '"') {
			in_string = true;
			result += c;
			continue;
		}
		if (c == '\'') {
			in_char = true;
			result += c;
			continue;
		}
		if (_is_identifier_start(c)) {
			int end = i;
			while (end < p_source.length() && _is_identifier_char(p_source[end])) {
				end++;
			}
			const String identifier = p_source.substr(i, end - i);
			bool rename = false;
			for (const char *keyword : reserved) {
				if (identifier == keyword) {
					rename = true;
					break;
				}
			}
			// C# uses `var` both as a type-inference keyword and, in old code,
			// as an ordinary identifier (`float var`). Only rename the
			// identifier form; `var name = ...` must keep working.
			if (rename && identifier == "var") {
				int next = end;
				while (next < p_source.length() && (p_source[next] == ' ' || p_source[next] == '\t')) {
					next++;
				}
				if (next < p_source.length() && (_is_identifier_start(p_source[next]) || (p_source[next] >= '0' && p_source[next] <= '9'))) {
					rename = false;
				}
			}
			result += rename ? identifier + "_" : identifier;
			i = end - 1;
			continue;
		}
		result += c;
	}
	return result;
}

bool _eval_csharp_condition(const String &p_expr) {
	String expr = p_expr.strip_edges();
	// Strip comments.
	const int comment = expr.find("//");
	if (comment != -1) {
		expr = expr.substr(0, comment).strip_edges();
	}
	if (expr.begins_with("(") && expr.ends_with(")")) {
		int depth = 0;
		bool wraps = true;
		for (int i = 0; i < expr.length(); i++) {
			if (expr[i] == '(') {
				depth++;
			} else if (expr[i] == ')') {
				depth--;
				if (depth == 0 && i != expr.length() - 1) {
					wraps = false;
					break;
				}
			}
		}
		if (wraps) {
			return _eval_csharp_condition(expr.substr(1, expr.length() - 2));
		}
	}
	// Split on top-level `||` first, then `&&`.
	int depth = 0;
	for (int i = expr.length() - 2; i >= 0; i--) {
		if (expr[i] == ')') {
			depth++;
		} else if (expr[i] == '(') {
			depth--;
		} else if (depth == 0 && expr.substr(i, 2) == "||") {
			return _eval_csharp_condition(expr.substr(0, i)) || _eval_csharp_condition(expr.substr(i + 2));
		}
	}
	for (int i = expr.length() - 2; i >= 0; i--) {
		if (expr[i] == ')') {
			depth++;
		} else if (expr[i] == '(') {
			depth--;
		} else if (depth == 0 && expr.substr(i, 2) == "&&") {
			return _eval_csharp_condition(expr.substr(0, i)) && _eval_csharp_condition(expr.substr(i + 2));
		}
	}
	if (expr.begins_with("!")) {
		return !_eval_csharp_condition(expr.substr(1));
	}
	if (expr == "true") {
		return true;
	}
	// Unity defines platform/version symbols. Almost all of them guard
	// Editor-only or native-plugin code that cannot run in Redot, so the
	// symbols are treated as undefined and those branches are dropped.
	return false;
}

// Strips C# preprocessor conditionals. Editor-only branches (`UNITY_EDITOR`)
// reference UnityEditor APIs with no runtime equivalent, so they are removed
// while `#else` branches are kept.
String _preprocess_conditionals(const String &p_source) {
	const Vector<String> lines = p_source.split("\n");
	// Each entry is {parent_active, current_branch_active, any_branch_taken}.
	struct Conditional {
		bool parent_active = true;
		bool active = true;
		bool taken = false;
	};
	Vector<Conditional> stack;
	String result;
	for (int i = 0; i < lines.size(); i++) {
		const String trimmed = lines[i].strip_edges();
		bool active = stack.is_empty() ? true : (stack[stack.size() - 1].parent_active && stack[stack.size() - 1].active);
		if (trimmed.begins_with("#if")) {
			Conditional c;
			c.parent_active = active;
			if (trimmed.begins_with("#ifndef")) {
				c.active = active && !_eval_csharp_condition(trimmed.substr(7));
			} else if (trimmed.begins_with("#ifdef")) {
				c.active = active && _eval_csharp_condition(trimmed.substr(6));
			} else {
				c.active = active && _eval_csharp_condition(trimmed.substr(3));
			}
			c.taken = c.active;
			stack.push_back(c);
			if (i > 0) {
				result += "\n";
			}
			continue;
		}
		if (trimmed.begins_with("#elif")) {
			if (!stack.is_empty()) {
				Conditional &c = stack.write[stack.size() - 1];
				const bool condition = c.parent_active && !c.taken && _eval_csharp_condition(trimmed.substr(5));
				c.active = condition;
				c.taken = c.taken || condition;
			}
			if (i > 0) {
				result += "\n";
			}
			continue;
		}
		if (trimmed.begins_with("#else")) {
			if (!stack.is_empty()) {
				Conditional &c = stack.write[stack.size() - 1];
				c.active = c.parent_active && !c.taken;
				c.taken = true;
			}
			if (i > 0) {
				result += "\n";
			}
			continue;
		}
		if (trimmed.begins_with("#endif")) {
			if (!stack.is_empty()) {
				stack.remove_at(stack.size() - 1);
			}
			if (i > 0) {
				result += "\n";
			}
			continue;
		}
		if (i > 0) {
			result += "\n";
		}
		if (active) {
			result += lines[i];
		}
	}
	return result;
}

bool _is_known_gdscript_global(const String &p_name) {
	if (Variant::has_utility_function(p_name)) {
		return true;
	}
	const Variant::Type type = Variant::get_type_by_name(p_name);
	if (type != Variant::VARIANT_MAX && type != Variant::NIL) {
		return true;
	}
	if (ClassDB::class_exists(p_name)) {
		return true;
	}
	// Key, mouse and joypad enums live on @GlobalScope rather than Variant or
	// ClassDB, and the script converter emits them for Unity input constants.
	if (p_name.begins_with("KEY_") || p_name.begins_with("MOUSE_BUTTON_") ||
			p_name.begins_with("JOY_BUTTON_") || p_name.begins_with("JOY_AXIS_") ||
			p_name.begins_with("HORIZONTAL_ALIGNMENT_") || p_name.begins_with("VERTICAL_ALIGNMENT_") ||
			p_name == "OK" || p_name == "FAILED") {
		return true;
	}
	static const char *const globals[] = {
		"PI", "TAU", "INF", "NAN", "Variant", "Godot", "Redot", "Input", "Time",
		"Engine", "OS", "ProjectSettings", "ResourceLoader", "ResourceSaver",
		"DisplayServer", "RenderingServer", "PhysicsServer2D", "PhysicsServer3D",
		"AudioServer", "NavigationServer2D", "NavigationServer3D",
		"TranslationServer", "TextServerManager", "WorkerThreadPool", "Performance",
		"IP", "JSON", "RegEx", "Marshalls", "FileAccess", "DirAccess", "ClassDB",
		"ScriptServer", "Geometry2D", "Geometry3D", "EditorInterface", "SurfaceTool",
		"MeshDataTool", "Logger", "EngineDebugger", "XRServer", "CameraServer",
		"JavaClassWrapper", "JavaScriptBridge", "ResourceUID", "ThemeDB"
	};
	for (const char *global : globals) {
		if (p_name == global) {
			return true;
		}
	}
	return false;
}

// Emits dynamic stand-ins (`var Name = null`) for external Unity/C# symbols
// such as plugin classes and enums. Without them GDScript's parser rejects the
// whole script at the first unknown identifier, so every script that touches a
// Unity-only type would fall back to a stub.
// GDScript does not allow calling a Callable variable directly (`f()`); it must
// be `f.call()`. C# code often stores local functions or lambdas in variables,
// which the converter emits as `var f = func(...)`.
String _fix_lambda_calls(const String &p_code) {
	Vector<String> callables;
	HashSet<String> seen_names;
	HashSet<String> func_names;
	// Collect declared function names so definitions are never rewritten.
	{
		int pos = 0;
		while (true) {
			const int func_pos = p_code.find("func ", pos);
			if (func_pos == -1) {
				break;
			}
			int start = func_pos + 5;
			int end = start;
			while (end < p_code.length() && _is_identifier_char(p_code[end])) {
				end++;
			}
			if (end > start) {
				func_names.insert(p_code.substr(start, end - start));
			}
			pos = end > start ? end : start;
		}
	}
	int pos = 0;
	while (true) {
		const int var_pos = p_code.find("var ", pos);
		if (var_pos == -1) {
			break;
		}
		int name_start = var_pos + 4;
		int name_end = name_start;
		while (name_end < p_code.length() && _is_identifier_char(p_code[name_end])) {
			name_end++;
		}
		const String name = p_code.substr(name_start, name_end - name_start);
		int after = name_end;
		while (after < p_code.length() && p_code[after] == ' ') {
			after++;
		}
		if (after < p_code.length() && p_code[after] == '=') {
			after++;
			while (after < p_code.length() && p_code[after] == ' ') {
				after++;
			}
			if (p_code.substr(after, 4) == "func" && !name.is_empty() && !func_names.has(name)) {
				if (!seen_names.has(name)) {
					seen_names.insert(name);
					callables.push_back(name);
				}
			}
		}
		pos = name_end;
	}
	// Parameters of functions and lambdas can also be Callables (`Action`,
	// `UnityAction`, ...). GDScript requires `.call()` for them.
	pos = 0;
	while (true) {
		const int func_pos = p_code.find("func", pos);
		if (func_pos == -1) {
			break;
		}
		const bool boundary_before = func_pos == 0 || !_is_identifier_char(p_code[func_pos - 1]);
		const bool boundary_after = func_pos + 4 >= p_code.length() || !_is_identifier_char(p_code[func_pos + 4]);
		if (!boundary_before || !boundary_after) {
			pos = func_pos + 4;
			continue;
		}
		int scan = func_pos + 4;
		while (scan < p_code.length() && (p_code[scan] == ' ' || p_code[scan] == '\t')) {
			scan++;
		}
		if (scan < p_code.length() && _is_identifier_start(p_code[scan])) {
			while (scan < p_code.length() && _is_identifier_char(p_code[scan])) {
				scan++;
			}
			while (scan < p_code.length() && (p_code[scan] == ' ' || p_code[scan] == '\t')) {
				scan++;
			}
		}
		if (scan >= p_code.length() || p_code[scan] != '(') {
			pos = func_pos + 4;
			continue;
		}
		const int close = _find_matching_paren(p_code, scan);
		if (close == -1) {
			pos = func_pos + 4;
			continue;
		}
		const Array params = _split_top_level_types(p_code.substr(scan + 1, close - scan - 1), ',');
		for (int p = 0; p < params.size(); p++) {
			String param = String(params[p]).strip_edges();
			const int colon = param.find(":");
			if (colon != -1) {
				param = param.substr(0, colon).strip_edges();
			}
			const int equals = param.find("=");
			if (equals != -1) {
				param = param.substr(0, equals).strip_edges();
			}
			if (param.is_valid_identifier() && !func_names.has(param) && !seen_names.has(param) && param != "_") {
				seen_names.insert(param);
				callables.push_back(param);
			}
		}
		pos = close + 1;
	}
	String code = p_code;
	for (const String &name : callables) {
		int search = 0;
		while (true) {
			const int call_pos = code.find(name + "(", search);
			if (call_pos == -1) {
				break;
			}
			// Skip member calls (`obj.name(`) and definitions.
			if (call_pos > 0 && (_is_identifier_char(code[call_pos - 1]) || code[call_pos - 1] == '.')) {
				search = call_pos + name.length();
				continue;
			}
			code = code.substr(0, call_pos + name.length()) + ".call" + code.substr(call_pos + name.length());
			search = call_pos + name.length() + 5;
		}
	}
	return code;
}

// Converts top-level and nested C# `enum` declarations into GDScript `enum`
// blocks. The converter emits them before fields so member initializers can
// reference enum values.
String _convert_csharp_enums(const String &p_source) {
	String masked = p_source;
	bool in_string = false;
	bool in_single = false;
	bool in_comment = false;
	for (int i = 0; i < p_source.length(); i++) {
		const char32_t c = p_source[i];
		if (in_comment) {
			if (c == '\n') {
				in_comment = false;
				masked[i] = c;
			} else {
				masked[i] = ' ';
			}
			continue;
		}
		if (in_string || in_single) {
			if (c == '\\' && i + 1 < p_source.length()) {
				masked[i] = ' ';
				masked[i + 1] = ' ';
				i++;
				continue;
			}
			if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			masked[i] = ' ';
			continue;
		}
		if (c == '/' && i + 1 < p_source.length() && p_source[i + 1] == '/') {
			in_comment = true;
			masked[i] = ' ';
			masked[i + 1] = ' ';
			i++;
		} else if (c == '"') {
			in_string = true;
			masked[i] = ' ';
		} else if (c == '\'') {
			in_single = true;
			masked[i] = ' ';
		}
	}

	String result;
	int search = 0;
	while (true) {
		const int pos = masked.find("enum ", search);
		if (pos == -1) {
			break;
		}
		if (pos > 0 && _is_identifier_char(masked[pos - 1])) {
			search = pos + 5;
			continue;
		}
		int name_start = pos + 5;
		while (name_start < masked.length() && (masked[name_start] == ' ' || masked[name_start] == '\t')) {
			name_start++;
		}
		int name_end = name_start;
		while (name_end < masked.length() && _is_identifier_char(masked[name_end])) {
			name_end++;
		}
		const String name = masked.substr(name_start, name_end - name_start);
		if (name.is_empty() || !name.is_valid_identifier()) {
			search = pos + 5;
			continue;
		}
		const int brace = masked.find("{", name_end);
		if (brace == -1) {
			break;
		}
		const String between = masked.substr(name_end, brace - name_end).strip_edges();
		if (!between.is_empty() && !between.begins_with(":")) {
			search = brace + 1;
			continue;
		}
		const int close = _find_matching_brace_string(masked, brace);
		if (close == -1) {
			break;
		}
		String inner = p_source.substr(brace + 1, close - brace - 1);
		// Strip comments inside the enum body.
		String cleaned;
		const Vector<String> lines = inner.split("\n");
		for (int line_index = 0; line_index < lines.size(); line_index++) {
			String line = lines[line_index];
			const int line_comment = line.find("//");
			if (line_comment != -1) {
				line = line.substr(0, line_comment);
			}
			if (!cleaned.is_empty()) {
				cleaned += "\n";
			}
			cleaned += line;
		}
		const Array entries = _split_top_level(cleaned, ',');
		String values;
		for (int entry_index = 0; entry_index < entries.size(); entry_index++) {
			String entry = String(entries[entry_index]).strip_edges();
			if (entry.begins_with("[")) {
				const int attribute_close = entry.find("]");
				if (attribute_close != -1) {
					entry = entry.substr(attribute_close + 1).strip_edges();
				}
			}
			if (entry.is_empty()) {
				continue;
			}
			const int equals = entry.find("=");
			const String entry_name = (equals == -1 ? entry : entry.substr(0, equals)).strip_edges();
			if (!entry_name.is_valid_identifier()) {
				continue;
			}
			String value = equals == -1 ? String() : entry.substr(equals + 1).strip_edges();
			static const char *const casts[] = { "(int)", "(uint)", "(long)", "(ulong)", "(short)", "(ushort)", "(byte)", "(sbyte)" };
			for (const char *cast : casts) {
				if (value.begins_with(cast)) {
					value = value.substr(String(cast).length()).strip_edges();
					break;
				}
			}
			if (!values.is_empty()) {
				values += ", ";
			}
			values += entry_name;
			if (!value.is_empty()) {
				values += " = " + value;
			}
		}
		if (!values.is_empty()) {
			result += vformat("enum %s { %s }\n", name, values);
		}
		search = close + 1;
	}
	return result;
}

String _declare_unknown_symbols(const String &p_code) {
	// Mask strings and comments while keeping length and newlines aligned.
	String masked = p_code;
	bool in_string = false;
	bool in_single = false;
	bool in_comment = false;
	for (int i = 0; i < p_code.length(); i++) {
		const char32_t c = p_code[i];
		if (in_comment) {
			if (c == '\n') {
				in_comment = false;
				masked[i] = c;
			} else {
				masked[i] = ' ';
			}
			continue;
		}
		if (in_string || in_single) {
			if (c == '\\' && i + 1 < p_code.length()) {
				masked[i] = ' ';
				masked[i + 1] = ' ';
				i++;
				continue;
			}
			if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			masked[i] = ' ';
			continue;
		}
		if (c == '#') {
			in_comment = true;
			masked[i] = ' ';
		} else if (c == '"') {
			in_string = true;
			masked[i] = ' ';
		} else if (c == '\'') {
			in_single = true;
			masked[i] = ' ';
		} else {
			masked[i] = c;
		}
	}

	struct Token {
		String text;
		int start = 0;
		int end = 0;
	};
	Vector<Token> tokens;
	int i = 0;
	while (i < masked.length()) {
		if (_is_identifier_start(masked[i])) {
			int end = i;
			while (end < masked.length() && _is_identifier_char(masked[end])) {
				end++;
			}
			Token token;
			token.text = masked.substr(i, end - i);
			token.start = i;
			token.end = end;
			tokens.push_back(token);
			i = end;
			continue;
		}
		i++;
	}

	HashSet<String> declared;
	static const char *const declarators[] = {
		"var", "const", "func", "class", "enum", "signal", "for", "class_name"
	};
	for (int t = 0; t < tokens.size(); t++) {
		const String &text = tokens[t].text;
		bool is_declarator = false;
		for (const char *declarator : declarators) {
			if (text == declarator) {
				is_declarator = true;
				break;
			}
		}
		if (is_declarator && t + 1 < tokens.size()) {
			declared.insert(tokens[t + 1].text);
			if (text == "enum") {
				// Enum members are declared inside the following braces.
				const int brace = masked.find("{", tokens[t + 1].end);
				const int close = brace != -1 ? _find_matching_brace_string(masked, brace) : -1;
				if (close != -1) {
					int scan = brace + 1;
					while (scan < close) {
						if (_is_identifier_start(masked[scan])) {
							int end = scan;
							while (end < close && _is_identifier_char(masked[end])) {
								end++;
							}
							declared.insert(masked.substr(scan, end - scan));
							scan = end;
						} else {
							scan++;
						}
					}
				}
			}
		}
		// Parameters of functions and lambdas: identifiers inside the directly
		// following parenthesised list.
		if (text == "func") {
			int scan = tokens[t].end;
			while (scan < masked.length() && (masked[scan] == ' ' || masked[scan] == '\t')) {
				scan++;
			}
			if (scan < masked.length() && _is_identifier_start(masked[scan])) {
				while (scan < masked.length() && _is_identifier_char(masked[scan])) {
					scan++;
				}
				while (scan < masked.length() && (masked[scan] == ' ' || masked[scan] == '\t')) {
					scan++;
				}
			}
			int open = (scan < masked.length() && masked[scan] == '(') ? scan : -1;
			if (open != -1) {
				int depth = 0;
				int close = -1;
				for (int p = open; p < masked.length(); p++) {
					if (masked[p] == '(') {
						depth++;
					} else if (masked[p] == ')') {
						depth--;
						if (depth == 0) {
							close = p;
							break;
						}
					}
				}
				if (close != -1) {
					const Array params = _split_top_level_types(masked.substr(open + 1, close - open - 1), ',');
					for (int p = 0; p < params.size(); p++) {
						String param = String(params[p]).strip_edges();
						const int colon = param.find(":");
						if (colon != -1) {
							param = param.substr(0, colon).strip_edges();
						}
						const int equals = param.find("=");
						if (equals != -1) {
							param = param.substr(0, equals).strip_edges();
						}
						if (param.is_valid_identifier()) {
							declared.insert(param);
						}
					}
				}
			}
		}
	}

	Vector<String> placeholders;
	Vector<String> stub_methods;
	HashSet<String> seen;

	// Native base-class members must not be shadowed by placeholder variables.
	HashSet<String> native_members;
	{
		String base_class = "Node3D";
		int ext_pos = masked.find("extends ");
		if (ext_pos != -1) {
			int start = ext_pos + 8;
			int end = start;
			while (end < masked.length() && _is_identifier_char(masked[end])) {
				end++;
			}
			const String parsed = masked.substr(start, end - start);
			if (!parsed.is_empty()) {
				base_class = parsed;
			}
		}
		String cls = base_class;
		for (int guard = 0; guard < 64 && !cls.is_empty() && ClassDB::class_exists(cls); guard++) {
			List<PropertyInfo> props;
			ClassDB::get_property_list(cls, &props);
			for (const PropertyInfo &prop : props) {
				native_members.insert(String(prop.name));
			}
			List<MethodInfo> methods;
			ClassDB::get_method_list(cls, &methods);
			for (const MethodInfo &method : methods) {
				native_members.insert(String(method.name));
			}
			List<String> constants;
			ClassDB::get_integer_constant_list(cls, &constants);
			for (const String &constant : constants) {
				native_members.insert(constant);
			}
			const String parent = String(ClassDB::get_parent_class(cls));
			if (parent.is_empty() || parent == cls) {
				break;
			}
			cls = parent;
		}
	}

	// GDScript keywords and built-in annotations cannot be declared.
	static const char *const gdscript_keywords[] = {
		"and", "as", "assert", "await", "break", "breakpoint", "class", "class_name",
		"const", "continue", "elif", "else", "enum", "extends", "false", "for",
		"func", "if", "in", "is", "match", "namespace", "not", "null", "or", "pass",
		"preload", "return", "self", "signal", "static", "super", "trait", "true",
		"var", "void", "when", "while", "yield", "PI", "TAU", "INF", "NAN"
	};
	HashSet<String> keywords;
	for (const char *keyword : gdscript_keywords) {
		keywords.insert(String(keyword));
	}

	// Identifiers that are called (rather than read) need stub methods, because
	// GDScript resolves bare calls against the script's method table.
	HashSet<String> called_names;
	for (int t = 0; t < tokens.size(); t++) {
		int after = tokens[t].end;
		while (after < masked.length() && (masked[after] == ' ' || masked[after] == '\t' || masked[after] == '\n' || masked[after] == '\r')) {
			after++;
		}
		if (after < masked.length() && masked[after] == '(') {
			called_names.insert(tokens[t].text);
		}
	}

	for (int t = 0; t < tokens.size(); t++) {
		const String &text = tokens[t].text;
		if (text.is_empty() || text[0] == '_') {
			continue;
		}
		if (declared.has(text) || seen.has(text) || keywords.has(text)) {
			continue;
		}
		// Skip member accesses (`foo.Bar`), named arguments, annotations and
		// node paths (`$Foo`, `%Foo`).
		int prev = tokens[t].start - 1;
		while (prev >= 0 && (masked[prev] == ' ' || masked[prev] == '\t')) {
			prev--;
		}
		if (prev >= 0 && (masked[prev] == '.' || masked[prev] == '@' || masked[prev] == '$' || masked[prev] == '%')) {
			continue;
		}
		if (native_members.has(text) || _is_known_gdscript_global(text)) {
			continue;
		}
		seen.insert(text);
		if (called_names.has(text)) {
			// Only unknown functions called on self need stubs; calls with a
			// receiver (`obj.Method()`) are resolved dynamically.
			bool has_receiver = false;
			int before = tokens[t].start - 1;
			while (before >= 0 && (masked[before] == ' ' || masked[before] == '\t')) {
				before--;
			}
			if (before >= 0 && masked[before] == '.') {
				has_receiver = true;
			}
			if (!has_receiver) {
				stub_methods.push_back(text);
			}
		} else {
			placeholders.push_back(text);
		}
	}
	if (placeholders.is_empty() && stub_methods.is_empty()) {
		return p_code;
	}
	placeholders.sort();
	stub_methods.sort();

	String declarations;
	if (!placeholders.is_empty()) {
		declarations += "# External symbols without a direct Redot equivalent; kept as dynamic stand-ins.\n";
		for (const String &name : placeholders) {
			declarations += "var " + name + " = null\n";
		}
		declarations += "\n";
	}

	String code = p_code;
	if (!declarations.is_empty()) {
		// Declare stand-ins before fields so field initializers can reference
		// them; insert right before the first field if there is one.
		int insert_pos = code.find("\n@export ");
		const int var_pos = code.find("\nvar ");
		if (insert_pos == -1 || (var_pos != -1 && var_pos < insert_pos)) {
			insert_pos = var_pos;
		}
		if (insert_pos == -1) {
			insert_pos = code.find("\nfunc ");
		}
		if (insert_pos == -1) {
			code += declarations;
		} else {
			code = code.substr(0, insert_pos + 1) + declarations + code.substr(insert_pos + 1);
		}
	}
	if (!stub_methods.is_empty()) {
		code += "\n# Inherited or plugin methods without a converted implementation.\n";
		for (const String &name : stub_methods) {
			code += vformat("func %s(_a = null, _b = null, _c = null, _d = null, _e = null, _f = null):\n\treturn null\n\n", name);
		}
	}
	return code;
}

// GDScript rejects class-level members that shadow native class names
// (`var Button`, `var Skin`). Rename such declarations and their accesses to a
// `_member` suffix so converted Unity properties keep working.
String _rename_native_member_shadows(const String &p_code) {
	HashSet<String> shadows;
	const Vector<String> lines = p_code.split("\n");
	for (const String &line : lines) {
		if (line != line.strip_edges()) {
			continue;
		}
		String trimmed = line;
		if (trimmed.begins_with("@export var ")) {
			trimmed = trimmed.substr(12);
		} else if (trimmed.begins_with("var ")) {
			trimmed = trimmed.substr(4);
		} else {
			continue;
		}
		int end = 0;
		while (end < trimmed.length() && _is_identifier_char(trimmed[end])) {
			end++;
		}
		const String name = trimmed.substr(0, end);
		if (!name.is_empty() && ClassDB::class_exists(name)) {
			shadows.insert(name);
		}
	}
	if (shadows.is_empty()) {
		return p_code;
	}

	String out;
	bool in_string = false;
	bool in_single = false;
	bool in_comment = false;
	for (int i = 0; i < p_code.length(); i++) {
		const char32_t c = p_code[i];
		if (in_comment) {
			out += c;
			if (c == '\n') {
				in_comment = false;
			}
			continue;
		}
		if (in_string || in_single) {
			out += c;
			if (c == '\\' && i + 1 < p_code.length()) {
				out += p_code[++i];
				continue;
			}
			if ((in_string && c == '"') || (in_single && c == '\'')) {
				in_string = false;
				in_single = false;
			}
			continue;
		}
		if (c == '#') {
			in_comment = true;
			out += c;
			continue;
		}
		if (c == '"') {
			in_string = true;
			out += c;
			continue;
		}
		if (c == '\'') {
			in_single = true;
			out += c;
			continue;
		}
		if (_is_identifier_start(c)) {
			int end = i;
			while (end < p_code.length() && _is_identifier_char(p_code[end])) {
				end++;
			}
			const String identifier = p_code.substr(i, end - i);
			if (shadows.has(identifier)) {
				int prev = out.length() - 1;
				while (prev >= 0 && (out[prev] == ' ' || out[prev] == '\t')) {
					prev--;
				}
				const bool member_access = prev >= 0 && out[prev] == '.';
				const bool declaration = out.ends_with("var ") || out.ends_with("const ");
				bool type_position = prev >= 0 && (out[prev] == ':' || out[prev] == '[' || out[prev] == '<');
				if (prev >= 0 && _is_identifier_char(out[prev])) {
					int word_start = prev;
					while (word_start > 0 && _is_identifier_char(out[word_start - 1])) {
						word_start--;
					}
					const String word = out.substr(word_start, prev - word_start + 1);
					if (word == "extends" || word == "is" || word == "as" || word == "class_name") {
						type_position = true;
					}
				}
				int next = end;
				while (next < p_code.length() && (p_code[next] == ' ' || p_code[next] == '\t')) {
					next++;
				}
				const bool constructor_call = p_code.substr(next, 4) == ".new";
				if (member_access || declaration || (!type_position && !constructor_call)) {
					out += identifier + "_member";
				} else {
					out += identifier;
				}
			} else {
				out += identifier;
			}
			i = end - 1;
			continue;
		}
		out += c;
	}
	return out;
}

// A block whose only contents are comments (or nothing) needs an explicit
// `pass` in GDScript. Scan block headers and add one when no deeper statement
// follows.
String _insert_missing_pass(const String &p_code) {
	const Vector<String> lines = p_code.split("\n");
	Vector<String> out;
	for (int i = 0; i < lines.size(); i++) {
		const String &line = lines[i];
		out.push_back(line);
		const String trimmed = line.strip_edges();
		if (trimmed.is_empty() || trimmed.begins_with("#") || !trimmed.ends_with(":")) {
			continue;
		}
		int indent = 0;
		while (indent < line.length() && (line[indent] == ' ' || line[indent] == '\t')) {
			indent++;
		}
		bool has_body = false;
		for (int j = i + 1; j < lines.size(); j++) {
			const String next = lines[j].strip_edges();
			if (next.is_empty() || next.begins_with("#")) {
				continue;
			}
			int next_indent = 0;
			while (next_indent < lines[j].length() && (lines[j][next_indent] == ' ' || lines[j][next_indent] == '\t')) {
				next_indent++;
			}
			has_body = next_indent > indent;
			break;
		}
		if (!has_body) {
			out.push_back(line.substr(0, indent) + "\tpass");
		}
	}
	return String("\n").join(out);
}

UnityScriptConverter::Result UnityScriptConverter::convert(const String &p_csharp, const String &p_expected_class) {
	Result result;
	String source = p_csharp.replace("\r\n", "\n").replace("\r", "\n");
	if (source.begins_with("\xef\xbb\xbf")) {
		source = source.substr(3);
	}
	source = _strip_block_comments(source);
	source = _preprocess_conditionals(source);
	// C# collection types have direct GDScript equivalents; dropping the
	// namespace early lets the normal `List<T>` conversions handle them.
	source = source.replace("System.Collections.Generic.", "");
	source = source.replace("System.Text.StringBuilder", "StringBuilder");
	source = _strip_object_initializers(source);
	source = _rename_reserved_identifiers(source);

	// Find the class declaration. Comments are stripped first so doc text such
	// as "an entire class of bugs" is not mistaken for the declaration.
	const String detection_source = _strip_code_comments(source);
	int class_pos = detection_source.find("class ");
	String class_name = p_expected_class;
	while (class_pos != -1) {
		int name_start = class_pos + 6;
		while (name_start < detection_source.length() && (detection_source[name_start] == ' ' || detection_source[name_start] == '\t')) {
			name_start++;
		}
		int name_end = name_start;
		while (name_end < detection_source.length() && _is_identifier_char(detection_source[name_end])) {
			name_end++;
		}
		const String candidate = detection_source.substr(name_start, name_end - name_start);
		if (!candidate.is_empty() && candidate != "MonoBehaviour" && candidate != "ScriptableObject") {
			class_name = candidate;
			break;
		}
		class_pos = detection_source.find("class ", class_pos + 6);
	}

	if (class_name.is_empty()) {
		result.warnings.push_back("No class declaration found; using 'UnityScript'.");
		class_name = "UnityScript";
	}
	result.class_name = class_name;

	// Base type.
	String base_type = "Node3D";
	const int class_keyword = source.find("class " + class_name);
	if (class_keyword != -1) {
		const int colon = source.find(":", class_keyword);
		const int brace = source.find("{", class_keyword);
		if (colon != -1 && (brace == -1 || colon < brace)) {
			String declared_base = source.substr(colon + 1, (brace == -1 ? source.length() : brace) - colon - 1).strip_edges();
			declared_base = declared_base.split(",")[0].strip_edges();
			if (declared_base == "ScriptableObject") {
				base_type = "Resource";
			} else if (declared_base == "MonoBehaviour" || declared_base.is_empty()) {
				base_type = "Node3D";
			} else if (declared_base == "StateMachineBehaviour") {
				base_type = "Node";
			} else if (!declared_base.is_empty()) {
				base_type = _map_type(declared_base);
			}
		}
	}
	if (source.contains("RectTransform") || source.contains("CanvasGroup") || source.contains("UnityEngine.UI")) {
		base_type = "Control";
	}
	result.base_type = base_type;

	// Isolate the class body.
	String class_body;
	const int first_brace = source.find("{", class_keyword == -1 ? 0 : class_keyword);
	if (first_brace != -1) {
		int depth = 0;
		for (int i = first_brace; i < source.length(); i++) {
			if (source[i] == '{') {
				depth++;
			} else if (source[i] == '}') {
				depth--;
				if (depth == 0) {
					class_body = source.substr(first_brace + 1, i - first_brace - 1);
					break;
				}
			}
		}
	}
	if (class_body.is_empty()) {
		result.warnings.push_back("Could not isolate the class body; emitting a stub.");
		result.code = vformat("# Auto-converted from Unity C#\n# Original class: %s\nextends %s\n\n# TODO: the original script could not be parsed.\n", class_name, base_type);
		result.success = true;
		return result;
	}

	Vector<String> fields;
	const Vector<UnityParsedMethod> methods = _extract_methods(class_body, class_name, fields);

	// Group lifecycle methods so Awake + Start end up in one _ready.
	HashMap<String, Vector<String>> lifecycle_bodies;
	HashMap<String, String> lifecycle_params;
	Vector<UnityParsedMethod> regular_methods;

	for (const UnityParsedMethod &method : methods) {
		if (method.is_constructor) {
			continue;
		}
		const String lifecycle = _lifecycle_name(method.name);
		if (!lifecycle.is_empty()) {
			lifecycle_bodies[lifecycle].push_back(method.body);
			if (!method.params.strip_edges().is_empty()) {
				lifecycle_params[lifecycle] = method.params;
			}
		} else {
			regular_methods.push_back(method);
		}
	}

	// Build overload tables before emitting bodies so calls between overloads
	// can be rewritten to the suffixed names used in the GDScript output.
	HashMap<String, int> overload_counts;
	HashMap<String, Vector<UnityOverloadSignature>> overload_signatures;
	for (UnityParsedMethod &method : regular_methods) {
		String method_name = method.name;
		if (method_name == "ToString") {
			method_name = "_to_string";
		}
		const int seen = overload_counts.has(method_name) ? overload_counts[method_name] : 0;
		overload_counts[method_name] = seen + 1;
		if (seen > 0) {
			method_name += vformat("_%d", seen + 1);
		}
		method.emitted_name = method_name;
		UnityOverloadSignature sig;
		sig.emitted_name = method_name;
		const Array param_parts = _split_top_level_types(method.params, ',');
		int param_count = 0;
		int required_count = 0;
		for (int p = 0; p < param_parts.size(); p++) {
			const String param = String(param_parts[p]).strip_edges();
			if (param.is_empty()) {
				continue;
			}
			param_count++;
			if (_find_top_level(param, '=') == -1) {
				required_count++;
			}
		}
		sig.min_args = required_count;
		sig.max_args = param_count;
		overload_signatures[method.name].push_back(sig);
	}
	{
		Vector<String> single_overloads;
		for (const KeyValue<String, Vector<UnityOverloadSignature>> &entry : overload_signatures) {
			if (entry.value.size() <= 1) {
				single_overloads.push_back(entry.key);
			}
		}
		for (const String &name : single_overloads) {
			overload_signatures.erase(name);
		}
	}

	String code;
	code += "# Auto-converted from Unity C# by the Redot Unity importer.\n";
	code += vformat("# Original class: %s\n", class_name);
	code += "# Review TODOs before shipping; Unity APIs without a direct Godot\n";
	code += "# equivalent are preserved as comments.\n";
	code += vformat("extends %s\n", base_type);
	if (class_name.is_valid_identifier() && !class_name.is_empty()) {
		code += vformat("class_name %s\n", class_name);
	}
	const String enum_declarations = _convert_csharp_enums(source);
	if (!enum_declarations.is_empty()) {
		code += enum_declarations;
	}
	code += "\n";

	// Exported fields first.
	for (const String &field : fields) {
		bool exported = false;
		const String converted = _convert_field(field, exported);
		if (!converted.is_empty()) {
			code += converted + "\n";
			if (exported) {
				result.exports.push_back(converted.split(" ")[1]);
			}
		}
	}

	if (!fields.is_empty()) {
		code += "\n";
	}

	for (const UnityParsedMethod &method : regular_methods) {
		// Return annotations are intentionally omitted: C# frequently has
		// paths that fall off the end, which GDScript rejects when a return
		// type is declared.
		const String method_name = method.emitted_name.is_empty() ? method.name : method.emitted_name;
		const String method_source = _rewrite_overloaded_calls(method.body, class_name, overload_signatures);

		String params;
		String params_prefix;
		params = _convert_method_params(method.params, params_prefix);

		code += vformat("func %s(%s)", method_name, params);
		code += ":\n";
		if (method.is_expression) {
			const String converted = _convert_expression(method_source);
			const bool is_void = method.return_type == "void" || method.return_type.is_empty();
			code += is_void ? "\t" + converted + "\n" : "\treturn " + converted + "\n";
			code += "\n";
			continue;
		}
		const String body = _convert_body(method_source, 1);
		if (!params_prefix.is_empty()) {
			code += params_prefix;
			code += body.is_empty() ? "\tpass\n" : body + "\n";
		} else {
			code += body.is_empty() ? "\tpass\n" : body + "\n";
		}
		code += "\n";
	}

	for (const KeyValue<String, Vector<String>> &entry : lifecycle_bodies) {
		const String &name = entry.key;
		String params;
		if (name == "_process" || name == "_physics_process") {
			params = "delta";
		}
		if (lifecycle_params.has(name)) {
			const Array param_list = _split_top_level_types(lifecycle_params[name], ',');
			params = String();
			for (int i = 0; i < param_list.size(); i++) {
				const String converted = _convert_parameter(param_list[i]);
				if (!converted.is_empty()) {
					if (!params.is_empty()) {
						params += ", ";
					}
					params += converted;
				}
			}
		}

		code += vformat("func %s(%s):\n", name, params);
		bool wrote = false;
		for (const String &body : entry.value) {
			const String converted = _convert_body(_rewrite_overloaded_calls(body, class_name, overload_signatures), 1);
			if (!converted.is_empty()) {
				code += converted + "\n";
				wrote = true;
			}
		}
		if (!wrote) {
			code += "\tpass\n";
		}
		code += "\n";
	}

	code = _normalize_numeric_literals(code);

	const bool needs_helpers = code.contains("_redot_is_empty") || code.contains("_redot_instantiate") || code.contains("_redot_find_objects") || code.contains("_redot_gameobject") || code.contains("_redot_destroy") || code.contains("_redot_find_shader") || code.contains("_redot_material") || code.contains("_redot_file_stem") || code.contains("_redot_build_index") || code.contains("_redot_load_scene") || code.contains("_redot_dont_destroy_on_load") || code.contains("_RedotStringBuilder") || code.contains("_redot_invoke") || code.contains("_redot_raycast") || code.contains("_RedotRaycastHit") || code.contains("_redot_prefs_") || code.contains("_redot_set_parent") || code.contains("_redot_set_active") || code.contains("_redot_find_child") || code.contains("_redot_rotate") || code.contains("_redot_translate") || code.contains("_redot_look_at") || code.contains("_redot_inverse_transform_direction") || code.contains("_redot_is_child_of") || code.contains("_redot_components_in_children") || code.contains("_redot_vector3_distance") || code.contains("_redot_vector3_lerp") || code.contains("_redot_project_on_plane") || code.contains("_redot_quaternion_slerp") || code.contains("_redot_random_rotation") || code.contains("_redot_format") || code.contains("_redot_len") || code.contains("_redot_mod") || code.contains("_redot_list") || code.contains("_redot_cross") || code.contains("_redot_dot") || code.contains("_redot_color_lerp") || code.contains("_redot_texture2d") || code.contains("_redot_button_down") || code.contains("_redot_button_up") || code.contains("_redot_start_coroutine") || code.contains("_redot_angle_axis") || code.contains("_redot_shader_keyword") || code.contains("_redot_smooth_damp") || code.contains("_redot_vector2_angle") || code.contains("RenderSettings") || code.contains("QualitySettings") || code.contains("LightType") || code.contains("FogMode") || code.contains("LightShadows");
	if (needs_helpers) {
		code += "# Compatibility helpers used by converted Unity calls.\n";
		if (code.contains("_RedotStringBuilder")) {
			code += "class _RedotStringBuilder:\n";
			code += "\tvar _text = \"\"\n";
			code += "\tfunc Append(value = null):\n\t\t_text += str(value)\n";
			code += "\tfunc AppendLine(value = \"\"):\n\t\t_text += str(value) + \"\\n\"\n";
			code += "\tfunc AppendFormat(fmt, a = null, b = null, c = null, d = null):\n";
			code += "\t\tvar text = str(fmt)\n";
			code += "\t\ttext = text.replace(\"{0}\", str(a))\n";
			code += "\t\ttext = text.replace(\"{1}\", str(b))\n";
			code += "\t\ttext = text.replace(\"{2}\", str(c))\n";
			code += "\t\ttext = text.replace(\"{3}\", str(d))\n";
			code += "\t\t_text += text\n";
			code += "\tfunc clear():\n\t\t_text = \"\"\n";
			code += "\tfunc size() -> int:\n\t\treturn _text.length()\n";
			code += "\tfunc _to_string() -> String:\n\t\treturn _text\n\n";
		}
		if (code.contains("_redot_invoke")) {
			code += "func _redot_invoke(signal_value, args = null):\n";
			code += "\tif signal_value == null:\n\t\treturn\n";
			code += "\tvar call_args = args if args is Array else []\n";
			code += "\tif signal_value is Signal:\n";
			code += "\t\tif call_args.size() == 0:\n\t\t\tsignal_value.emit()\n";
			code += "\t\telif call_args.size() == 1:\n\t\t\tsignal_value.emit(call_args[0])\n";
			code += "\t\telif call_args.size() == 2:\n\t\t\tsignal_value.emit(call_args[0], call_args[1])\n";
			code += "\t\telif call_args.size() == 3:\n\t\t\tsignal_value.emit(call_args[0], call_args[1], call_args[2])\n";
			code += "\t\telse:\n\t\t\tsignal_value.emit(call_args[0], call_args[1], call_args[2], call_args[3])\n";
			code += "\telif signal_value is Callable:\n\t\tsignal_value.callv(call_args)\n";
			code += "\telif signal_value is Array:\n";
			code += "\t\tfor entry in signal_value:\n";
			code += "\t\t\tif entry is Callable:\n\t\t\t\tentry.callv(call_args)\n\n";
		}
		if (code.contains("_RedotRaycastHit")) {
			code += "class _RedotRaycastHit:\n";
			code += "\tvar point = Vector3.ZERO\n";
			code += "\tvar normal = Vector3.UP\n";
			code += "\tvar distance = 0.0\n";
			code += "\tvar collider = null\n\n";
		}
		if (code.contains("_redot_raycast")) {
			code += "func _redot_raycast(origin, direction, hit = null, max_distance = 1000.0, _mask = -1, _trigger = 0) -> bool:\n";
			code += "\tvar viewport = get_viewport()\n";
			code += "\tif viewport == null or origin == null or direction == null:\n\t\treturn false\n";
			code += "\tvar world = viewport.find_world_3d()\n";
			code += "\tif world == null:\n\t\treturn false\n";
			code += "\tvar start = origin\n";
			code += "\tvar finish = origin + direction.normalized() * float(max_distance)\n";
			code += "\tvar query = PhysicsRayQueryParameters3D.create(start, finish)\n";
			code += "\tvar result = world.direct_space_state.intersect_ray(query)\n";
			code += "\tif result.is_empty():\n\t\treturn false\n";
			code += "\tif hit != null:\n";
			code += "\t\tvar point = result.get(\"position\", Vector3.ZERO)\n";
			code += "\t\thit.set(\"point\", point)\n";
			code += "\t\thit.set(\"normal\", result.get(\"normal\", Vector3.UP))\n";
			code += "\t\thit.set(\"collider\", result.get(\"collider\", null))\n";
			code += "\t\thit.set(\"distance\", start.distance_to(point))\n";
			code += "\treturn true\n\n";
		}
		if (code.contains("_redot_prefs_")) {
			code += "const _REDOT_PREFS_PATH = \"user://redot_player_prefs.cfg\"\n";
			code += "func _redot_prefs_get(key, default_value = null):\n";
			code += "\tvar cfg = ConfigFile.new()\n";
			code += "\tif cfg.load(_REDOT_PREFS_PATH) != OK:\n\t\treturn default_value\n";
			code += "\treturn cfg.get_value(\"prefs\", str(key), default_value)\n\n";
			code += "func _redot_prefs_set(key, value):\n";
			code += "\tvar cfg = ConfigFile.new()\n";
			code += "\tcfg.load(_REDOT_PREFS_PATH)\n";
			code += "\tcfg.set_value(\"prefs\", str(key), value)\n";
			code += "\tcfg.save(_REDOT_PREFS_PATH)\n\n";
			code += "func _redot_prefs_has(key) -> bool:\n";
			code += "\tvar cfg = ConfigFile.new()\n";
			code += "\tif cfg.load(_REDOT_PREFS_PATH) != OK:\n\t\treturn false\n";
			code += "\treturn cfg.has_section_key(\"prefs\", str(key))\n\n";
		}
		if (code.contains("_redot_set_parent")) {
			code += "func _redot_set_parent(node, parent, _world_stays = true):\n";
			code += "\tif node == null:\n\t\treturn\n";
			code += "\tif node.get_parent() != null:\n\t\tnode.get_parent().remove_child(node)\n";
			code += "\tif parent != null:\n\t\tparent.add_child(node)\n\n";
		}
		if (code.contains("_redot_set_active")) {
			code += "func _redot_set_active(node, active):\n";
			code += "\tif node == null:\n\t\treturn\n";
			code += "\tif node is CanvasItem:\n\t\tnode.visible = active\n";
			code += "\telif node is Node:\n\t\tnode.process_mode = Node.PROCESS_MODE_INHERIT if active else Node.PROCESS_MODE_DISABLED\n\n";
		}
		if (code.contains("_redot_find_child")) {
			code += "func _redot_find_child(node, path):\n";
			code += "\tif node == null or not (node is Node):\n\t\treturn null\n";
			code += "\treturn node.find_child(str(path), true, false)\n\n";
		}
		if (code.contains("_redot_rotate")) {
			code += "func _redot_rotate(node, a = null, b = null, c = null):\n";
			code += "\tif node == null or not (node is Node3D):\n\t\treturn\n";
			code += "\tif a is Vector3 and (b is float or b is int):\n\t\tnode.rotate(a.normalized(), float(b))\n";
			code += "\telif a is Vector3:\n\t\tnode.rotation += a * (PI / 180.0)\n";
			code += "\telif a is float or a is int:\n\t\tnode.rotation += Vector3(float(a), float(b if b != null else 0.0), float(c if c != null else 0.0)) * (PI / 180.0)\n\n";
		}
		if (code.contains("_redot_translate")) {
			code += "func _redot_translate(node, a = null, b = null, c = null):\n";
			code += "\tif node == null or not (node is Node3D):\n\t\treturn\n";
			code += "\tif a is Vector3:\n\t\tnode.position += a\n";
			code += "\telif a is float or a is int:\n\t\tnode.position += Vector3(float(a), float(b if b != null else 0.0), float(c if c != null else 0.0))\n\n";
		}
		if (code.contains("_redot_look_at")) {
			code += "func _redot_look_at(node, target, up = null):\n";
			code += "\tif node == null or not (node is Node3D):\n\t\treturn\n";
			code += "\tvar point = target.global_position if target is Node3D else target\n";
			code += "\tif point is Vector3:\n\t\tnode.look_at(point, up if up is Vector3 else Vector3.UP)\n\n";
		}
		if (code.contains("_redot_inverse_transform_direction")) {
			code += "func _redot_inverse_transform_direction(node, direction):\n";
			code += "\tif node is Node3D and direction is Vector3:\n\t\treturn node.global_transform.basis.inverse() * direction\n";
			code += "\treturn direction\n\n";
		}
		if (code.contains("_redot_is_child_of")) {
			code += "func _redot_is_child_of(node, potential_parent) -> bool:\n";
			code += "\tif node == null or potential_parent == null:\n\t\treturn false\n";
			code += "\tif node is Node and potential_parent is Node:\n\t\treturn potential_parent.is_ancestor_of(node)\n";
			code += "\treturn false\n\n";
		}
		if (code.contains("_redot_components_in_children")) {
			code += "func _redot_components_in_children(node, _type_name = \"\", _include_inactive = false) -> Array:\n";
			code += "\tvar found = []\n";
			code += "\tif node == null or not (node is Node):\n\t\treturn found\n";
			code += "\tfound.append(node)\n";
			code += "\tfor child in node.find_children(\"*\", \"\", true, false):\n\t\tfound.append(child)\n";
			code += "\treturn found\n\n";
		}
		if (code.contains("_redot_vector3_distance")) {
			code += "func _redot_vector3_distance(a, b):\n";
			code += "\tif a is Vector3 and b is Vector3:\n\t\treturn a.distance_to(b)\n\treturn 0.0\n\n";
		}
		if (code.contains("_redot_vector3_lerp")) {
			code += "func _redot_vector3_lerp(a, b, t):\n";
			code += "\tif a is Vector3 and b is Vector3:\n\t\treturn a.lerp(b, float(t))\n\treturn a\n\n";
		}
		if (code.contains("_redot_project_on_plane")) {
			code += "func _redot_project_on_plane(v, normal):\n";
			code += "\tif v is Vector3 and normal is Vector3:\n\t\tvar n = normal.normalized()\n\t\treturn v - n * v.dot(n)\n\treturn v\n\n";
		}
		if (code.contains("_redot_quaternion_slerp")) {
			code += "func _redot_quaternion_slerp(a, b, t):\n";
			code += "\tif a is Quaternion and b is Quaternion:\n\t\treturn a.slerp(b, float(t))\n\treturn a\n\n";
		}
		if (code.contains("_redot_random_rotation")) {
			code += "func _redot_random_rotation():\n";
			code += "\treturn Quaternion(randf_range(-1.0, 1.0), randf_range(-1.0, 1.0), randf_range(-1.0, 1.0), randf_range(-1.0, 1.0)).normalized()\n\n";
		}
		if (code.contains("_redot_format")) {
			code += "func _redot_format(fmt, a = null, b = null, c = null, d = null, e = null, f = null) -> String:\n";
			code += "\tvar args = [a, b, c, d, e, f]\n";
			code += "\tvar text = str(fmt)\n";
			code += "\tvar out = \"\"\n";
			code += "\tvar i = 0\n";
			code += "\twhile i < text.length():\n";
			code += "\t\tvar ch = text[i]\n";
			code += "\t\tif ch == \"{\" and i + 1 < text.length() and text[i + 1] == \"{\":\n\t\t\tout += \"{\"\n\t\t\ti += 2\n\t\t\tcontinue\n";
			code += "\t\tif ch == \"}\" and i + 1 < text.length() and text[i + 1] == \"}\":\n\t\t\tout += \"}\"\n\t\t\ti += 2\n\t\t\tcontinue\n";
			code += "\t\tif ch == \"{\":\n";
			code += "\t\t\tvar close = text.find(\"}\", i + 1)\n";
			code += "\t\t\tif close == -1:\n\t\t\t\tout += text.substr(i)\n\t\t\t\tbreak\n";
			code += "\t\t\tvar inner = text.substr(i + 1, close - i - 1)\n";
			code += "\t\t\tvar colon = inner.find(\":\")\n";
			code += "\t\t\tvar idx_text = inner if colon == -1 else inner.substr(0, colon)\n";
			code += "\t\t\tvar spec = \"\" if colon == -1 else inner.substr(colon + 1)\n";
			code += "\t\t\tvar idx = int(idx_text)\n";
			code += "\t\t\tvar value = args[idx] if idx >= 0 and idx < args.size() else null\n";
			code += "\t\t\tout += _redot_format_value(value, spec)\n";
			code += "\t\t\ti = close + 1\n";
			code += "\t\t\tcontinue\n";
			code += "\t\tout += ch\n\t\ti += 1\n";
			code += "\treturn out\n\n";
			code += "func _redot_format_value(value, spec) -> String:\n";
			code += "\tif spec.is_empty():\n\t\treturn str(value)\n";
			code += "\tvar lower = spec.to_lower()\n";
			code += "\tif lower.begins_with(\"n\"):\n";
			code += "\t\tvar decimals = 0\n";
			code += "\t\tif lower.length() > 1 and lower.substr(1).is_valid_int():\n\t\t\tdecimals = int(lower.substr(1))\n";
			code += "\t\tvar text = (\"%.\" + str(decimals) + \"f\") % float(value)\n";
			code += "\t\tvar parts = text.split(\".\")\n";
			code += "\t\tvar whole = parts[0]\n";
			code += "\t\tvar sign = \"\"\n";
			code += "\t\tif whole.begins_with(\"-\"):\n\t\t\tsign = \"-\"\n\t\t\twhole = whole.substr(1)\n";
			code += "\t\tvar grouped = \"\"\n";
			code += "\t\tvar count = 0\n";
			code += "\t\tfor k in range(whole.length() - 1, -1, -1):\n";
			code += "\t\t\tgrouped = whole[k] + grouped\n";
			code += "\t\t\tcount += 1\n";
			code += "\t\t\tif count % 3 == 0 and k > 0:\n\t\t\t\tgrouped = \",\" + grouped\n";
			code += "\t\treturn sign + grouped + (\".\" + parts[1] if parts.size() > 1 else \"\")\n";
			code += "\tif lower.begins_with(\"f\"):\n";
			code += "\t\tvar decimals = 2\n";
			code += "\t\tif lower.length() > 1 and lower.substr(1).is_valid_int():\n\t\t\tdecimals = int(lower.substr(1))\n";
			code += "\t\treturn (\"%.\" + str(decimals) + \"f\") % float(value)\n";
			code += "\tif lower.begins_with(\"0\"):\n";
			code += "\t\tvar dot = lower.find(\".\")\n";
			code += "\t\tif dot == -1:\n\t\t\treturn str(int(value)).pad_zeros(lower.length())\n";
			code += "\t\treturn (\"%.\" + str(lower.length() - dot - 1) + \"f\") % float(value)\n";
			code += "\treturn str(value)\n\n";
		}
		if (code.contains("_redot_len")) {
			code += "func _redot_len(value) -> int:\n";
			code += "\tif value is String or value is StringName:\n\t\treturn value.length()\n";
			code += "\tif value is Array or value is Dictionary:\n\t\treturn value.size()\n";
			code += "\tif value == null:\n\t\treturn 0\n";
			code += "\treturn str(value).length()\n\n";
		}
		if (code.contains("_redot_mod")) {
			code += "func _redot_mod(a, b):\n";
			code += "\tif a is int and b is int:\n\t\treturn a % b\n";
			code += "\treturn fmod(float(a), float(b))\n\n";
		}
		if (code.contains("_redot_list")) {
			code += "func _redot_list(value = null) -> Array:\n";
			code += "\tif value is Array:\n\t\treturn value.duplicate()\n";
			code += "\tif value is Dictionary:\n\t\treturn value.keys()\n";
			code += "\tif value is String:\n\t\treturn value.split(\"\")\n";
			code += "\treturn []\n\n";
		}
		if (code.contains("_redot_cross")) {
			code += "func _redot_cross(a, b):\n";
			code += "\tif a is Vector3 and b is Vector3:\n\t\treturn a.cross(b)\n";
			code += "\treturn Vector3.ZERO\n\n";
		}
		if (code.contains("_redot_dot")) {
			code += "func _redot_dot(a, b):\n";
			code += "\tif (a is Vector3 and b is Vector3) or (a is Vector2 and b is Vector2):\n\t\treturn a.dot(b)\n";
			code += "\treturn 0.0\n\n";
		}
		if (code.contains("_redot_color_lerp")) {
			code += "func _redot_color_lerp(a, b, t):\n";
			code += "\tif a is Color and b is Color:\n\t\treturn a.lerp(b, float(t))\n";
			code += "\treturn a\n\n";
		}
		if (code.contains("_redot_texture2d")) {
			code += "func _redot_texture2d(a = 2, b = 2, _c = null, _d = null):\n";
			code += "\tvar width = maxi(1, int(a)) if (a is int or a is float) else 2\n";
			code += "\tvar height = maxi(1, int(b)) if (b is int or b is float) else 2\n";
			code += "\tvar img = Image.create(width, height, false, Image.FORMAT_RGBA8)\n";
			code += "\treturn ImageTexture.create_from_image(img)\n\n";
		}
		if (code.contains("_redot_button_down")) {
			code += "func _redot_button_down(button) -> bool:\n";
			code += "\tvar name = str(button)\n";
			code += "\tif name == \"Fire1\" or name == \"Mouse0\":\n\t\treturn Input.is_mouse_button_pressed(MOUSE_BUTTON_LEFT)\n";
			code += "\tif name == \"Fire2\" or name == \"Mouse1\":\n\t\treturn Input.is_mouse_button_pressed(MOUSE_BUTTON_RIGHT)\n";
			code += "\tif name == \"Fire3\" or name == \"Mouse2\":\n\t\treturn Input.is_mouse_button_pressed(MOUSE_BUTTON_MIDDLE)\n";
			code += "\tif name == \"Jump\":\n\t\treturn Input.is_key_pressed(KEY_SPACE) or Input.is_action_pressed(\"ui_accept\")\n";
			code += "\tif InputMap.has_action(name):\n\t\treturn Input.is_action_pressed(name)\n";
			code += "\treturn false\n\n";
		}
		if (code.contains("_redot_button_up")) {
			code += "func _redot_button_up(button) -> bool:\n";
			code += "\treturn not _redot_button_down(button)\n\n";
		}
		if (code.contains("_redot_file_stem")) {
			code += "func _redot_file_stem(path) -> String:\n";
			code += "\tvar text = str(path)\n";
			code += "\treturn text.get_file().get_basename()\n\n";
		}
		if (code.contains("_redot_build_index")) {
			code += "func _redot_build_index(scene_path) -> int:\n";
			code += "\tvar wanted = str(scene_path)\n";
			code += "\tif not wanted.ends_with(\".unity\"):\n\t\twanted += \".unity\"\n";
			code += "\tvar main_scene = str(ProjectSettings.get_setting(\"application/run/main_scene\", \"\"))\n";
			code += "\tif not main_scene.is_empty() and (main_scene == wanted or main_scene.get_file() == wanted.get_file()):\n\t\treturn 0\n";
			code += "\treturn -1\n\n";
		}
		if (code.contains("_redot_load_scene")) {
			code += "func _redot_load_scene(target):\n";
			code += "\tvar path = str(target)\n";
			code += "\tif target is int:\n";
			code += "\t\tpath = str(ProjectSettings.get_setting(\"application/run/main_scene\", \"\"))\n";
			code += "\tif not path.begins_with(\"res://\"):\n";
			code += "\t\tvar scene_name = path.get_file()\n";
			code += "\t\tif not scene_name.ends_with(\".unity\") and not scene_name.ends_with(\".tscn\") and not scene_name.ends_with(\".scn\"):\n\t\t\tscene_name += \".unity\"\n";
			code += "\t\tpath = \"res://Scenes/\" + scene_name\n";
			code += "\tif not ResourceLoader.exists(path):\n";
			code += "\t\tvar found = _redot_find_scene_file(path.get_file())\n";
			code += "\t\tif not found.is_empty():\n\t\t\tpath = found\n";
			code += "\tget_tree().change_scene_to_file(path)\n\n";
		}
		if (code.contains("_redot_find_scene_file")) {
			code += "func _redot_find_scene_file(file_name) -> String:\n";
			code += "\tvar stack = [\"res://\"]\n";
			code += "\twhile not stack.is_empty():\n";
			code += "\t\tvar dir_path = stack.pop_back()\n";
			code += "\t\tvar dir = DirAccess.open(dir_path)\n";
			code += "\t\tif dir == null:\n\t\t\tcontinue\n";
			code += "\t\tfor sub in dir.get_directories():\n";
			code += "\t\t\tif sub in [\"Library\", \"Temp\", \"Logs\", \"obj\", \".git\", \".godot\"]:\n\t\t\t\tcontinue\n";
			code += "\t\t\tstack.append(dir_path.path_join(sub))\n";
			code += "\t\tfor file in dir.get_files():\n";
			code += "\t\t\tif file == file_name:\n\t\t\t\treturn dir_path.path_join(file)\n";
			code += "\treturn \"\"\n\n";
		}
		if (code.contains("_redot_dont_destroy_on_load")) {
			code += "func _redot_dont_destroy_on_load(_node = null):\n\tpass\n\n";
		}
		if (code.contains("_redot_instantiate")) {
			code += "func _redot_instantiate(prefab, a = null, b = null, c = null):\n";
			code += "\tvar node = prefab\n";
			code += "\tif prefab is PackedScene:\n\t\tnode = prefab.instantiate()\n";
			code += "\telif prefab is Node:\n\t\tnode = prefab.duplicate()\n";
			code += "\tif node == null:\n\t\treturn null\n";
			code += "\tif a is Vector3 and b is Quaternion:\n\t\tnode.position = a\n\t\tnode.quaternion = b\n";
			code += "\telif a is Vector3:\n\t\tnode.position = a\n";
			code += "\telif a is Quaternion:\n\t\tnode.quaternion = a\n";
			code += "\telif a is Node and a != node:\n\t\tif node.get_parent() != null:\n\t\t\tnode.get_parent().remove_child(node)\n\t\ta.add_child(node)\n";
			code += "\telif b is Node and b != node:\n\t\tif node.get_parent() != null:\n\t\t\tnode.get_parent().remove_child(node)\n\t\tb.add_child(node)\n";
			code += "\telif c is Node and c != node:\n\t\tif node.get_parent() != null:\n\t\t\tnode.get_parent().remove_child(node)\n\t\tc.add_child(node)\n";
			code += "\treturn node\n\n";
		}
		if (code.contains("_redot_start_coroutine")) {
			code += "func _redot_start_coroutine(obj, method_name, args = []):\n";
			code += "\tif obj == null or not obj.has_method(method_name):\n\t\treturn null\n";
			code += "\tvar callable = Callable(obj, method_name)\n";
			code += "\treturn await callable.callv(args)\n\n";
		}
		if (code.contains("_redot_angle_axis")) {
			code += "func _redot_angle_axis(degrees, axis):\n";
			code += "\tvar a = Vector3(axis.x, -axis.y, -axis.z)\n";
			code += "\treturn Quaternion(a.normalized(), deg_to_rad(degrees))\n\n";
		}
		if (code.contains("_redot_shader_keyword")) {
			code += "func _redot_shader_keyword(_keyword = \"\"):\n\tpass\n\n";
		}
		if (code.contains("_redot_smooth_damp")) {
			code += "func _redot_smooth_damp(current, target, _velocity, smooth_time, max_speed = 0.0, delta_time = -1.0):\n";
			code += "\tvar dt = delta_time if delta_time > 0.0 else 1.0 / 60.0\n";
			code += "\tif smooth_time <= 0.0:\n\t\treturn target\n";
			code += "\tvar result = current.lerp(target, clampf(dt / smooth_time, 0.0, 1.0))\n";
			code += "\tif max_speed > 0.0:\n\t\tvar delta = result - current\n\t\tvar limit = max_speed * dt\n";
			code += "\t\tif delta.length() > limit and limit > 0.0:\n\t\t\tresult = current + delta.normalized() * limit\n";
			code += "\treturn result\n\n";
		}
		if (code.contains("_redot_vector2_angle")) {
			code += "func _redot_vector2_angle(a, b):\n";
			code += "\tvar va = Vector2(a.x, a.y)\n\tvar vb = Vector2(b.x, b.y)\n";
			code += "\tif va.length_squared() == 0.0 or vb.length_squared() == 0.0:\n\t\treturn 0.0\n";
			code += "\treturn abs(rad_to_deg(va.angle_to(vb)))\n\n";
		}
		if (code.contains("_redot_destroy")) {
			code += "func _redot_destroy(node, _delay = 0.0):\n";
			code += "\tif node == null:\n\t\treturn\n";
			code += "\tif node is Node and node.has_method(\"queue_free\"):\n\t\tnode.queue_free()\n";
			code += "\telif node is Object:\n\t\tnode.free()\n\n";
		}
		if (code.contains("_redot_find_shader")) {
			code += "# Unity shader names have no Redot equivalent; callers should use StandardMaterial3D.\n";
			code += "func _redot_find_shader(_shader_name):\n\treturn null\n\n";
		}
		if (code.contains("_redot_material")) {
			code += "func _redot_material(_shader = null):\n\treturn StandardMaterial3D.new()\n\n";
		}
		if (code.contains("_redot_is_empty")) {
			code += "func _redot_is_empty(value) -> bool:\n";
			code += "\treturn value == null or str(value).strip_edges().is_empty()\n\n";
		}
		if (code.contains("_redot_find_objects")) {
			code += "func _redot_find_objects(_include_inactive = true) -> Array:\n";
			code += "\treturn get_tree().root.find_children(\"*\", \"\", true, false)\n\n";
		}
		if (code.contains("_redot_gameobject")) {
			code += "# Unity GameObject stand-in: a plain Node3D carrying the requested name.\n";
			code += "func _redot_gameobject(go_name = \"\", _type_a = null, _type_b = null, _type_c = null, _type_d = null, _type_e = null) -> Node3D:\n";
			code += "\tvar node = Node3D.new()\n";
			code += "\tif go_name is String or go_name is StringName:\n";
			code += "\t\tnode.name = str(go_name)\n";
			code += "\treturn node\n\n";
		}
		if (code.contains("RenderSettings") || code.contains("LightType") || code.contains("LightShadows") || code.contains("FogMode") || code.contains("AmbientMode")) {
			code += "# Unity global stand-ins: render settings and their enums.\n";
			code += "enum LightType { Spot, Directional, Point, Area }\n";
			code += "enum LightShadows { None, Hard, Soft }\n";
			code += "enum FogMode { Linear, Exponential, ExponentialSquared }\n";
			code += "enum AmbientMode { Skybox, Trilight, Flat, Custom }\n";
			code += "class _RedotRenderSettings:\n";
			code += "\tvar ambientLight = Color(0.3, 0.3, 0.3)\n";
			code += "\tvar ambientIntensity = 1.0\n";
			code += "\tvar ambientMode = 2\n";
			code += "\tvar fog = false\n";
			code += "\tvar fogColor = Color(0.1, 0.1, 0.1)\n";
			code += "\tvar fogMode = 0\n";
			code += "\tvar fogStartDistance = 30.0\n";
			code += "\tvar fogEndDistance = 100.0\n";
			code += "\tvar skybox = null\n";
			code += "\tvar sun = null\n";
			code += "var RenderSettings = _RedotRenderSettings.new()\n\n";
		}
		if (code.contains("QualitySettings")) {
			code += "class _RedotQualitySettings:\n";
			code += "\tvar vSyncCount = 1\n";
			code += "\tvar antiAliasing = 0\n";
			code += "\tvar shadowDistance = 150.0\n";
			code += "\tvar pixelLightCount = 4\n";
			code += "var QualitySettings = _RedotQualitySettings.new()\n\n";
		}
	}

	code = _rename_native_member_shadows(code);
	code = _insert_missing_pass(code);
	code = _fix_lambda_calls(code);
	code = _declare_unknown_symbols(code);

	code += "# Original C# source, kept for reference while porting:\n";
	const Vector<String> original_lines = source.split("\n");
	for (const String &line : original_lines) {
		code += "# " + line + "\n";
	}

	result.code = code;
	result.success = true;
	return result;
}

String UnityScriptConverter::sanitize(Result &r_result, bool p_require_node) {
	String base = r_result.base_type;
	if (base.is_empty()) {
		base = "Node3D";
	}

	const bool known = ClassDB::class_exists(base);
	const bool node_base = known && (base == "Node" || ClassDB::is_parent_class(base, "Node"));
	const bool resource_base = known && (base == "Resource" || ClassDB::is_parent_class(base, "Resource"));
	if (p_require_node) {
		// A script attached to a GameObject must derive from Node.
		if (!node_base) {
			base = "Node3D";
		}
	} else if (!known && !resource_base) {
		base = "Node3D";
	}

	// Rebuild the header: point `extends` at the sanitized base and drop
	// `class_name` when the script lives outside the project's resource tree.
	Vector<String> lines = r_result.code.split("\n");
	String code;
	for (const String &line : lines) {
		const String trimmed = line.strip_edges();
		if (trimmed.begins_with("class_name ")) {
			if (p_require_node) {
				continue;
			}
			code += line + "\n";
			continue;
		}
		if (trimmed == "extends" || trimmed.begins_with("extends ")) {
			code += "extends " + base + "\n";
			continue;
		}
		// Native classes do not expose Unity-style lifecycle virtuals for
		// `super`; custom bases are downgraded to a native class above, so
		// those calls would fail to resolve.
		if (trimmed.begins_with("super._") && ClassDB::class_exists(base)) {
			continue;
		}
		code += line + "\n";
	}

	r_result.base_type = base;
	r_result.code = code;
	return base;
}

String UnityScriptConverter::make_stub(const Result &p_result) {
	String stub;
	stub += "# Auto-converted from Unity C# by the Redot Unity importer.\n";
	stub += vformat("# Original class: %s\n", p_result.class_name);
	stub += "# The full conversion did not compile; this stub keeps the exported\n";
	stub += "# fields and method signatures so the scene still loads.\n";
	stub += vformat("# Original C#: Assets/.../%s.cs\n", p_result.class_name);
	stub += vformat("extends %s\n\n", p_result.base_type.is_empty() ? String("Node3D") : p_result.base_type);

	const Vector<String> lines = p_result.code.split("\n");
	for (const String &line : lines) {
		const String trimmed = line.strip_edges();
		if (line == line.strip_edges() && (trimmed.begins_with("@export var ") || trimmed.begins_with("var ") || trimmed.begins_with("const "))) {
			stub += line + "\n";
		}
	}
	stub += "\n";

	for (const String &line : lines) {
		const String trimmed = line.strip_edges();
		if (line != line.strip_edges() || !trimmed.begins_with("func ")) {
			continue;
		}
		const int open = trimmed.find("(");
		const String func_name = open != -1 ? trimmed.substr(5, open - 5).strip_edges() : String();
		// Compatibility helpers are an implementation detail of the full
		// conversion; a stubbed one would be unused and misleading.
		if (func_name.begins_with("_redot_")) {
			continue;
		}
		// A stub has an empty body, so a declared return type would make
		// GDScript report "Not all code paths return a value".
		String signature = line;
		const int arrow = signature.find(" -> ");
		if (arrow != -1) {
			signature = signature.substr(0, arrow);
		}
		stub += signature + "\n";
		stub += "\tpass\n\n";
	}
	return stub;
}
