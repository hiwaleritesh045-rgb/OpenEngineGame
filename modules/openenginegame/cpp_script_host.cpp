/**************************************************************************/
/*  cpp_script_host.cpp                                                   */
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

#include "cpp_script_host.h"

#include "core/config/engine.h"
#include "core/input/input.h"
#include "core/io/resource_loader.h"
#include "core/object/object.h"
#include "core/variant/callable.h"
#include "scene/main/node.h"
#include "scene/resources/packed_scene.h"

namespace {

thread_local CharString tls_return_string;

const char *_to_c_string(const String &p_string) {
	tls_return_string = p_string.utf8();
	return tls_return_string.get_data();
}

OEGValue _to_oeg_value(const Variant &p_value) {
	OEGValue out;
	memset(&out, 0, sizeof(out));
	switch (p_value.get_type()) {
		case Variant::NIL:
			out.type = OEG_VALUE_NIL;
			break;
		case Variant::BOOL:
			out.type = OEG_VALUE_BOOL;
			out.data.boolean = p_value.operator bool() ? 1 : 0;
			break;
		case Variant::INT:
			out.type = OEG_VALUE_INT;
			out.data.integer = p_value.operator int64_t();
			break;
		case Variant::FLOAT:
			out.type = OEG_VALUE_DOUBLE;
			out.data.number = p_value.operator double();
			break;
		case Variant::STRING:
		case Variant::STRING_NAME: {
			const String text = p_value.operator String();
			tls_return_string = text.utf8();
			out.type = OEG_VALUE_STRING;
			out.data.string = tls_return_string.get_data();
			out.length = tls_return_string.length();
		} break;
		case Variant::VECTOR2: {
			const Vector2 vector = p_value.operator Vector2();
			out.type = OEG_VALUE_VECTOR2;
			out.data.vector2[0] = vector.x;
			out.data.vector2[1] = vector.y;
		} break;
		case Variant::VECTOR3: {
			const Vector3 vector = p_value.operator Vector3();
			out.type = OEG_VALUE_VECTOR3;
			out.data.vector3[0] = vector.x;
			out.data.vector3[1] = vector.y;
			out.data.vector3[2] = vector.z;
		} break;
		case Variant::NODE_PATH: {
			const String text = p_value.operator NodePath().operator String();
			tls_return_string = text.utf8();
			out.type = OEG_VALUE_NODE_PATH;
			out.data.string = tls_return_string.get_data();
			out.length = tls_return_string.length();
		} break;
		case Variant::OBJECT:
			out.type = OEG_VALUE_OBJECT;
			out.data.object = cpp_script_encode_object(p_value.operator Object *());
			break;
		default:
			out.type = OEG_VALUE_NIL;
			break;
	}
	return out;
}

Variant _to_variant(const OEGValue &p_value) {
	switch (p_value.type) {
		case OEG_VALUE_BOOL:
			return Variant(p_value.data.boolean != 0);
		case OEG_VALUE_INT:
			return Variant(p_value.data.integer);
		case OEG_VALUE_DOUBLE:
			return Variant(p_value.data.number);
		case OEG_VALUE_STRING:
			return Variant(String::utf8(p_value.data.string ? p_value.data.string : "", p_value.length));
		case OEG_VALUE_VECTOR2:
			return Variant(Vector2(p_value.data.vector2[0], p_value.data.vector2[1]));
		case OEG_VALUE_VECTOR3:
			return Variant(Vector3(p_value.data.vector3[0], p_value.data.vector3[1], p_value.data.vector3[2]));
		case OEG_VALUE_OBJECT: {
			Object *object = cpp_script_decode_object(p_value.data.object);
			return object ? Variant(object) : Variant();
		}
		case OEG_VALUE_NODE_PATH:
			return Variant(NodePath(String::utf8(p_value.data.string ? p_value.data.string : "", p_value.length)));
		default:
			return Variant();
	}
}

void _oeg_args_to_variants(const OEGValue *p_args, int32_t p_arg_count, Vector<Variant> &r_variants, Vector<const Variant *> &r_pointers) {
	r_variants.resize(p_arg_count);
	r_pointers.resize(p_arg_count);
	Variant *variants = r_variants.ptrw();
	const Variant **pointers = r_pointers.ptrw();
	for (int32_t i = 0; i < p_arg_count; i++) {
		variants[i] = _to_variant(p_args[i]);
		pointers[i] = &variants[i];
	}
}

void _variants_to_oeg_args(const Variant **p_args, int32_t p_arg_count, Vector<CharString> &r_strings, Vector<OEGValue> &r_values) {
	r_strings.resize(p_arg_count);
	r_values.resize(p_arg_count);
	CharString *strings = r_strings.ptrw();
	OEGValue *values = r_values.ptrw();
	for (int32_t i = 0; i < p_arg_count; i++) {
		const Variant &value = *p_args[i];
		memset(&values[i], 0, sizeof(OEGValue));
		switch (value.get_type()) {
			case Variant::NIL:
				values[i].type = OEG_VALUE_NIL;
				break;
			case Variant::BOOL:
				values[i].type = OEG_VALUE_BOOL;
				values[i].data.boolean = value.operator bool() ? 1 : 0;
				break;
			case Variant::INT:
				values[i].type = OEG_VALUE_INT;
				values[i].data.integer = value.operator int64_t();
				break;
			case Variant::FLOAT:
				values[i].type = OEG_VALUE_DOUBLE;
				values[i].data.number = value.operator double();
				break;
			case Variant::STRING:
			case Variant::STRING_NAME: {
				strings[i] = value.operator String().utf8();
				values[i].type = OEG_VALUE_STRING;
				values[i].data.string = strings[i].get_data();
				values[i].length = strings[i].length();
			} break;
			case Variant::VECTOR2: {
				const Vector2 vector = value.operator Vector2();
				values[i].type = OEG_VALUE_VECTOR2;
				values[i].data.vector2[0] = vector.x;
				values[i].data.vector2[1] = vector.y;
			} break;
			case Variant::VECTOR3: {
				const Vector3 vector = value.operator Vector3();
				values[i].type = OEG_VALUE_VECTOR3;
				values[i].data.vector3[0] = vector.x;
				values[i].data.vector3[1] = vector.y;
				values[i].data.vector3[2] = vector.z;
			} break;
			case Variant::OBJECT:
				values[i].type = OEG_VALUE_OBJECT;
				values[i].data.object = cpp_script_encode_object(value.operator Object *());
				break;
			default:
				values[i].type = OEG_VALUE_NIL;
				break;
		}
	}
}

void _log(int32_t p_level, const char *p_message) {
	const String message = p_message ? String::utf8(p_message) : String();
	switch (p_level) {
		case 1:
			WARN_PRINT(vformat("[OpenEngineGame] %s", message));
			break;
		case 2:
			ERR_PRINT(vformat("[OpenEngineGame] %s", message));
			break;
		default:
			print_line(vformat("[OpenEngineGame] %s", message));
			break;
	}
}

int32_t _is_instance_valid(OEGObject *p_object) {
	return cpp_script_decode_object(p_object) ? 1 : 0;
}

const char *_get_class_name(OEGObject *p_object) {
	Object *object = cpp_script_decode_object(p_object);
	return object ? _to_c_string(String(object->get_class())) : "";
}

const char *_get_node_name(OEGObject *p_object) {
	Node *node = Object::cast_to<Node>(cpp_script_decode_object(p_object));
	return node ? _to_c_string(String(node->get_name())) : "";
}

OEGObject *_get_node(OEGObject *p_object, const char *p_path) {
	Node *node = Object::cast_to<Node>(cpp_script_decode_object(p_object));
	if (!node || !p_path) {
		return nullptr;
	}
	return cpp_script_encode_object(node->get_node_or_null(NodePath(String::utf8(p_path))));
}

OEGObject *_get_parent(OEGObject *p_object) {
	Node *node = Object::cast_to<Node>(cpp_script_decode_object(p_object));
	return node ? cpp_script_encode_object(node->get_parent()) : nullptr;
}

int32_t _object_call(OEGObject *p_object, const char *p_method, const OEGValue *p_args, int32_t p_arg_count, OEGValue *r_ret) {
	Object *object = cpp_script_decode_object(p_object);
	if (!object || !p_method || p_arg_count < 0 || (p_arg_count > 0 && !p_args)) {
		return 1;
	}

	Vector<Variant> variants;
	Vector<const Variant *> pointers;
	_oeg_args_to_variants(p_args, p_arg_count, variants, pointers);

	Callable::CallError error;
	Variant result = object->callp(StringName(String::utf8(p_method)), p_arg_count > 0 ? pointers.ptrw() : nullptr, p_arg_count, error);
	if (r_ret) {
		*r_ret = _to_oeg_value(result);
	}
	return error.error == Callable::CallError::CALL_OK ? 0 : (int32_t)error.error + 1;
}

int32_t _object_get_property(OEGObject *p_object, const char *p_name, OEGValue *r_ret) {
	Object *object = cpp_script_decode_object(p_object);
	if (!object || !p_name || !r_ret) {
		return 1;
	}
	bool valid = false;
	const Variant value = object->get(StringName(String::utf8(p_name)), &valid);
	if (!valid) {
		return 1;
	}
	*r_ret = _to_oeg_value(value);
	return 0;
}

int32_t _object_set_property(OEGObject *p_object, const char *p_name, const OEGValue *p_value) {
	Object *object = cpp_script_decode_object(p_object);
	if (!object || !p_name || !p_value) {
		return 1;
	}
	bool valid = false;
	object->set(StringName(String::utf8(p_name)), _to_variant(*p_value), &valid);
	return valid ? 0 : 1;
}

void _object_emit_signal(OEGObject *p_object, const char *p_signal, const OEGValue *p_args, int32_t p_arg_count) {
	Object *object = cpp_script_decode_object(p_object);
	if (!object || !p_signal || p_arg_count < 0 || (p_arg_count > 0 && !p_args)) {
		return;
	}
	Vector<Variant> variants;
	Vector<const Variant *> pointers;
	_oeg_args_to_variants(p_args, p_arg_count, variants, pointers);
	object->emit_signalp(StringName(String::utf8(p_signal)), p_arg_count > 0 ? pointers.ptrw() : nullptr, p_arg_count);
}

class CppSignalRelay : public CallableCustom {
	ObjectID target;
	StringName signal;
	OEGSignalCallback callback = nullptr;
	void *userdata = nullptr;
	uint32_t relay_hash = 0;

	static bool _compare_equal(const CallableCustom *p_a, const CallableCustom *p_b) {
		const CppSignalRelay *a = static_cast<const CppSignalRelay *>(p_a);
		const CppSignalRelay *b = static_cast<const CppSignalRelay *>(p_b);
		return a->target == b->target && a->signal == b->signal && a->callback == b->callback && a->userdata == b->userdata;
	}

	static bool _compare_less(const CallableCustom *p_a, const CallableCustom *p_b) {
		const CppSignalRelay *a = static_cast<const CppSignalRelay *>(p_a);
		const CppSignalRelay *b = static_cast<const CppSignalRelay *>(p_b);
		if (a->target != b->target) {
			return a->target < b->target;
		}
		if (a->signal != b->signal) {
			return a->signal < b->signal;
		}
		if (a->callback != b->callback) {
			return (uintptr_t)a->callback < (uintptr_t)b->callback;
		}
		return a->userdata < b->userdata;
	}

public:
	CppSignalRelay(ObjectID p_target, const StringName &p_signal, OEGSignalCallback p_callback, void *p_userdata) :
			target(p_target), signal(p_signal), callback(p_callback), userdata(p_userdata) {
		relay_hash = hash_murmur3_one_64((uint64_t)target);
		relay_hash = hash_murmur3_one_64((uint64_t)signal.hash(), relay_hash);
		relay_hash = hash_murmur3_one_64((uint64_t)(uintptr_t)callback, relay_hash);
		relay_hash = hash_murmur3_one_64((uint64_t)(uintptr_t)userdata, relay_hash);
	}

	virtual uint32_t hash() const override {
		return relay_hash;
	}

	virtual String get_as_text() const override {
		return vformat("CppSignalRelay(%s)", String(signal));
	}

	virtual CompareEqualFunc get_compare_equal_func() const override {
		return _compare_equal;
	}

	virtual CompareLessFunc get_compare_less_func() const override {
		return _compare_less;
	}

	virtual ObjectID get_object() const override {
		return target;
	}

	virtual bool is_valid() const override {
		return ObjectDB::get_instance(target) != nullptr;
	}

	virtual void call(const Variant **p_arguments, int p_argcount, Variant &r_return_value, Callable::CallError &r_call_error) const override {
		r_return_value = Variant();
		r_call_error.error = Callable::CallError::CALL_OK;
		if (!callback || p_argcount < 0) {
			return;
		}
		Vector<CharString> strings;
		Vector<OEGValue> values;
		_variants_to_oeg_args(p_arguments, p_argcount, strings, values);
		callback(userdata, cpp_script_encode_object(ObjectDB::get_instance(target)), values.ptr(), p_argcount);
	}
};

struct ScriptConnection {
	ObjectID emitter;
	StringName signal;
	Callable callable;
	void *script_instance = nullptr;
};

Vector<ScriptConnection> script_connections;

int32_t _object_connect(OEGObject *p_object, const char *p_signal, OEGSignalCallback p_callback, void *p_userdata) {
	Object *object = cpp_script_decode_object(p_object);
	if (!object || !p_signal || !p_callback) {
		return 1;
	}
	CppSignalRelay *relay = memnew(CppSignalRelay(object->get_instance_id(), StringName(String::utf8(p_signal)), p_callback, p_userdata));
	Callable callable(relay);
	if (object->connect(StringName(String::utf8(p_signal)), callable) != OK) {
		return 1;
	}
	ScriptConnection connection;
	connection.emitter = object->get_instance_id();
	connection.signal = StringName(String::utf8(p_signal));
	connection.callable = callable;
	connection.script_instance = p_userdata;
	script_connections.push_back(connection);
	return 0;
}

void _object_disconnect(OEGObject *p_object, const char *p_signal, OEGSignalCallback p_callback, void *p_userdata) {
	Object *object = cpp_script_decode_object(p_object);
	if (!object || !p_signal || !p_callback) {
		return;
	}
	CppSignalRelay *relay = memnew(CppSignalRelay(object->get_instance_id(), StringName(String::utf8(p_signal)), p_callback, p_userdata));
	Callable callable(relay);
	object->disconnect(StringName(String::utf8(p_signal)), callable);
	for (int i = script_connections.size() - 1; i >= 0; i--) {
		if (script_connections[i].emitter == object->get_instance_id() && script_connections[i].signal == StringName(String::utf8(p_signal)) && script_connections[i].script_instance == p_userdata) {
			script_connections.remove_at(i);
		}
	}
}

Vector<Ref<Resource>> loaded_resources;

OEGResource *_load_resource(const char *p_path) {
	if (!p_path) {
		return nullptr;
	}
	Ref<Resource> resource = ResourceLoader::load(String::utf8(p_path));
	if (resource.is_null()) {
		return nullptr;
	}
	loaded_resources.push_back(resource);
	return reinterpret_cast<OEGResource *>(cpp_script_encode_object(resource.ptr()));
}

Vector<Ref<PackedScene>> loaded_scenes;

OEGObject *_instantiate_scene(const char *p_path) {
	if (!p_path) {
		return nullptr;
	}
	Ref<PackedScene> scene = ResourceLoader::load(String::utf8(p_path));
	if (scene.is_null()) {
		return nullptr;
	}
	Node *instance = scene->instantiate();
	if (!instance) {
		return nullptr;
	}
	loaded_scenes.push_back(scene);
	return cpp_script_encode_object(instance);
}

void _object_free(OEGObject *p_object) {
	Object *object = cpp_script_decode_object(p_object);
	if (!object) {
		return;
	}
	Node *node = Object::cast_to<Node>(object);
	if (node) {
		node->queue_free();
		return;
	}
	WARN_PRINT("OpenEngineGame: object_free() is only supported for Node instances.");
}

int32_t _input_is_action_pressed(const char *p_action) {
	Input *input = Input::get_singleton();
	return input && p_action && input->is_action_pressed(StringName(String::utf8(p_action))) ? 1 : 0;
}

int32_t _get_process_frame() {
	return (int32_t)Engine::get_singleton()->get_process_frames();
}

const OEGHostAPI host_api = {
	OEG_ABI_VERSION,
	(uint32_t)sizeof(OEGHostAPI),
	_log,
	_is_instance_valid,
	_get_class_name,
	_get_node_name,
	_get_node,
	_get_parent,
	_object_call,
	_object_get_property,
	_object_set_property,
	_object_emit_signal,
	_object_connect,
	_object_disconnect,
	_load_resource,
	_instantiate_scene,
	_object_free,
	_input_is_action_pressed,
	_get_process_frame,
	{ nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr, nullptr },
};

} // namespace

Variant cpp_script_oeg_value_to_variant(const OEGValue &p_value) {
	return _to_variant(p_value);
}

void cpp_script_variants_to_oeg_args(const Variant **p_args, int p_arg_count, Vector<CharString> &r_strings, Vector<OEGValue> &r_values) {
	_variants_to_oeg_args(p_args, p_arg_count, r_strings, r_values);
}

OEGObject *cpp_script_encode_object(Object *p_object) {
	if (!p_object) {
		return nullptr;
	}
	return reinterpret_cast<OEGObject *>((uintptr_t)(uint64_t)p_object->get_instance_id());
}

Object *cpp_script_decode_object(OEGObject *p_object) {
	if (!p_object) {
		return nullptr;
	}
	return ObjectDB::get_instance(ObjectID((uint64_t)(uintptr_t)p_object));
}

const OEGHostAPI *cpp_script_get_host_api() {
	return &host_api;
}

void cpp_script_host_release_connections(void *p_script_instance) {
	for (int i = script_connections.size() - 1; i >= 0; i--) {
		if (script_connections[i].script_instance != p_script_instance) {
			continue;
		}
		Object *emitter = ObjectDB::get_instance(script_connections[i].emitter);
		if (emitter && emitter->is_connected(script_connections[i].signal, script_connections[i].callable)) {
			emitter->disconnect(script_connections[i].signal, script_connections[i].callable);
		}
		script_connections.remove_at(i);
	}
}
