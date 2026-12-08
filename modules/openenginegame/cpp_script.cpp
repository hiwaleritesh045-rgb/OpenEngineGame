/**************************************************************************/
/*  cpp_script.cpp                                                        */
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

#include "cpp_script.h"

#include "cpp_script_compiler.h"
#include "cpp_script_instance.h"
#include "cpp_script_language.h"

#include "core/io/file_access.h"
#include "core/object/class_db.h"

static Variant::Type _oeg_type_to_variant(int32_t p_type) {
	switch (p_type) {
		case OEG_VALUE_BOOL:
			return Variant::BOOL;
		case OEG_VALUE_INT:
			return Variant::INT;
		case OEG_VALUE_DOUBLE:
			return Variant::FLOAT;
		case OEG_VALUE_STRING:
			return Variant::STRING;
		case OEG_VALUE_VECTOR2:
			return Variant::VECTOR2;
		case OEG_VALUE_VECTOR3:
			return Variant::VECTOR3;
		case OEG_VALUE_OBJECT:
			return Variant::OBJECT;
		case OEG_VALUE_NODE_PATH:
			return Variant::NODE_PATH;
		case OEG_VALUE_CALLABLE:
			return Variant::CALLABLE;
		default:
			return Variant::NIL;
	}
}

CppScript::CppScript() {
	if (CppScriptLanguage::get_singleton()) {
		CppScriptLanguage::get_singleton()->track_script(this);
	}
}

CppScript::~CppScript() {
	if (CppScriptLanguage::get_singleton()) {
		CppScriptLanguage::get_singleton()->untrack_script(this);
	}
	// Shared libraries are intentionally kept loaded. Existing script instances
	// may still be executing callbacks from an older revision of the same file.
}

void CppScript::_clear_metadata() {
	methods.clear();
	properties.clear();
	signals.clear();
	class_name = StringName();
	base_type = StringName();
	callbacks = OEGScriptCallbacks();
	valid = false;
	tool_script = false;
}

bool CppScript::_apply_metadata(OEGScriptInfo *p_info, String &r_error) {
	if (!p_info) {
		r_error = "Missing script metadata.";
		return false;
	}

	_clear_metadata();
	callbacks = p_info->callbacks;

	for (uint32_t i = 0; i < p_info->method_count; i++) {
		const OEGMethodInfo &src = p_info->methods[i];
		if (!src.name || src.name[0] == '\0' || !src.invoke) {
			continue;
		}
		CppScriptMethodBinding method;
		method.name = StringName(String::utf8(src.name));
		method.callback = src.invoke;
		method.argument_count = src.argument_count;
		method.return_type = _oeg_type_to_variant(src.return_type);
		methods.push_back(method);
	}

	for (uint32_t i = 0; i < p_info->property_count; i++) {
		const OEGPropertyInfo &src = p_info->properties[i];
		if (!src.name || src.name[0] == '\0' || !src.get || !src.set) {
			continue;
		}
		CppScriptPropertyBinding property;
		property.name = StringName(String::utf8(src.name));
		property.type = _oeg_type_to_variant(src.type);
		property.get = src.get;
		property.set = src.set;
		properties.push_back(property);
	}

	for (uint32_t i = 0; i < p_info->signal_count; i++) {
		const OEGSignalInfo &src = p_info->signals[i];
		if (!src.name || src.name[0] == '\0') {
			continue;
		}
		CppScriptSignalBinding signal;
		signal.name = StringName(String::utf8(src.name));
		signal.argument_count = src.argument_count;
		signals.push_back(signal);
	}

	class_name = StringName(String::utf8(p_info->class_name));
	base_type = StringName(String::utf8(p_info->base_type));
	tool_script = (p_info->flags & 1) != 0;
	valid = true;
	return true;
}

Error CppScript::load_from_path(const String &p_path, bool p_compile) {
	Error read_error = OK;
	String source = FileAccess::get_file_as_string(p_path, &read_error);
	if (read_error != OK) {
		compile_error = vformat("Cannot read C++ script '%s' (error %d).", p_path, (int)read_error);
		return read_error;
	}
	source_code = source;
	compile_error = String();
	if (!p_compile) {
		return OK;
	}
	return reload(false);
}

Error CppScript::reload_from_source(const String &p_source, bool p_compile) {
	source_code = p_source;
	if (!p_compile) {
		return OK;
	}
	return reload(false);
}

Error CppScript::reload(bool p_keep_state) {
	(void)p_keep_state;
	if (source_code.is_empty()) {
		compile_error = "C++ script source is empty.";
		valid = false;
		return ERR_INVALID_DATA;
	}

	CppCompileResult result;
	Error err = CppScriptCompiler::compile_and_load(get_path(), source_code, result);
	if (err != OK) {
		_clear_metadata();
		compile_error = result.error;
		valid = false;
		ERR_PRINT(vformat("OpenEngineGame C++ compile failed for '%s': %s", get_path(), compile_error));
		return err;
	}

	library_path = result.library_path;
	library_handle = result.library_handle;
	create_func = result.create_func;
	destroy_func = result.destroy_func;
	info = result.info;
	compile_error = String();

	String metadata_error;
	if (!_apply_metadata(result.info, metadata_error)) {
		valid = false;
		compile_error = metadata_error;
		ERR_PRINT(vformat("OpenEngineGame C++ metadata error for '%s': %s", get_path(), metadata_error));
		return ERR_INVALID_DATA;
	}

	emit_changed();
	return OK;
}

void CppScript::reload_from_file() {
	reload(true);
}

bool CppScript::can_instantiate() const {
	return valid && create_func && destroy_func && !base_type.is_empty() && ClassDB::class_exists(base_type);
}

Ref<Script> CppScript::get_base_script() const {
	return Ref<Script>();
}

StringName CppScript::get_global_name() const {
	return class_name;
}

bool CppScript::inherits_script(const Ref<Script> &p_script) const {
	if (p_script.is_null()) {
		return false;
	}
	if (p_script.ptr() == this) {
		return true;
	}
	return !get_path().is_empty() && p_script->get_path() == get_path();
}

StringName CppScript::get_instance_base_type() const {
	return base_type.is_empty() ? StringName("Object") : base_type;
}

ScriptInstance *CppScript::instance_create(Object *p_this) {
	if (!can_instantiate()) {
		return nullptr;
	}
	return memnew(CppScriptInstance(this, p_this));
}

PlaceHolderScriptInstance *CppScript::placeholder_instance_create(Object *p_this) {
#ifdef TOOLS_ENABLED
	PlaceHolderScriptInstance *placeholder = memnew(PlaceHolderScriptInstance(CppScriptLanguage::get_singleton(), Ref<Script>(this), p_this));
	List<PropertyInfo> property_list;
	get_script_property_list(&property_list);
	HashMap<StringName, Variant> values;
	placeholder->update(property_list, values);
	placeholders.insert(placeholder);
	return placeholder;
#else
	return nullptr;
#endif
}

#ifdef TOOLS_ENABLED
void CppScript::_placeholder_erased(PlaceHolderScriptInstance *p_placeholder) {
	placeholders.erase(p_placeholder);
}
#endif

bool CppScript::has_source_code() const {
	return !source_code.is_empty();
}

String CppScript::get_source_code() const {
	return source_code;
}

void CppScript::set_source_code(const String &p_code) {
	source_code = p_code;
}

#ifdef TOOLS_ENABLED
StringName CppScript::get_doc_class_name() const {
	return class_name;
}

Vector<DocData::ClassDoc> CppScript::get_documentation() const {
	return Vector<DocData::ClassDoc>();
}

String CppScript::get_class_icon_path() const {
	return String();
}
#endif

static bool _has_virtual_method(const OEGScriptCallbacks &p_callbacks, const StringName &p_method, int *r_argument_count = nullptr, Variant::Type *r_return_type = nullptr) {
	if (p_method == StringName("_ready") && p_callbacks.ready) {
		if (r_argument_count) {
			*r_argument_count = 0;
		}
		if (r_return_type) {
			*r_return_type = Variant::NIL;
		}
		return true;
	}
	if (p_method == StringName("_enter_tree") && p_callbacks.enter_tree) {
		if (r_argument_count) {
			*r_argument_count = 0;
		}
		if (r_return_type) {
			*r_return_type = Variant::NIL;
		}
		return true;
	}
	if (p_method == StringName("_exit_tree") && p_callbacks.exit_tree) {
		if (r_argument_count) {
			*r_argument_count = 0;
		}
		if (r_return_type) {
			*r_return_type = Variant::NIL;
		}
		return true;
	}
	if (p_method == StringName("_process") && p_callbacks.process) {
		if (r_argument_count) {
			*r_argument_count = 1;
		}
		if (r_return_type) {
			*r_return_type = Variant::NIL;
		}
		return true;
	}
	if (p_method == StringName("_physics_process") && p_callbacks.physics_process) {
		if (r_argument_count) {
			*r_argument_count = 1;
		}
		if (r_return_type) {
			*r_return_type = Variant::NIL;
		}
		return true;
	}
	if (p_method == StringName("_notification") && p_callbacks.notification) {
		if (r_argument_count) {
			*r_argument_count = 1;
		}
		if (r_return_type) {
			*r_return_type = Variant::NIL;
		}
		return true;
	}
	return false;
}

bool CppScript::has_method(const StringName &p_method) const {
	if (_has_virtual_method(callbacks, p_method)) {
		return true;
	}
	for (const CppScriptMethodBinding &method : methods) {
		if (method.name == p_method) {
			return true;
		}
	}
	return false;
}

MethodInfo CppScript::get_method_info(const StringName &p_method) const {
	MethodInfo info;
	info.name = p_method;

	int virtual_arg_count = 0;
	Variant::Type virtual_return_type = Variant::NIL;
	if (_has_virtual_method(callbacks, p_method, &virtual_arg_count, &virtual_return_type)) {
		info.flags = METHOD_FLAG_VIRTUAL;
		info.return_val.type = virtual_return_type;
		for (int i = 0; i < virtual_arg_count; i++) {
			info.arguments.push_back(PropertyInfo(Variant::FLOAT, "delta"));
		}
		return info;
	}

	for (const CppScriptMethodBinding &method : methods) {
		if (method.name != p_method) {
			continue;
		}
		info.return_val.type = method.return_type;
		for (int i = 0; i < method.argument_count; i++) {
			info.arguments.push_back(PropertyInfo(Variant::NIL, vformat("arg%d", i)));
		}
		return info;
	}

	return info;
}

bool CppScript::is_tool() const {
	return tool_script;
}

bool CppScript::is_script_valid() const {
	return valid;
}

bool CppScript::is_abstract() const {
	return false;
}

ScriptLanguage *CppScript::get_language() const {
	return CppScriptLanguage::get_singleton();
}

bool CppScript::has_script_signal(const StringName &p_signal) const {
	for (const CppScriptSignalBinding &signal : signals) {
		if (signal.name == p_signal) {
			return true;
		}
	}
	return false;
}

void CppScript::get_script_signal_list(List<MethodInfo> *r_signals) const {
	for (const CppScriptSignalBinding &signal : signals) {
		MethodInfo info;
		info.name = signal.name;
		for (int i = 0; i < signal.argument_count; i++) {
			info.arguments.push_back(PropertyInfo(Variant::NIL, vformat("arg%d", i)));
		}
		r_signals->push_back(info);
	}
}

bool CppScript::get_property_default_value(const StringName &p_property, Variant &r_value) const {
	for (const CppScriptPropertyBinding &property : properties) {
		if (property.name == p_property) {
			r_value = Variant();
			return false;
		}
	}
	return false;
}

void CppScript::get_script_method_list(List<MethodInfo> *p_list) const {
	for (const CppScriptMethodBinding &method : methods) {
		MethodInfo info;
		info.name = method.name;
		info.return_val.type = method.return_type;
		for (int i = 0; i < method.argument_count; i++) {
			info.arguments.push_back(PropertyInfo(Variant::NIL, vformat("arg%d", i)));
		}
		p_list->push_back(info);
	}

	const StringName virtual_methods[] = { "_ready", "_enter_tree", "_exit_tree", "_process", "_physics_process", "_notification" };
	for (const StringName &method_name : virtual_methods) {
		if (has_method(method_name)) {
			p_list->push_back(get_method_info(method_name));
		}
	}
}

void CppScript::get_script_property_list(List<PropertyInfo> *p_list) const {
	for (const CppScriptPropertyBinding &property : properties) {
		p_list->push_back(PropertyInfo(property.type, property.name, PROPERTY_HINT_NONE, String(), PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_SCRIPT_VARIABLE));
	}
}

const Variant CppScript::get_rpc_config() const {
	return Variant();
}
