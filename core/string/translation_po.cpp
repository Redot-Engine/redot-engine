/**************************************************************************/
/*  translation_po.cpp                                                    */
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
 * @file translation_po.cpp
 *
 * [Add any documentation that applies to the entire file here!]
 */

#include "translation_po.h"

#ifdef DEBUG_TRANSLATION_PO
#include "core/io/file_access.h"

void TranslationPO::print_translation_map() {
	Error err;
	Ref<FileAccess> file = FileAccess::open("translation_map_print_test.txt", FileAccess::WRITE, &err);
	if (err != OK) {
		ERR_PRINT("Failed to open translation_map_print_test.txt");
		return;
	}

	file->store_line("NPlural : " + String::num_int64(get_plural_forms()));
	file->store_line("Plural rule : " + get_plural_rule());
	file->store_line("");

	List<StringName> context_l;
	translation_map.get_key_list(&context_l);
	for (const StringName &ctx : context_l) {
		file->store_line(" ===== Context: " + String::utf8(String(ctx).utf8()) + " ===== ");
		const HashMap<StringName, Vector<StringName>> &inner_map = translation_map[ctx];

		List<StringName> id_l;
		inner_map.get_key_list(&id_l);
		for (const StringName &id : id_l) {
			file->store_line("msgid: " + String::utf8(String(id).utf8()));
			for (int i = 0; i < inner_map[id].size(); i++) {
				file->store_line("msgstr[" + String::num_int64(i) + "]: " + String::utf8(String(inner_map[id][i]).utf8()));
			}
			file->store_line("");
		}
	}
}
#endif

Dictionary TranslationPO::_get_messages() const {
	Dictionary d;

	for (const KeyValue<StringName, HashMap<StringName, Vector<StringName>>> &E : translation_map) {
		Dictionary d2;

		for (const KeyValue<StringName, Vector<StringName>> &E2 : E.value) {
			d2[E2.key] = E2.value;
		}

		d[E.key] = d2;
	}

	return d;
}

void TranslationPO::_set_messages(const Dictionary &p_messages) {
	for (const KeyValue<Variant, Variant> &kv : p_messages) {
		const Dictionary &id_str_map = kv.value;

		HashMap<StringName, Vector<StringName>> temp_map;
		for (const KeyValue<Variant, Variant> &kv_id : id_str_map) {
			StringName id = kv_id.key;
			temp_map[id] = kv_id.value;
		}

		translation_map[kv.key] = temp_map;
	}
}

Vector<String> TranslationPO::get_translated_message_list() const {
	Vector<String> msgs;
	for (const KeyValue<StringName, HashMap<StringName, Vector<StringName>>> &E : translation_map) {
		if (E.key != StringName()) {
			continue;
		}

		for (const KeyValue<StringName, Vector<StringName>> &E2 : E.value) {
			for (const StringName &E3 : E2.value) {
				msgs.push_back(E3);
			}
		}
	}

	return msgs;
}

Vector<String> TranslationPO::_get_message_list() const {
	List<StringName> msgs;
	get_message_list(&msgs);

	Vector<String> v;
	for (const StringName &E : msgs) {
		v.push_back(E);
	}

	return v;
}

int TranslationPO::_get_plural_index(int p_n) const {
	if (plural_root < 0) {
		return 0;
	}
	uint64_t result = 0;
	if (!_eval_plural(plural_root, p_n, result) || result >= INT32_MAX) {
		return -1;
	}
	return int(result);
}

static void _skip_plural_spaces(const char32_t *&r_src) {
	while (is_whitespace(*r_src)) {
		r_src++;
	}
}

int TranslationPO::_add_plural_node(PluralNode::Op p_op, int p_a, int p_b, int p_c) {
	if (plural_nodes.size() >= MAX_PLURAL_NODES) {
		return -1;
	}
	PluralNode node;
	node.op = p_op;
	node.args[0] = p_a;
	node.args[1] = p_b;
	node.args[2] = p_c;
	plural_nodes.push_back(node);
	return plural_nodes.size() - 1;
}

int TranslationPO::_parse_plural_conditional(const char32_t *&r_src, int p_depth) {
	if (p_depth > MAX_PLURAL_DEPTH) {
		return -1;
	}
	const int condition = _parse_plural_binary(r_src, 1, p_depth);
	if (condition < 0) {
		return -1;
	}
	_skip_plural_spaces(r_src);
	if (*r_src != '?') {
		return condition;
	}
	r_src++;
	const int if_true = _parse_plural_conditional(r_src, p_depth + 1);
	if (if_true < 0) {
		return -1;
	}
	_skip_plural_spaces(r_src);
	if (*r_src != ':') {
		return -1;
	}
	r_src++;
	const int if_false = _parse_plural_conditional(r_src, p_depth + 1);
	if (if_false < 0) {
		return -1;
	}
	return _add_plural_node(PluralNode::OP_CONDITIONAL, condition, if_true, if_false);
}

int TranslationPO::_parse_plural_binary(const char32_t *&r_src, int p_min_precedence, int p_depth) {
	struct BinaryOperator {
		char32_t token[2];
		int precedence;
		PluralNode::Op op;
	};
	// Two character tokens come first, so "<=" is not read as "<".
	static const BinaryOperator operators[] = {
		{ { '|', '|' }, 1, PluralNode::OP_OR },
		{ { '&', '&' }, 2, PluralNode::OP_AND },
		{ { '=', '=' }, 3, PluralNode::OP_EQUAL },
		{ { '!', '=' }, 3, PluralNode::OP_NOT_EQUAL },
		{ { '<', '=' }, 4, PluralNode::OP_LESS_EQUAL },
		{ { '>', '=' }, 4, PluralNode::OP_GREATER_EQUAL },
		{ { '<', 0 }, 4, PluralNode::OP_LESS },
		{ { '>', 0 }, 4, PluralNode::OP_GREATER },
		{ { '+', 0 }, 5, PluralNode::OP_ADD },
		{ { '-', 0 }, 5, PluralNode::OP_SUBTRACT },
		{ { '*', 0 }, 6, PluralNode::OP_MULTIPLY },
		{ { '/', 0 }, 6, PluralNode::OP_DIVIDE },
		{ { '%', 0 }, 6, PluralNode::OP_MODULO },
	};

	int left = _parse_plural_unary(r_src, p_depth);
	while (left >= 0) {
		_skip_plural_spaces(r_src);
		const BinaryOperator *found = nullptr;
		for (const BinaryOperator &E : operators) {
			if (r_src[0] == E.token[0] && (E.token[1] == 0 || r_src[1] == E.token[1])) {
				found = &E;
				break;
			}
		}
		if (!found || found->precedence < p_min_precedence) {
			break;
		}
		r_src += found->token[1] ? 2 : 1;
		const int right = _parse_plural_binary(r_src, found->precedence + 1, p_depth);
		if (right < 0) {
			return -1;
		}
		left = _add_plural_node(found->op, left, right);
	}
	return left;
}

int TranslationPO::_parse_plural_unary(const char32_t *&r_src, int p_depth) {
	if (p_depth > MAX_PLURAL_DEPTH) {
		return -1;
	}
	_skip_plural_spaces(r_src);
	if (*r_src == '!') {
		r_src++;
		const int operand = _parse_plural_unary(r_src, p_depth + 1);
		return operand < 0 ? -1 : _add_plural_node(PluralNode::OP_NOT, operand);
	}
	if (*r_src == '(') {
		r_src++;
		const int inner = _parse_plural_conditional(r_src, p_depth + 1);
		_skip_plural_spaces(r_src);
		if (inner < 0 || *r_src != ')') {
			return -1;
		}
		r_src++;
		return inner;
	}
	if (*r_src == 'n') {
		r_src++;
		return _add_plural_node(PluralNode::OP_N);
	}
	if (!is_digit(*r_src)) {
		return -1;
	}
	uint64_t number = 0;
	while (is_digit(*r_src)) {
		number = number * 10 + (*r_src - '0');
		if (number > UINT32_MAX) {
			return -1;
		}
		r_src++;
	}
	const int node = _add_plural_node(PluralNode::OP_NUMBER);
	if (node >= 0) {
		plural_nodes[node].number = uint32_t(number);
	}
	return node;
}

bool TranslationPO::_eval_plural(int p_node, uint64_t p_n, uint64_t &r_result) const {
	const PluralNode &node = plural_nodes[p_node];
	if (node.op == PluralNode::OP_NUMBER) {
		r_result = node.number;
		return true;
	}
	if (node.op == PluralNode::OP_N) {
		r_result = p_n;
		return true;
	}

	uint64_t a = 0;
	if (!_eval_plural(node.args[0], p_n, a)) {
		return false;
	}
	switch (node.op) {
		case PluralNode::OP_NOT:
			r_result = !a;
			return true;
		case PluralNode::OP_CONDITIONAL:
			return _eval_plural(node.args[a ? 1 : 2], p_n, r_result);
		case PluralNode::OP_AND:
			if (!a) {
				r_result = 0;
				return true;
			}
			break;
		case PluralNode::OP_OR:
			if (a) {
				r_result = 1;
				return true;
			}
			break;
		default:
			break;
	}

	uint64_t b = 0;
	if (!_eval_plural(node.args[1], p_n, b)) {
		return false;
	}
	switch (node.op) {
		case PluralNode::OP_MULTIPLY:
			r_result = a * b;
			break;
		case PluralNode::OP_DIVIDE:
		case PluralNode::OP_MODULO:
			if (b == 0) {
				return false;
			}
			r_result = node.op == PluralNode::OP_DIVIDE ? a / b : a % b;
			break;
		case PluralNode::OP_ADD:
			r_result = a + b;
			break;
		case PluralNode::OP_SUBTRACT:
			r_result = a - b;
			break;
		case PluralNode::OP_LESS:
			r_result = a < b;
			break;
		case PluralNode::OP_LESS_EQUAL:
			r_result = a <= b;
			break;
		case PluralNode::OP_GREATER:
			r_result = a > b;
			break;
		case PluralNode::OP_GREATER_EQUAL:
			r_result = a >= b;
			break;
		case PluralNode::OP_EQUAL:
			r_result = a == b;
			break;
		case PluralNode::OP_NOT_EQUAL:
			r_result = a != b;
			break;
		case PluralNode::OP_AND:
		case PluralNode::OP_OR:
			r_result = b != 0;
			break;
		default:
			return false;
	}
	return true;
}

void TranslationPO::set_plural_rule(const String &p_plural_rule) {
	int first_semi_col = p_plural_rule.find_char(';');
	plural_forms = p_plural_rule.substr(p_plural_rule.find_char('=') + 1, first_semi_col - (p_plural_rule.find_char('=') + 1)).to_int();

	int expression_start = p_plural_rule.find_char('=', first_semi_col) + 1;
	int second_semi_col = p_plural_rule.rfind_char(';');
	plural_rule = p_plural_rule.substr(expression_start, second_semi_col - expression_start).strip_edges();

	plural_nodes.clear();
	const char32_t *src = plural_rule.get_data();
	plural_root = _parse_plural_conditional(src, 0);
	_skip_plural_spaces(src);
	if (plural_root < 0 || *src != 0) {
		plural_nodes.clear();
		plural_root = -1;
		ERR_FAIL_MSG(vformat("Invalid plural rule \"%s\". The first plural form will always be used.", plural_rule));
	}
}

void TranslationPO::add_message(const StringName &p_src_text, const StringName &p_xlated_text, const StringName &p_context) {
	HashMap<StringName, Vector<StringName>> &map_id_str = translation_map[p_context];

	if (map_id_str.has(p_src_text)) {
		WARN_PRINT(vformat("Double translations for \"%s\" under the same context \"%s\" for locale \"%s\".\nThere should only be one unique translation for a given string under the same context.", String(p_src_text), String(p_context), get_locale()));
		map_id_str[p_src_text].set(0, p_xlated_text);
	} else {
		map_id_str[p_src_text].push_back(p_xlated_text);
	}
}

void TranslationPO::add_plural_message(const StringName &p_src_text, const Vector<String> &p_plural_xlated_texts, const StringName &p_context) {
	ERR_FAIL_COND_MSG(p_plural_xlated_texts.size() != plural_forms, vformat("Trying to add plural texts that don't match the required number of plural forms for locale \"%s\".", get_locale()));

	HashMap<StringName, Vector<StringName>> &map_id_str = translation_map[p_context];

	if (map_id_str.has(p_src_text)) {
		WARN_PRINT(vformat("Double translations for \"%s\" under the same context \"%s\" for locale %s.\nThere should only be one unique translation for a given string under the same context.", p_src_text, p_context, get_locale()));
		map_id_str[p_src_text].clear();
	}

	for (int i = 0; i < p_plural_xlated_texts.size(); i++) {
		map_id_str[p_src_text].push_back(p_plural_xlated_texts[i]);
	}
}

int TranslationPO::get_plural_forms() const {
	return plural_forms;
}

String TranslationPO::get_plural_rule() const {
	return plural_rule;
}

StringName TranslationPO::get_message(const StringName &p_src_text, const StringName &p_context) const {
	if (!translation_map.has(p_context) || !translation_map[p_context].has(p_src_text)) {
		return StringName();
	}
	ERR_FAIL_COND_V_MSG(translation_map[p_context][p_src_text].is_empty(), StringName(), vformat("Source text \"%s\" is registered but doesn't have a translation. Please report this bug.", String(p_src_text)));

	return translation_map[p_context][p_src_text][0];
}

StringName TranslationPO::get_plural_message(const StringName &p_src_text, const StringName &p_plural_text, int p_n, const StringName &p_context) const {
	ERR_FAIL_COND_V_MSG(p_n < 0, StringName(), "N passed into translation to get a plural message should not be negative. For negative numbers, use singular translation please. Search \"gettext PO Plural Forms\" online for the documentation on translating negative numbers.");

	// If the query is the same as last time, return the cached result.
	if (p_n == last_plural_n && p_context == last_plural_context && p_src_text == last_plural_key) {
		return translation_map[p_context][p_src_text][last_plural_mapped_index];
	}

	if (!translation_map.has(p_context) || !translation_map[p_context].has(p_src_text)) {
		return StringName();
	}
	ERR_FAIL_COND_V_MSG(translation_map[p_context][p_src_text].is_empty(), StringName(), vformat("Source text \"%s\" is registered but doesn't have a translation. Please report this bug.", String(p_src_text)));

	int plural_index = _get_plural_index(p_n);
	ERR_FAIL_COND_V_MSG(plural_index < 0 || translation_map[p_context][p_src_text].size() < plural_index + 1, StringName(), "Plural index returned or number of plural translations is not valid. Please report this bug.");

	// Cache result so that if the next entry is the same, we can return directly.
	// _get_plural_index(p_n) can get very costly, especially when evaluating long plural-rule (Arabic)
	last_plural_key = p_src_text;
	last_plural_context = p_context;
	last_plural_n = p_n;
	last_plural_mapped_index = plural_index;

	return translation_map[p_context][p_src_text][plural_index];
}

void TranslationPO::erase_message(const StringName &p_src_text, const StringName &p_context) {
	if (!translation_map.has(p_context)) {
		return;
	}

	translation_map[p_context].erase(p_src_text);
}

void TranslationPO::get_message_list(List<StringName> *r_messages) const {
	for (const KeyValue<StringName, HashMap<StringName, Vector<StringName>>> &E : translation_map) {
		if (E.key != StringName()) {
			continue;
		}

		for (const KeyValue<StringName, Vector<StringName>> &E2 : E.value) {
			r_messages->push_back(E2.key);
		}
	}
}

int TranslationPO::get_message_count() const {
	int count = 0;

	for (const KeyValue<StringName, HashMap<StringName, Vector<StringName>>> &E : translation_map) {
		count += E.value.size();
	}

	return count;
}

void TranslationPO::_bind_methods() {
	ClassDB::bind_method(D_METHOD("get_plural_forms"), &TranslationPO::get_plural_forms);
	ClassDB::bind_method(D_METHOD("get_plural_rule"), &TranslationPO::get_plural_rule);
}
