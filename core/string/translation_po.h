/**************************************************************************/
/*  translation_po.h                                                      */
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

/**
 * @file translation_po.h
 *
 * [Add any documentation that applies to the entire file here!]
 */

//#define DEBUG_TRANSLATION_PO

#include "core/string/translation.h"
#include "core/templates/local_vector.h"

class TranslationPO : public Translation {
	GDCLASS(TranslationPO, Translation);

	/// TLDR: Maps context to a list of source strings and translated strings. In PO terms, maps msgctxt to a list of msgid and msgstr.
	/// The first key corresponds to context, and the second key (of the contained HashMap) corresponds to source string.
	/// The value Vector<StringName> in the second map stores the translated strings. Index 0, 1, 2 matches msgstr[0], msgstr[1], msgstr[2]... in the case of plurals.
	/// Otherwise index 0 matches to msgstr in a singular translation.
	/// Strings without context have "" as first key.
	HashMap<StringName, HashMap<StringName, Vector<StringName>>> translation_map;

	int plural_forms = 0; ///< 0 means no "Plural-Forms" is given in the PO header file. The min for all languages is 1.
	String plural_rule;

	/// The plural rule comes from the translation file, so it is only ever parsed as a gettext plural expression.
	struct PluralNode {
		enum Op {
			OP_NUMBER,
			OP_N,
			OP_NOT,
			OP_MULTIPLY,
			OP_DIVIDE,
			OP_MODULO,
			OP_ADD,
			OP_SUBTRACT,
			OP_LESS,
			OP_LESS_EQUAL,
			OP_GREATER,
			OP_GREATER_EQUAL,
			OP_EQUAL,
			OP_NOT_EQUAL,
			OP_AND,
			OP_OR,
			OP_CONDITIONAL,
		};
		Op op = OP_NUMBER;
		uint32_t number = 0;
		int args[3] = { -1, -1, -1 };
	};
	static constexpr int MAX_PLURAL_DEPTH = 64;
	static constexpr uint32_t MAX_PLURAL_NODES = 1024;

	LocalVector<PluralNode> plural_nodes;
	int plural_root = -1; ///< -1 means there is no valid plural rule.

	mutable StringName last_plural_key;
	mutable StringName last_plural_context;
	mutable int last_plural_n = -1; ///< Set it to an impossible value at the beginning.
	mutable int last_plural_mapped_index = 0;

	/// Some examples of p_plural_rule passed in can have the form:
	/// "n==0 ? 0 : n==1 ? 1 : n==2 ? 2 : n%100>=3 && n%100<=10 ? 3 : n%100>=11 && n%100<=99 ? 4 : 5" (Arabic)
	/// "n >= 2" (French) // When evaluating the last, especially careful with this one.
	/// "n != 1" (English)
	int _add_plural_node(PluralNode::Op p_op, int p_a = -1, int p_b = -1, int p_c = -1);
	int _parse_plural_conditional(const char32_t *&r_src, int p_depth);
	int _parse_plural_binary(const char32_t *&r_src, int p_min_precedence, int p_depth);
	int _parse_plural_unary(const char32_t *&r_src, int p_depth);
	bool _eval_plural(int p_node, uint64_t p_n, uint64_t &r_result) const;
	int _get_plural_index(int p_n) const; ///< Get a number between [0;number of plural forms).

	Vector<String> _get_message_list() const override; ///< @return All keys in translation_map.
	Dictionary _get_messages() const override; ///< @return translation_map as a Dictionary.
	void _set_messages(const Dictionary &p_messages) override; ///< Construct translation_map from a Dictionary.

protected:
	static void _bind_methods();

public:
	Vector<String> get_translated_message_list() const override;
	/// OptimizedTranslation uses this function to get the list of msgid.
	/// Return all the keys of translation_map under "" context.
	void get_message_list(List<StringName> *r_messages) const override;
	int get_message_count() const override;
	void add_message(const StringName &p_src_text, const StringName &p_xlated_text, const StringName &p_context = "") override;
	void add_plural_message(const StringName &p_src_text, const Vector<String> &p_plural_xlated_texts, const StringName &p_context = "") override;
	StringName get_message(const StringName &p_src_text, const StringName &p_context = "") const override;
	StringName get_plural_message(const StringName &p_src_text, const StringName &p_plural_text, int p_n, const StringName &p_context = "") const override;
	void erase_message(const StringName &p_src_text, const StringName &p_context = "") override;

	/// Set plural_forms and plural_rule.
	/// p_plural_rule passed in has the form "Plural-Forms: nplurals=2; plural=(n >= 2);".
	void set_plural_rule(const String &p_plural_rule);
	int get_plural_forms() const;
	String get_plural_rule() const;

#ifdef DEBUG_TRANSLATION_PO
	void print_translation_map();
#endif

	TranslationPO() {}
};
