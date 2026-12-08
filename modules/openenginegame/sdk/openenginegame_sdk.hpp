/**************************************************************************/
/*  openenginegame_sdk.hpp                                                    */
/**************************************************************************/
/*                         This file is part of:                          */
/*                            OPENENGINEGAME                              */
/*                                                                        */
/* Copyright (c) 2026 OpenEngineGame contributors.                            */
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

#include "openenginegame_abi.h"

#include <array>
#include <cstdint>
#include <cstring>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

#if defined(_WIN32)
#define OEG_SCRIPT_API __declspec(dllexport)
#else
#define OEG_SCRIPT_API __attribute__((visibility("default")))
#endif

/*
 * Small, intentionally dependency-free C++ SDK for OpenEngineGame native scripts.
 *
 * Script libraries are compiled with the host C++ compiler and loaded by the
 * engine. They see only this SDK and the OEGHostAPI function table. This keeps
 * the ABI stable across engine builds and avoids linking scripts to engine
 * internals (or to a fragile C++ class layout).
 *
 * Example:
 *
 *   #include <openenginegame_sdk.hpp>
 *   using oeg::Node3D;
 *
 *   class Player : public Node3D {
 *       GDCLASS(Player, Node3D)
 *   public:
 *       void _ready() override {
 *           set_position(oeg::Vector3{0, 1, 0});
 *           oeg::log_info("Player ready");
 *       }
 *       void _process(double delta) override {
 *           double y = get_position().y + delta;
 *           set_position(oeg::Vector3{0, y, 0});
 *       }
 *   };
 *
 *   OPENENGINEGAME_SCRIPT(Player)
 */

namespace oeg {

using String = std::string;

// Set by OPENENGINEGAME_SCRIPT::openenginegame_script_create(). Each script library has
// its own copy, so libraries can be loaded into different engine builds safely.
inline const OEGHostAPI *active_host_api = nullptr;

struct Vector2 {
	double x = 0.0;
	double y = 0.0;
};

struct Vector3 {
	double x = 0.0;
	double y = 0.0;
	double z = 0.0;
};

class Object;
class Node;
class Node3D;

namespace detail {

/*
 * Statically registered metadata. Every OEG_REGISTER_SIGNAL /
 * OEG_REGISTER_PROPERTY declaration
 * adds an entry during shared-library initialization; `openenginegame_script_info`
 * copies the final arrays into the ABI struct on first call.
 */
inline std::vector<OEGSignalInfo> &script_signals() {
	static std::vector<OEGSignalInfo> signals;
	return signals;
}

inline std::vector<OEGPropertyInfo> &script_properties() {
	static std::vector<OEGPropertyInfo> properties;
	return properties;
}

inline OEGValue value_nil() {
	OEGValue v{};
	v.type = OEG_VALUE_NIL;
	return v;
}

inline OEGValue make_value(std::nullptr_t) {
	return value_nil();
}

inline OEGValue make_value(bool p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_BOOL;
	v.data.boolean = p_value ? 1 : 0;
	return v;
}

inline OEGValue make_value(int p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_INT;
	v.data.integer = p_value;
	return v;
}

inline OEGValue make_value(int64_t p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_INT;
	v.data.integer = p_value;
	return v;
}

inline OEGValue make_value(uint64_t p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_INT;
	v.data.integer = static_cast<int64_t>(p_value);
	return v;
}

inline OEGValue make_value(double p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_DOUBLE;
	v.data.number = p_value;
	return v;
}

inline OEGValue make_value(float p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_DOUBLE;
	v.data.number = p_value;
	return v;
}

inline OEGValue make_value(const char *p_value) {
	OEGValue v{};
	if (!p_value) {
		return v;
	}
	v.type = OEG_VALUE_STRING;
	v.data.string = p_value;
	v.length = static_cast<int32_t>(std::strlen(p_value));
	return v;
}

/*
 * String values returned through the ABI must outlive the call that produced
 * them. Keep a bounded thread-local arena of stable std::string objects and
 * hand out pointers into it. 256 entries is far beyond the maximum number of
 * string values in a single script callback.
 */
inline std::vector<std::string> &string_arena() {
	static thread_local std::vector<std::string> arena;
	arena.reserve(256);
	return arena;
}

inline OEGValue make_value(const String &p_value) {
	std::vector<std::string> &arena = string_arena();
	if (arena.size() >= 256) {
		arena.clear();
	}
	arena.push_back(p_value);
	OEGValue v{};
	v.type = OEG_VALUE_STRING;
	v.data.string = arena.back().c_str();
	v.length = static_cast<int32_t>(arena.back().size());
	return v;
}

inline OEGValue make_value(const Vector2 &p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_VECTOR2;
	v.data.vector2[0] = p_value.x;
	v.data.vector2[1] = p_value.y;
	return v;
}

inline OEGValue make_value(const Vector3 &p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_VECTOR3;
	v.data.vector3[0] = p_value.x;
	v.data.vector3[1] = p_value.y;
	v.data.vector3[2] = p_value.z;
	return v;
}

inline OEGValue make_value(const OEGValue &p_value) {
	return p_value;
}

inline double as_double(const OEGValue &p_value) {
	switch (p_value.type) {
		case OEG_VALUE_BOOL:
			return p_value.data.boolean ? 1.0 : 0.0;
		case OEG_VALUE_INT:
			return static_cast<double>(p_value.data.integer);
		case OEG_VALUE_DOUBLE:
			return p_value.data.number;
		default:
			return 0.0;
	}
}

inline int64_t as_int(const OEGValue &p_value) {
	switch (p_value.type) {
		case OEG_VALUE_BOOL:
			return p_value.data.boolean ? 1 : 0;
		case OEG_VALUE_INT:
			return p_value.data.integer;
		case OEG_VALUE_DOUBLE:
			return static_cast<int64_t>(p_value.data.number);
		default:
			return 0;
	}
}

inline bool as_bool(const OEGValue &p_value) {
	switch (p_value.type) {
		case OEG_VALUE_BOOL:
			return p_value.data.boolean != 0;
		case OEG_VALUE_INT:
			return p_value.data.integer != 0;
		case OEG_VALUE_DOUBLE:
			return p_value.data.number != 0.0;
		case OEG_VALUE_STRING:
			return p_value.data.string && p_value.data.string[0] != '\0';
		case OEG_VALUE_OBJECT:
			return p_value.data.object != nullptr;
		default:
			return false;
	}
}

inline String as_string(const OEGValue &p_value) {
	if (p_value.type == OEG_VALUE_STRING && p_value.data.string) {
		return String(p_value.data.string, static_cast<size_t>(p_value.length));
	}
	return String();
}

inline Vector3 as_vector3(const OEGValue &p_value) {
	if (p_value.type == OEG_VALUE_VECTOR3) {
		return Vector3{ p_value.data.vector3[0], p_value.data.vector3[1], p_value.data.vector3[2] };
	}
	return Vector3{};
}

inline Vector2 as_vector2(const OEGValue &p_value) {
	if (p_value.type == OEG_VALUE_VECTOR2) {
		return Vector2{ p_value.data.vector2[0], p_value.data.vector2[1] };
	}
	return Vector2{};
}

inline OEGValue make_value(const Object &p_value);

} // namespace detail

class Object {
protected:
	const OEGHostAPI *api_ = nullptr;
	OEGObject *handle_ = nullptr;

public:
	Object() = default;
	Object(const OEGHostAPI *p_api, OEGObject *p_handle) :
			api_(p_api), handle_(p_handle) {}
	virtual ~Object() = default;

	void __oeg_bind(const OEGHostAPI *p_api, OEGObject *p_handle) {
		api_ = p_api;
		handle_ = p_handle;
	}

	OEGObject *handle() const { return handle_; }
	const OEGHostAPI *api() const { return api_; }

	bool is_valid() const {
		return api_ && handle_ && api_->is_instance_valid(handle_) != 0;
	}

	explicit operator bool() const { return is_valid(); }

	String get_name() const {
		if (!is_valid() || !api_->get_node_name) {
			return String();
		}
		const char *name = api_->get_node_name(handle_);
		return name ? String(name) : String();
	}

	String get_class_name() const {
		if (!is_valid() || !api_->get_class_name) {
			return String();
		}
		const char *name = api_->get_class_name(handle_);
		return name ? String(name) : String();
	}

	template <typename... Args>
	OEGValue call(const char *p_method, Args &&...p_args) const {
		OEGValue ret = detail::value_nil();
		if (!is_valid() || !api_->object_call) {
			return ret;
		}
		std::array<OEGValue, sizeof...(Args)> args = { detail::make_value(std::forward<Args>(p_args))... };
		api_->object_call(handle_, p_method, args.data(), static_cast<int32_t>(args.size()), &ret);
		return ret;
	}

	template <typename... Args>
	void emit_signal(const char *p_signal, Args &&...p_args) const {
		if (!is_valid() || !api_->object_emit_signal) {
			return;
		}
		std::array<OEGValue, sizeof...(Args)> args = { detail::make_value(std::forward<Args>(p_args))... };
		api_->object_emit_signal(handle_, p_signal, args.data(), static_cast<int32_t>(args.size()));
	}

	OEGValue get_property_value(const char *p_name) const {
		OEGValue ret = detail::value_nil();
		if (!is_valid() || !api_->object_get_property) {
			return ret;
		}
		api_->object_get_property(handle_, p_name, &ret);
		return ret;
	}

	double get_property_double(const char *p_name) const { return detail::as_double(get_property_value(p_name)); }
	int64_t get_property_int(const char *p_name) const { return detail::as_int(get_property_value(p_name)); }
	bool get_property_bool(const char *p_name) const { return detail::as_bool(get_property_value(p_name)); }
	String get_property_string(const char *p_name) const { return detail::as_string(get_property_value(p_name)); }
	Vector3 get_property_vector3(const char *p_name) const { return detail::as_vector3(get_property_value(p_name)); }

	template <typename T>
	bool set_property(const char *p_name, T &&p_value) const {
		if (!is_valid() || !api_->object_set_property) {
			return false;
		}
		OEGValue value = detail::make_value(std::forward<T>(p_value));
		return api_->object_set_property(handle_, p_name, &value) == 0;
	}

	bool connect_signal_raw(const char *p_signal, OEGSignalCallback p_callback, void *p_userdata) const {
		if (!is_valid() || !api_->object_connect) {
			return false;
		}
		return api_->object_connect(handle_, p_signal, p_callback, p_userdata) == 0;
	}

	void disconnect_signal_raw(const char *p_signal, OEGSignalCallback p_callback, void *p_userdata) const {
		if (is_valid() && api_->object_disconnect) {
			api_->object_disconnect(handle_, p_signal, p_callback, p_userdata);
		}
	}
};

class Node : public Object {
public:
	virtual void _ready() {}
	virtual void _enter_tree() {}
	virtual void _exit_tree() {}
	virtual void _process(double /*p_delta*/) {}
	virtual void _physics_process(double /*p_delta*/) {}
	virtual void _notification(int /*p_what*/) {}

	Node() = default;
	Node(const OEGHostAPI *p_api, OEGObject *p_handle) :
			Object(p_api, p_handle) {}

	template <typename T>
	T get_node(const char *p_path) const {
		static_assert(std::is_base_of<Object, T>::value, "get_node<T> requires a oeg::Object-derived type");
		T node;
		if (is_valid() && api_->get_node) {
			node.__oeg_bind(api_, api_->get_node(handle_, p_path));
		}
		return node;
	}

	Node get_parent() const {
		Node parent;
		if (is_valid() && api_->get_parent) {
			parent.__oeg_bind(api_, api_->get_parent(handle_));
		}
		return parent;
	}
};

class Node3D : public Node {
public:
	Node3D() = default;
	Node3D(const OEGHostAPI *p_api, OEGObject *p_handle) :
			Node(p_api, p_handle) {}

	Vector3 get_position() const {
		return get_property_vector3("position");
	}

	void set_position(const Vector3 &p_position) {
		set_property("position", p_position);
	}

	Vector3 get_scale() const {
		return get_property_vector3("scale");
	}

	void set_scale(const Vector3 &p_scale) {
		set_property("scale", p_scale);
	}

	Vector3 get_rotation() const {
		return get_property_vector3("rotation");
	}

	void set_rotation(const Vector3 &p_rotation) {
		set_property("rotation", p_rotation);
	}
};

class Resource : public Object {
public:
	Resource() = default;
	Resource(const OEGHostAPI *p_api, OEGObject *p_handle) :
			Object(p_api, p_handle) {}
};

inline void log_info(const String &p_message) {
	if (active_host_api && active_host_api->log) {
		active_host_api->log(0, p_message.c_str());
	}
}

inline void log_warning(const String &p_message) {
	if (active_host_api && active_host_api->log) {
		active_host_api->log(1, p_message.c_str());
	}
}

inline void log_error(const String &p_message) {
	if (active_host_api && active_host_api->log) {
		active_host_api->log(2, p_message.c_str());
	}
}

inline bool is_action_pressed(const char *p_action) {
	if (active_host_api && active_host_api->input_is_action_pressed) {
		return active_host_api->input_is_action_pressed(p_action) != 0;
	}
	return false;
}

namespace detail {

inline OEGValue make_value(const Object &p_value) {
	OEGValue v{};
	v.type = OEG_VALUE_OBJECT;
	v.data.object = p_value.handle();
	return v;
}

template <typename T>
inline typename std::enable_if<std::is_base_of<Object, T>::value, OEGValue>::type make_value(const T &p_value) {
	return make_value(static_cast<const Object &>(p_value));
}

template <typename T>
struct from_value;

template <>
struct from_value<double> {
	static double get(const OEGValue &p_value) { return as_double(p_value); }
};

template <>
struct from_value<int> {
	static int get(const OEGValue &p_value) { return static_cast<int>(as_int(p_value)); }
};

template <>
struct from_value<float> {
	static float get(const OEGValue &p_value) { return static_cast<float>(as_double(p_value)); }
};

template <>
struct from_value<int64_t> {
	static int64_t get(const OEGValue &p_value) { return as_int(p_value); }
};

template <>
struct from_value<bool> {
	static bool get(const OEGValue &p_value) { return as_bool(p_value); }
};

template <>
struct from_value<String> {
	static String get(const OEGValue &p_value) { return as_string(p_value); }
};

template <>
struct from_value<Vector2> {
	static Vector2 get(const OEGValue &p_value) { return as_vector2(p_value); }
};

template <>
struct from_value<Vector3> {
	static Vector3 get(const OEGValue &p_value) { return as_vector3(p_value); }
};

} // namespace detail

template <auto Method>
struct SignalInvoker;

template <class C, void (C::*Method)()>
struct SignalInvoker<Method> {
	static void invoke(void *p_userdata, OEGObject *, const OEGValue *, int32_t) {
		(static_cast<C *>(p_userdata)->*Method)();
	}
};

template <class C, class A, void (C::*Method)(A)>
struct SignalInvoker<Method> {
	static void invoke(void *p_userdata, OEGObject *, const OEGValue *p_args, int32_t p_arg_count) {
		A arg{};
		if (p_arg_count > 0 && p_args) {
			arg = detail::from_value<A>::get(p_args[0]);
		}
		(static_cast<C *>(p_userdata)->*Method)(arg);
	}
};

template <auto Method, class C>
bool connect_signal(C *p_self, const char *p_signal) {
	static_assert(std::is_base_of<Object, C>::value, "connect_signal requires a oeg::Object-derived instance");
	if (!p_self) {
		return false;
	}
	return p_self->connect_signal_raw(p_signal, &SignalInvoker<Method>::invoke, p_self);
}

/*
 * Exported custom methods. Only zero-argument void methods are supported by
 * this MVP macro. Add dedicated adapters for richer signatures as needed.
 */
#define OEG_EXPORT_METHOD(m_class, m_method)                                                    \
	{                                                                                          \
		#m_method, static_cast<OEGMethodCallback>([](void *oeg_self, const OEGValue *, int32_t,    \
														 OEGValue *oeg_ret) {                   \
			static_cast<m_class *>(oeg_self)->m_method();                                       \
			if (oeg_ret) {                                                                      \
				oeg_ret->type = OEG_VALUE_NIL;                                                   \
			}                                                                                  \
		}),                                                                                    \
				0, OEG_VALUE_NIL                                                            \
	}

/*
 * Registers a signal owned by the script. Signals are added to the owner
 * object when the script instance is created, so GDScript/C# can connect to
 * them with the normal `signal.connect()` syntax.
 *
 * Must be used at namespace scope after the class definition:
 *
 *   OEG_REGISTER_SIGNAL(Player, bumped);
 */
#define OEG_REGISTER_SIGNAL_N(m_class, m_name, m_arg_count)                                     \
	static const bool oeg_signal_reg_##m_class##_##m_name = []() {                              \
		::oeg::detail::script_signals().push_back(OEGSignalInfo{ #m_name, m_arg_count });        \
		return true;                                                                           \
	}()
#define OEG_REGISTER_SIGNAL(m_class, m_name) OEG_REGISTER_SIGNAL_N(m_class, m_name, 0)

/*
 * Exposes a C++ getter/setter pair as a Godot property. Must be used at
 * namespace scope after the class definition, where the type is complete:
 *
 *   OEG_REGISTER_PROPERTY(Player, height, OEG_VALUE_DOUBLE, get_height, set_height);
 *
 * The getter must return a type supported by oeg::detail::from_value.
 */
#define OEG_REGISTER_PROPERTY(m_class, m_name, m_type, m_getter, m_setter)                      \
	static const bool oeg_property_reg_##m_class##_##m_name = []() {                            \
		::oeg::detail::script_properties().push_back(OEGPropertyInfo{                            \
				#m_name,                                                                       \
				m_type,                                                                        \
				[](void *oeg_self, OEGValue *oeg_ret) -> int32_t {                                \
					auto *oeg_object = static_cast<m_class *>(oeg_self);                         \
					*oeg_ret = ::oeg::detail::make_value(oeg_object->m_getter());                 \
					return 0;                                                                  \
				},                                                                             \
				[](void *oeg_self, const OEGValue *oeg_value) -> int32_t {                        \
					auto *oeg_object = static_cast<m_class *>(oeg_self);                         \
					using OEGPropertyType = decltype(std::declval<m_class &>().m_getter());     \
					oeg_object->m_setter(::oeg::detail::from_value<OEGPropertyType>::get(*oeg_value)); \
					return 0;                                                                  \
				} });                                                                          \
		return true;                                                                           \
	}()

} // namespace oeg

/* Defines metadata and the required entry points for one script class. */
#define OPENENGINEGAME_SCRIPT(m_class, ...)                                                                         \
	static void oeg__script_ready(void *p_instance) { static_cast<m_class *>(p_instance)->_ready(); }            \
	static void oeg__script_enter_tree(void *p_instance) { static_cast<m_class *>(p_instance)->_enter_tree(); }  \
	static void oeg__script_exit_tree(void *p_instance) { static_cast<m_class *>(p_instance)->_exit_tree(); }    \
	static void oeg__script_process(void *p_instance, double p_delta) {                                          \
		static_cast<m_class *>(p_instance)->_process(p_delta);                                                  \
	}                                                                                                           \
	static void oeg__script_physics_process(void *p_instance, double p_delta) {                                  \
		static_cast<m_class *>(p_instance)->_physics_process(p_delta);                                          \
	}                                                                                                           \
	static void oeg__script_notification(void *p_instance, int32_t p_what) {                                     \
		static_cast<m_class *>(p_instance)->_notification(p_what);                                              \
	}                                                                                                           \
	static const OEGMethodInfo oeg__script_methods[] = {                                                         \
		{ nullptr, nullptr, 0, OEG_VALUE_NIL },                                                                  \
		__VA_ARGS__                                                                                             \
	};                                                                                                          \
	static OEGScriptInfo oeg__script_info = {                                                                     \
		OEG_ABI_VERSION,                                                                                         \
		static_cast<uint32_t>(sizeof(OEGScriptInfo)),                                                            \
		0,                                                                                                      \
		static_cast<uint32_t>(sizeof(oeg__script_methods) / sizeof(OEGMethodInfo) - 1),                           \
		oeg__script_methods + 1,                                                                                 \
		0,                                                                                                      \
		nullptr,                                                                                                \
		0,                                                                                                      \
		nullptr,                                                                                                \
		m_class::oeg_class_name,                                                                                 \
		m_class::oeg_base_type,                                                                                  \
		OEG_SDK_VERSION,                                                                                         \
		{ oeg__script_ready, oeg__script_enter_tree, oeg__script_exit_tree, oeg__script_process,                     \
				oeg__script_physics_process, oeg__script_notification },                                         \
	};                                                                                                          \
	extern "C" {                                                                                                \
	OEG_SCRIPT_API OEGScriptInfo *openenginegame_script_info(void) {                                                  \
		static bool oeg__metadata_ready = false;                                                                 \
		if (!oeg__metadata_ready) {                                                                              \
			std::vector<OEGSignalInfo> &oeg_signals = ::oeg::detail::script_signals();                             \
			std::vector<OEGPropertyInfo> &oeg_properties = ::oeg::detail::script_properties();                     \
			oeg__script_info.signal_count = static_cast<uint32_t>(oeg_signals.size());                            \
			oeg__script_info.signals = oeg_signals.empty() ? nullptr : oeg_signals.data();                         \
			oeg__script_info.property_count = static_cast<uint32_t>(oeg_properties.size());                       \
			oeg__script_info.properties = oeg_properties.empty() ? nullptr : oeg_properties.data();                \
			oeg__metadata_ready = true;                                                                          \
		}                                                                                                       \
		return &oeg__script_info;                                                                                \
	}                                                                                                           \
	OEG_SCRIPT_API void *openenginegame_script_create(const OEGHostAPI *p_host, OEGObject *p_owner) {                  \
		oeg::active_host_api = p_host;                                                                            \
		m_class *instance = new m_class();                                                                      \
		instance->__oeg_bind(p_host, p_owner);                                                                   \
		return instance;                                                                                         \
	}                                                                                                           \
	OEG_SCRIPT_API void openenginegame_script_destroy(void *p_instance) {                                            \
		delete static_cast<oeg::Object *>(p_instance);                                                           \
	}                                                                                                           \
	}

/* Defines class metadata consumed by the script runtime. */
#define GDCLASS(m_class, m_inherits)                    \
public:                                                 \
	using BaseClass = m_inherits;                       \
	using OEGClass = m_class;                            \
	static constexpr const char *oeg_class_name = #m_class; \
	static constexpr const char *oeg_base_type = #m_inherits;
