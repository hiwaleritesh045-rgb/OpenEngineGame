/**************************************************************************/
/*  cpp_script_instance.cpp                                               */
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

#include "cpp_script_instance.h"

#include "cpp_script_host.h"
#include "cpp_script_language.h"

#include "core/object/object.h"

namespace {

const StringName &_sn_ready() { static const StringName name("_ready"); return name; }
const StringName &_sn_enter_tree() { static const StringName name("_enter_tree"); return name; }
const StringName &_sn_exit_tree() { static const StringName name("_exit_tree"); return name; }
const StringName &_sn_process() { static const StringName name("_process"); return name; }
const StringName &_sn_physics_process() { static const StringName name("_physics_process"); return name; }
const StringName &_sn_notification() { static const StringName name("_notification"); return name; }

} // namespace

CppScriptInstance::CppScriptInstance(CppScript *p_script, Object *p_owner) {
	script = p_script;
	owner = p_owner;
	callbacks = p_script->get_callbacks();
	methods = p_script->get_method_bindings();
	properties = p_script->get_property_bindings();
	base_type = p_script->get_instance_base_type();
	destroy_func = p_script->get_destroy_func();

	if (p_script->can_instantiate()) {
		instance = p_script->get_create_func()(cpp_script_get_host_api(), cpp_script_encode_object(p_owner));
	}
}

CppScriptInstance::~CppScriptInstance() {
	if (instance) {
		cpp_script_host_release_connections(instance);
	}
	if (instance && destroy_func) {
		destroy_func(instance);
	}
	instance = nullptr;
}

bool CppScriptInstance::set(const StringName &p_name, const Variant &p_value) {
	if (!instance) {
		return false;
	}
	for (const CppScriptPropertyBinding &property : properties) {
		if (property.name != p_name) {
			continue;
		}
		CharString string_value;
		OEGValue value;
		memset(&value, 0, sizeof(value));
		switch (property.type) {
			case Variant::BOOL:
				value.type = OEG_VALUE_BOOL;
				value.data.boolean = p_value.operator bool() ? 1 : 0;
				break;
			case Variant::INT:
				value.type = OEG_VALUE_INT;
				value.data.integer = p_value.operator int64_t();
				break;
			case Variant::FLOAT:
				value.type = OEG_VALUE_DOUBLE;
				value.data.number = p_value.operator double();
				break;
			case Variant::STRING:
			case Variant::STRING_NAME:
				string_value = p_value.operator String().utf8();
				value.type = OEG_VALUE_STRING;
				value.data.string = string_value.get_data();
				value.length = string_value.length();
				break;
			case Variant::VECTOR2: {
				const Vector2 vector = p_value.operator Vector2();
				value.type = OEG_VALUE_VECTOR2;
				value.data.vector2[0] = vector.x;
				value.data.vector2[1] = vector.y;
			} break;
			case Variant::VECTOR3: {
				const Vector3 vector = p_value.operator Vector3();
				value.type = OEG_VALUE_VECTOR3;
				value.data.vector3[0] = vector.x;
				value.data.vector3[1] = vector.y;
				value.data.vector3[2] = vector.z;
			} break;
			case Variant::OBJECT:
				value.type = OEG_VALUE_OBJECT;
				value.data.object = cpp_script_encode_object(p_value.operator Object *());
				break;
			default:
				continue;
		}
		if (property.set(instance, &value) == 0) {
			return true;
		}
	}
	return false;
}

bool CppScriptInstance::get(const StringName &p_name, Variant &r_ret) const {
	if (!instance) {
		return false;
	}
	for (const CppScriptPropertyBinding &property : properties) {
		if (property.name != p_name) {
			continue;
		}
		OEGValue value;
		memset(&value, 0, sizeof(value));
		if (property.get(instance, &value) != 0) {
			return false;
		}
		r_ret = cpp_script_oeg_value_to_variant(value);
		return true;
	}
	return false;
}

void CppScriptInstance::get_property_list(List<PropertyInfo> *r_properties) const {
	for (const CppScriptPropertyBinding &property : properties) {
		r_properties->push_back(PropertyInfo(property.type, property.name, PROPERTY_HINT_NONE, String(), PROPERTY_USAGE_DEFAULT | PROPERTY_USAGE_SCRIPT_VARIABLE));
	}
}

Variant::Type CppScriptInstance::get_property_type(const StringName &p_name, bool *r_is_valid) const {
	for (const CppScriptPropertyBinding &property : properties) {
		if (property.name == p_name) {
			if (r_is_valid) {
				*r_is_valid = true;
			}
			return property.type;
		}
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return Variant::NIL;
}

bool CppScriptInstance::_has_virtual_method(const StringName &p_method) const {
	if (p_method == _sn_ready() && callbacks.ready) {
		return true;
	}
	if (p_method == _sn_enter_tree() && callbacks.enter_tree) {
		return true;
	}
	if (p_method == _sn_exit_tree() && callbacks.exit_tree) {
		return true;
	}
	if (p_method == _sn_process() && callbacks.process) {
		return true;
	}
	if (p_method == _sn_physics_process() && callbacks.physics_process) {
		return true;
	}
	if (p_method == _sn_notification() && callbacks.notification) {
		return true;
	}
	return false;
}

MethodInfo CppScriptInstance::_get_virtual_method_info(const StringName &p_method) const {
	MethodInfo info;
	info.name = p_method;
	info.flags = METHOD_FLAG_VIRTUAL;
	if (p_method == _sn_process() || p_method == _sn_physics_process()) {
		info.arguments.push_back(PropertyInfo(Variant::FLOAT, "delta"));
	} else if (p_method == _sn_notification()) {
		info.arguments.push_back(PropertyInfo(Variant::INT, "what"));
	}
	return info;
}

void CppScriptInstance::get_method_list(List<MethodInfo> *r_list) const {
	for (const CppScriptMethodBinding &method : methods) {
		MethodInfo info;
		info.name = method.name;
		info.return_val.type = method.return_type;
		for (int i = 0; i < method.argument_count; i++) {
			info.arguments.push_back(PropertyInfo(Variant::NIL, vformat("arg%d", i)));
		}
		r_list->push_back(info);
	}

	const StringName virtual_methods[] = { "_ready", "_enter_tree", "_exit_tree", "_process", "_physics_process", "_notification" };
	for (const StringName &method_name : virtual_methods) {
		if (_has_virtual_method(method_name)) {
			r_list->push_back(_get_virtual_method_info(method_name));
		}
	}
}

bool CppScriptInstance::has_method(const StringName &p_method) const {
	if (_has_virtual_method(p_method)) {
		return true;
	}
	for (const CppScriptMethodBinding &method : methods) {
		if (method.name == p_method) {
			return true;
		}
	}
	return false;
}

int CppScriptInstance::get_method_argument_count(const StringName &p_method, bool *r_is_valid) const {
	if (r_is_valid) {
		*r_is_valid = true;
	}
	if (p_method == _sn_ready() || p_method == _sn_enter_tree() || p_method == _sn_exit_tree()) {
		return 0;
	}
	if (p_method == _sn_process() || p_method == _sn_physics_process() || p_method == _sn_notification()) {
		return 1;
	}
	for (const CppScriptMethodBinding &method : methods) {
		if (method.name == p_method) {
			return method.argument_count;
		}
	}
	if (r_is_valid) {
		*r_is_valid = false;
	}
	return 0;
}

Variant CppScriptInstance::callp(const StringName &p_method, const Variant **p_args, int p_argcount, Callable::CallError &r_error) {
	r_error.error = Callable::CallError::CALL_ERROR_INVALID_METHOD;
	r_error.argument = 0;
	r_error.expected = 0;

	if (!instance) {
		return Variant();
	}

	if (p_method == _sn_ready()) {
		if (p_argcount != 0) {
			r_error.error = p_argcount < 0 ? Callable::CallError::CALL_ERROR_TOO_FEW_ARGUMENTS : Callable::CallError::CALL_ERROR_TOO_MANY_ARGUMENTS;
			return Variant();
		}
		if (!callbacks.ready) {
			return Variant();
		}
		callbacks.ready(instance);
		r_error.error = Callable::CallError::CALL_OK;
		return Variant();
	}

	if (p_method == _sn_enter_tree()) {
		if (p_argcount != 0) {
			r_error.error = p_argcount < 0 ? Callable::CallError::CALL_ERROR_TOO_FEW_ARGUMENTS : Callable::CallError::CALL_ERROR_TOO_MANY_ARGUMENTS;
			return Variant();
		}
		if (!callbacks.enter_tree) {
			return Variant();
		}
		callbacks.enter_tree(instance);
		r_error.error = Callable::CallError::CALL_OK;
		return Variant();
	}

	if (p_method == _sn_exit_tree()) {
		if (p_argcount != 0) {
			r_error.error = p_argcount < 0 ? Callable::CallError::CALL_ERROR_TOO_FEW_ARGUMENTS : Callable::CallError::CALL_ERROR_TOO_MANY_ARGUMENTS;
			return Variant();
		}
		if (!callbacks.exit_tree) {
			return Variant();
		}
		callbacks.exit_tree(instance);
		r_error.error = Callable::CallError::CALL_OK;
		return Variant();
	}

	if (p_method == _sn_process()) {
		if (p_argcount != 1) {
			r_error.error = p_argcount < 1 ? Callable::CallError::CALL_ERROR_TOO_FEW_ARGUMENTS : Callable::CallError::CALL_ERROR_TOO_MANY_ARGUMENTS;
			r_error.expected = 1;
			return Variant();
		}
		if (!callbacks.process) {
			return Variant();
		}
		callbacks.process(instance, p_args[0]->operator double());
		r_error.error = Callable::CallError::CALL_OK;
		return Variant();
	}

	if (p_method == _sn_physics_process()) {
		if (p_argcount != 1) {
			r_error.error = p_argcount < 1 ? Callable::CallError::CALL_ERROR_TOO_FEW_ARGUMENTS : Callable::CallError::CALL_ERROR_TOO_MANY_ARGUMENTS;
			r_error.expected = 1;
			return Variant();
		}
		if (!callbacks.physics_process) {
			return Variant();
		}
		callbacks.physics_process(instance, p_args[0]->operator double());
		r_error.error = Callable::CallError::CALL_OK;
		return Variant();
	}

	if (p_method == _sn_notification()) {
		if (p_argcount != 1) {
			r_error.error = p_argcount < 1 ? Callable::CallError::CALL_ERROR_TOO_FEW_ARGUMENTS : Callable::CallError::CALL_ERROR_TOO_MANY_ARGUMENTS;
			r_error.expected = 1;
			return Variant();
		}
		if (!callbacks.notification) {
			return Variant();
		}
		callbacks.notification(instance, (int32_t)p_args[0]->operator int64_t());
		r_error.error = Callable::CallError::CALL_OK;
		return Variant();
	}

	for (const CppScriptMethodBinding &method : methods) {
		if (method.name != p_method) {
			continue;
		}
		if (p_argcount != method.argument_count) {
			r_error.error = p_argcount < method.argument_count ? Callable::CallError::CALL_ERROR_TOO_FEW_ARGUMENTS : Callable::CallError::CALL_ERROR_TOO_MANY_ARGUMENTS;
			r_error.expected = method.argument_count;
			return Variant();
		}

		Vector<CharString> strings;
		Vector<OEGValue> values;
		cpp_script_variants_to_oeg_args(p_args, p_argcount, strings, values);

		OEGValue ret;
		memset(&ret, 0, sizeof(ret));
		ret.type = OEG_VALUE_NIL;
		method.callback(instance, p_argcount > 0 ? values.ptr() : nullptr, p_argcount, &ret);
		r_error.error = Callable::CallError::CALL_OK;
		return cpp_script_oeg_value_to_variant(ret);
	}

	return Variant();
}

void CppScriptInstance::notification(int p_notification, bool p_reversed) {
	(void)p_reversed;
	if (callbacks.notification && instance) {
		callbacks.notification(instance, p_notification);
	}
}

ScriptLanguage *CppScriptInstance::get_language() {
	return CppScriptLanguage::get_singleton();
}
