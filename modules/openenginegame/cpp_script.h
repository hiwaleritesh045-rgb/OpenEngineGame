/**************************************************************************/
/*  cpp_script.h                                                          */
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

#include "sdk/openenginegame_abi.h"

class CppScriptInstance;

struct CppScriptMethodBinding {
	StringName name;
	OEGMethodCallback callback = nullptr;
	int argument_count = 0;
	Variant::Type return_type = Variant::NIL;
};

struct CppScriptPropertyBinding {
	StringName name;
	Variant::Type type = Variant::NIL;
	OEGPropertyGetCallback get = nullptr;
	OEGPropertySetCallback set = nullptr;
};

struct CppScriptSignalBinding {
	StringName name;
	int argument_count = 0;
};

class CppScript : public Script {
	GDCLASS(CppScript, Script);

public:
	using CreateFunc = void *(*)(const OEGHostAPI *, OEGObject *);
	using DestroyFunc = void (*)(void *);
	using InfoFunc = OEGScriptInfo *(*)();

private:
	String source_code;
	String library_path;
	String compile_error;

	void *library_handle = nullptr;
	OEGScriptInfo *info = nullptr;
	CreateFunc create_func = nullptr;
	DestroyFunc destroy_func = nullptr;

	StringName class_name;
	StringName base_type;
	bool valid = false;
	bool tool_script = false;

	Vector<CppScriptMethodBinding> methods;
	Vector<CppScriptPropertyBinding> properties;
	Vector<CppScriptSignalBinding> signals;
	OEGScriptCallbacks callbacks;

#ifdef TOOLS_ENABLED
	HashSet<PlaceHolderScriptInstance *> placeholders;
#endif

	bool _apply_metadata(OEGScriptInfo *p_info, String &r_error);
	void _clear_metadata();

protected:
	static void _bind_methods() {}

#ifdef TOOLS_ENABLED
	virtual void _placeholder_erased(PlaceHolderScriptInstance *p_placeholder) override;
#endif

public:
	CppScript();
	~CppScript();

	Error load_from_path(const String &p_path, bool p_compile = true);
	Error reload_from_source(const String &p_source, bool p_compile = true);

	const String &get_compile_error() const { return compile_error; }
	const String &get_library_path() const { return library_path; }
	const Vector<CppScriptMethodBinding> &get_method_bindings() const { return methods; }
	const Vector<CppScriptPropertyBinding> &get_property_bindings() const { return properties; }
	const Vector<CppScriptSignalBinding> &get_signal_bindings() const { return signals; }
	const OEGScriptCallbacks &get_callbacks() const { return callbacks; }
	CreateFunc get_create_func() const { return create_func; }
	DestroyFunc get_destroy_func() const { return destroy_func; }

	virtual void reload_from_file() override;

	virtual bool can_instantiate() const override;
	virtual Ref<Script> get_base_script() const override;
	virtual StringName get_global_name() const override;
	virtual bool inherits_script(const Ref<Script> &p_script) const override;
	virtual StringName get_instance_base_type() const override;
	virtual ScriptInstance *instance_create(Object *p_this) override;
	virtual PlaceHolderScriptInstance *placeholder_instance_create(Object *p_this) override;

	virtual bool has_source_code() const override;
	virtual String get_source_code() const override;
	virtual void set_source_code(const String &p_code) override;
	virtual Error reload(bool p_keep_state = false) override;

#ifdef TOOLS_ENABLED
	virtual StringName get_doc_class_name() const override;
	virtual Vector<DocData::ClassDoc> get_documentation() const override;
	virtual String get_class_icon_path() const override;
#endif

	virtual bool has_method(const StringName &p_method) const override;
	virtual MethodInfo get_method_info(const StringName &p_method) const override;

	virtual bool is_tool() const override;
	virtual bool is_script_valid() const override;
	virtual bool is_abstract() const override;

	virtual ScriptLanguage *get_language() const override;

	virtual bool has_script_signal(const StringName &p_signal) const override;
	virtual void get_script_signal_list(List<MethodInfo> *r_signals) const override;

	virtual bool get_property_default_value(const StringName &p_property, Variant &r_value) const override;

	virtual void get_script_method_list(List<MethodInfo> *p_list) const override;
	virtual void get_script_property_list(List<PropertyInfo> *p_list) const override;

	virtual const Variant get_rpc_config() const override;
};
