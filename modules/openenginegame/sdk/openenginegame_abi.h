/**************************************************************************/
/*  openenginegame_abi.h                                                      */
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

#include <stdint.h>

/*
 * OpenEngineGame C++ scripting ABI.
 *
 * This header is the stable boundary between the engine and native script
 * libraries. Scripts are compiled against this header only; they do not link
 * against engine internals. The engine passes a function table (OEGHostAPI) to
 * the script library at load time.
 *
 * ABI rules:
 * - Never change the meaning of an existing field or function.
 * - Append new host functions at the end and bump OEG_ABI_VERSION.
 * - String pointers are UTF-8 and only valid for the duration of the call that
 *   returned them (or, for script -> engine calls, until the call returns).
 * - All functions are called on the main thread unless documented otherwise.
 */

#define OEG_ABI_VERSION 1u
#define OEG_SDK_VERSION "0.1.0"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OEGObject OEGObject;
typedef struct OEGResource OEGResource;

/* Keep in sync with OEGValue::type. */
typedef enum OEGValueType {
	OEG_VALUE_NIL = 0,
	OEG_VALUE_BOOL = 1,
	OEG_VALUE_INT = 2,
	OEG_VALUE_DOUBLE = 3,
	OEG_VALUE_STRING = 4,
	OEG_VALUE_VECTOR2 = 5,
	OEG_VALUE_VECTOR3 = 6,
	OEG_VALUE_OBJECT = 7,
	OEG_VALUE_NODE_PATH = 8,
	OEG_VALUE_CALLABLE = 9,
} OEGValueType;

typedef struct OEGValue {
	int32_t type;
	int32_t length; /* UTF-8 string length, excluding null terminator. */
	union {
		int32_t boolean;
		int64_t integer;
		double number;
		double vector2[2];
		double vector3[3];
		const char *string;
		OEGObject *object;
	} data;
} OEGValue;

typedef void (*OEGSignalCallback)(void *userdata, OEGObject *emitter, const OEGValue *args, int32_t arg_count);
typedef void (*OEGMethodCallback)(void *instance, const OEGValue *args, int32_t arg_count, OEGValue *ret);
typedef int32_t (*OEGPropertyGetCallback)(void *instance, OEGValue *ret);
typedef int32_t (*OEGPropertySetCallback)(void *instance, const OEGValue *value);

typedef struct OEGMethodInfo {
	const char *name;
	OEGMethodCallback invoke;
	int32_t argument_count; /* -1 means unknown/variadic. */
	int32_t return_type;
} OEGMethodInfo;

typedef struct OEGPropertyInfo {
	const char *name;
	int32_t type;
	OEGPropertyGetCallback get;
	OEGPropertySetCallback set;
} OEGPropertyInfo;

typedef struct OEGSignalInfo {
	const char *name;
	int32_t argument_count;
} OEGSignalInfo;

typedef struct OEGScriptCallbacks {
	void (*ready)(void *instance);
	void (*enter_tree)(void *instance);
	void (*exit_tree)(void *instance);
	void (*process)(void *instance, double delta);
	void (*physics_process)(void *instance, double delta);
	void (*notification)(void *instance, int32_t what);
} OEGScriptCallbacks;

typedef struct OEGScriptInfo {
	uint32_t abi_version;
	uint32_t struct_size;
	uint32_t flags; /* Bit 0: editor tool script (reserved). */
	uint32_t method_count;
	const OEGMethodInfo *methods;
	uint32_t property_count;
	const OEGPropertyInfo *properties;
	uint32_t signal_count;
	const OEGSignalInfo *signals;
	const char *class_name;
	const char *base_type;
	const char *sdk_version;
	OEGScriptCallbacks callbacks;
} OEGScriptInfo;

/*
 * Host API. The engine fills this table once and passes it to every script
 * library. `struct_size` protects against newer scripts running on older
 * engines: scripts must check it before using appended functions.
 */
typedef struct OEGHostAPI {
	uint32_t abi_version;
	uint32_t struct_size;

	void (*log)(int32_t level, const char *message); /* 0 = info, 1 = warning, 2 = error. */
	int32_t (*is_instance_valid)(OEGObject *object);
	const char *(*get_class_name)(OEGObject *object);
	const char *(*get_node_name)(OEGObject *object);
	OEGObject *(*get_node)(OEGObject *object, const char *path);
	OEGObject *(*get_parent)(OEGObject *object);
	int32_t (*object_call)(OEGObject *object, const char *method, const OEGValue *args, int32_t arg_count, OEGValue *ret);
	int32_t (*object_get_property)(OEGObject *object, const char *name, OEGValue *ret);
	int32_t (*object_set_property)(OEGObject *object, const char *name, const OEGValue *value);
	void (*object_emit_signal)(OEGObject *object, const char *signal, const OEGValue *args, int32_t arg_count);
	int32_t (*object_connect)(OEGObject *object, const char *signal, OEGSignalCallback callback, void *userdata);
	void (*object_disconnect)(OEGObject *object, const char *signal, OEGSignalCallback callback, void *userdata);
	OEGResource *(*load_resource)(const char *path);
	OEGObject *(*instantiate_scene)(const char *path);
	void (*object_free)(OEGObject *object);
	int32_t (*input_is_action_pressed)(const char *action);
	int32_t (*get_process_frame)(void);

	/* Reserved for forward-compatible additions. Must be zero-initialized. */
	void *reserved[8];
} OEGHostAPI;

/*
 * Required entry points exported by every compiled C++ script library.
 * Use the OPENENGINEGAME_SCRIPT macro in openenginegame_sdk.hpp to generate them.
 */
OEGScriptInfo *openenginegame_script_info(void);
void *openenginegame_script_create(const OEGHostAPI *host, OEGObject *owner);
void openenginegame_script_destroy(void *instance);

#ifdef __cplusplus
}
#endif
