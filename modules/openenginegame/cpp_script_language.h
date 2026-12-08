/**************************************************************************/
/*  cpp_script_language.h                                                 */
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

#pragma once

#include "core/object/script_language.h"
#include "core/templates/hash_set.h"

#ifdef TOOLS_ENABLED
#include "core/object/editor_language.h"
#endif

class CppScript;

class CppScriptLanguage : public ScriptLanguage {
	static CppScriptLanguage *singleton;

	HashSet<CppScript *> tracked_scripts;

#ifdef TOOLS_ENABLED
	EditorLanguage editor_language;
#endif

public:
	static CppScriptLanguage *get_singleton() { return singleton; }

	void track_script(CppScript *p_script) { tracked_scripts.insert(p_script); }
	void untrack_script(CppScript *p_script) { tracked_scripts.erase(p_script); }

	CppScriptLanguage();
	~CppScriptLanguage();

	virtual String get_name() const override;

	virtual void init() override;
	virtual String get_type() const override;
	virtual String get_extension() const override;
	virtual void finish() override;

#ifdef TOOLS_ENABLED
	virtual EditorLanguage *get_editor_language() override { return &editor_language; }
#endif

	virtual Vector<String> get_reserved_words() const override;
	virtual bool is_control_flow_keyword(const String &p_string) const override;
	virtual Vector<String> get_comment_delimiters() const override;
	virtual Vector<String> get_doc_comment_delimiters() const override;
	virtual Vector<String> get_string_delimiters() const override;
	virtual bool supports_builtin_mode() const override;
	virtual Ref<Script> make_template(const String &p_template, const String &p_class_name, const String &p_base_class_name) const override;
	virtual String make_function(const String &p_class, const String &p_name, const PackedStringArray &p_args) const override;

	virtual void add_global_constant(const StringName &p_variable, const Variant &p_value) override;

	virtual String debug_get_error() const override;
	virtual int debug_get_stack_level_count() const override;
	virtual int debug_get_stack_level_line(int p_level) const override;
	virtual String debug_get_stack_level_function(int p_level) const override;
	virtual String debug_get_stack_level_source(int p_level) const override;
	virtual void debug_get_stack_level_locals(int p_level, List<String> *r_locals, List<Variant> *r_values, int p_max_subitems = -1, int p_max_depth = -1) override;
	virtual void debug_get_stack_level_members(int p_level, List<String> *r_members, List<Variant> *r_values, int p_max_subitems = -1, int p_max_depth = -1) override;
	virtual void debug_get_globals(List<String> *r_globals, List<Variant> *r_values, int p_max_subitems = -1, int p_max_depth = -1) override;
	virtual String debug_parse_stack_level_expression(int p_level, const String &p_expression, int p_max_subitems = -1, int p_max_depth = -1) override;

	virtual void reload_all_scripts() override;
	virtual void reload_scripts(const Array &p_scripts) override;
	virtual void reload_tool_script(const Ref<Script> &p_script) override;

	virtual void get_public_functions(List<MethodInfo> *r_functions) const override;
	virtual void get_public_constants(List<Pair<String, Variant>> *r_constants) const override;
	virtual void get_public_annotations(List<MethodInfo> *r_annotations) const override;

	virtual void profiling_start() override;
	virtual void profiling_stop() override;
	virtual void profiling_set_save_native_calls(bool p_enable) override;
	virtual int profiling_get_accumulated_data(ProfilingInfo *r_info_arr, int p_info_max) override;
	virtual int profiling_get_frame_data(ProfilingInfo *r_info_arr, int p_info_max) override;

	virtual bool handles_global_class_type(const String &p_type) const override;
	virtual String get_global_class_name(const String &p_path, String *r_base_type = nullptr, String *r_icon_path = nullptr, bool *r_is_abstract = nullptr, bool *r_is_tool = nullptr) const override;
};
