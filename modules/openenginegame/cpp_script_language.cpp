/**************************************************************************/
/*  cpp_script_language.cpp                                               */
/**************************************************************************/
/*                         This file is part of:                          */
/*                            OPENENGINEGAME                              */
/*                                                                        */
/* Copyright (c) 2026 OpenEngineGame contributors.                        */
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

#include "cpp_script_language.h"

#include "cpp_script.h"

#include "core/io/file_access.h"
#include "core/string/char_utils.h"

CppScriptLanguage *CppScriptLanguage::singleton = nullptr;

CppScriptLanguage::CppScriptLanguage() {
	ERR_FAIL_COND(singleton != nullptr);
	singleton = this;
}

CppScriptLanguage::~CppScriptLanguage() {
	if (singleton == this) {
		singleton = nullptr;
	}
}

String CppScriptLanguage::get_name() const {
	return "OpenEngineGame C++";
}

void CppScriptLanguage::init() {
}

String CppScriptLanguage::get_type() const {
	return "CppScript";
}

String CppScriptLanguage::get_extension() const {
	return "cpp";
}

void CppScriptLanguage::finish() {
}

Vector<String> CppScriptLanguage::get_reserved_words() const {
	static const Vector<String> words = {
		"alignas", "alignof", "and", "and_eq", "asm", "auto", "bitand", "bitor", "bool", "break",
		"case", "catch", "char", "char8_t", "char16_t", "char32_t", "class", "compl", "concept", "const",
		"consteval", "constexpr", "constinit", "const_cast", "continue", "co_await", "co_return", "co_yield", "decltype", "default",
		"delete", "do", "double", "dynamic_cast", "else", "enum", "explicit", "export", "extern", "false",
		"float", "for", "friend", "goto", "if", "inline", "int", "long", "mutable", "namespace",
		"new", "noexcept", "not", "not_eq", "nullptr", "operator", "or", "or_eq", "private", "protected",
		"public", "register", "reinterpret_cast", "requires", "return", "short", "signed", "sizeof", "static", "static_assert",
		"static_cast", "struct", "switch", "template", "this", "thread_local", "throw", "true", "try", "typedef",
		"typeid", "typename", "union", "unsigned", "using", "virtual", "void", "volatile", "wchar_t", "while",
		"xor", "xor_eq",
	};
	return words;
}

bool CppScriptLanguage::is_control_flow_keyword(const String &p_string) const {
	return p_string == "break" || p_string == "case" || p_string == "continue" || p_string == "default" ||
			p_string == "do" || p_string == "else" || p_string == "for" || p_string == "goto" ||
			p_string == "if" || p_string == "return" || p_string == "switch" || p_string == "throw" ||
			p_string == "try" || p_string == "while";
}

Vector<String> CppScriptLanguage::get_comment_delimiters() const {
	static const Vector<String> delimiters = {
		"//",
		"/* */",
	};
	return delimiters;
}

Vector<String> CppScriptLanguage::get_doc_comment_delimiters() const {
	static const Vector<String> delimiters = {
		"///",
		"/** */",
	};
	return delimiters;
}

Vector<String> CppScriptLanguage::get_string_delimiters() const {
	static const Vector<String> delimiters = {
		"\" \"",
		"' '",
	};
	return delimiters;
}

bool CppScriptLanguage::supports_builtin_mode() const {
	return false;
}

Ref<Script> CppScriptLanguage::make_template(const String &p_template, const String &p_class_name, const String &p_base_class_name) const {
	String class_name = p_class_name.is_empty() ? "MyScript" : p_class_name;
	String base_name = p_base_class_name.is_empty() ? "Node" : p_base_class_name;

	String source = vformat(
			"#include <openenginegame_sdk.hpp>\n"
			"\n"
			"using oeg::%s;\n"
			"\n"
			"class %s : public %s {\n"
			"\tGDCLASS(%s, %s)\n"
			"\n"
			"public:\n"
			"\tvoid _ready() override {\n"
			"\t\toeg::log_info(\"%s ready\");\n"
			"\t}\n"
			"};\n"
			"\n"
			"OPENENGINEGAME_SCRIPT(%s)\n",
			base_name, class_name, base_name, class_name, base_name, class_name, class_name);

	Ref<CppScript> script;
	script.instantiate();
	script->set_source_code(source);
	return script;
}

String CppScriptLanguage::make_function(const String &p_class, const String &p_name, const PackedStringArray &p_args) const {
	String args;
	for (int i = 0; i < p_args.size(); i++) {
		if (i > 0) {
			args += ", ";
		}
		args += "double " + p_args[i];
	}
	return vformat("void %s(%s) {\n\t// %s\n}\n", p_name, args, p_class);
}

void CppScriptLanguage::add_global_constant(const StringName &p_variable, const Variant &p_value) {
}

String CppScriptLanguage::debug_get_error() const {
	return String();
}

int CppScriptLanguage::debug_get_stack_level_count() const {
	return 0;
}

int CppScriptLanguage::debug_get_stack_level_line(int p_level) const {
	return -1;
}

String CppScriptLanguage::debug_get_stack_level_function(int p_level) const {
	return String();
}

String CppScriptLanguage::debug_get_stack_level_source(int p_level) const {
	return String();
}

void CppScriptLanguage::debug_get_stack_level_locals(int p_level, List<String> *r_locals, List<Variant> *r_values, int p_max_subitems, int p_max_depth) {
}

void CppScriptLanguage::debug_get_stack_level_members(int p_level, List<String> *r_members, List<Variant> *r_values, int p_max_subitems, int p_max_depth) {
}

void CppScriptLanguage::debug_get_globals(List<String> *r_globals, List<Variant> *r_values, int p_max_subitems, int p_max_depth) {
}

String CppScriptLanguage::debug_parse_stack_level_expression(int p_level, const String &p_expression, int p_max_subitems, int p_max_depth) {
	return String();
}

void CppScriptLanguage::reload_all_scripts() {
	Vector<Ref<CppScript>> scripts;
	for (CppScript *script : tracked_scripts) {
		if (script && script->get_path().is_resource_file()) {
			scripts.push_back(Ref<CppScript>(script));
		}
	}
	for (const Ref<CppScript> &script : scripts) {
		script->reload(true);
	}
}

void CppScriptLanguage::reload_scripts(const Array &p_scripts) {
	HashSet<String> paths;
	for (int i = 0; i < p_scripts.size(); i++) {
		Ref<Script> script = p_scripts[i];
		if (script.is_valid()) {
			paths.insert(script->get_path());
		}
	}
	if (paths.is_empty()) {
		return;
	}
	Vector<Ref<CppScript>> scripts;
	for (CppScript *script : tracked_scripts) {
		if (script && paths.has(script->get_path())) {
			scripts.push_back(Ref<CppScript>(script));
		}
	}
	for (const Ref<CppScript> &script : scripts) {
		script->reload(true);
	}
}

void CppScriptLanguage::reload_tool_script(const Ref<Script> &p_script) {
	Ref<CppScript> script = p_script;
	if (script.is_valid()) {
		script->reload(true);
	}
}

void CppScriptLanguage::get_public_functions(List<MethodInfo> *r_functions) const {
}

void CppScriptLanguage::get_public_constants(List<Pair<String, Variant>> *r_constants) const {
}

void CppScriptLanguage::get_public_annotations(List<MethodInfo> *r_annotations) const {
}

void CppScriptLanguage::profiling_start() {
}

void CppScriptLanguage::profiling_stop() {
}

void CppScriptLanguage::profiling_set_save_native_calls(bool p_enable) {
}

int CppScriptLanguage::profiling_get_accumulated_data(ProfilingInfo *r_info_arr, int p_info_max) {
	return 0;
}

int CppScriptLanguage::profiling_get_frame_data(ProfilingInfo *r_info_arr, int p_info_max) {
	return 0;
}

bool CppScriptLanguage::handles_global_class_type(const String &p_type) const {
	return p_type == "CppScript";
}

static String _extract_identifier(const String &p_source, int p_from) {
	int begin = p_from;
	while (begin < p_source.length() && !is_ascii_identifier_char(p_source[begin])) {
		begin++;
	}
	int end = begin;
	while (end < p_source.length() && is_ascii_identifier_char(p_source[end])) {
		end++;
	}
	return p_source.substr(begin, end - begin);
}

String CppScriptLanguage::get_global_class_name(const String &p_path, String *r_base_type, String *r_icon_path, bool *r_is_abstract, bool *r_is_tool) const {
	if (r_icon_path) {
		*r_icon_path = String();
	}
	if (r_is_abstract) {
		*r_is_abstract = false;
	}
	if (r_is_tool) {
		*r_is_tool = false;
	}
	if (r_base_type) {
		*r_base_type = String();
	}

	Error err = OK;
	const String source = FileAccess::get_file_as_string(p_path, &err);
	if (err != OK) {
		return String();
	}

	int macro = source.find("OPENENGINEGAME_SCRIPT(");
	if (macro < 0) {
		return String();
	}
	const String class_name = _extract_identifier(source, macro + String("OPENENGINEGAME_SCRIPT(").length());
	if (class_name.is_empty()) {
		return String();
	}

	if (r_base_type) {
		int class_pos = source.find("class " + class_name);
		if (class_pos >= 0) {
			int colon = source.find(":", class_pos);
			if (colon >= 0) {
				int public_pos = source.find("public", colon);
				if (public_pos >= 0) {
					String base = _extract_identifier(source, public_pos + String("public").length());
					int namespace_sep = base.rfind("::");
					if (namespace_sep >= 0) {
						base = base.substr(namespace_sep + 2);
					}
					*r_base_type = base;
				}
			}
		}
	}

	return class_name;
}
