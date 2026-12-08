// Standalone ABI smoke test for the OpenEngineGame C++ scripting SDK.
// It does not link against Godot; it emulates the host function table and
// verifies that a compiled script library can be loaded, introspected and run.
#include "openenginegame_abi.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <dlfcn.h>

static int failures = 0;
static int signal_count = 0;
static double last_x = 0.0;
static double last_y = 0.0;
static double last_z = 0.0;

#define CHECK(condition)                                              \
	do {                                                              \
		if (!(condition)) {                                           \
			std::fprintf(stderr, "FAIL: %s\n", #condition);           \
			failures++;                                               \
		}                                                             \
	} while (0)

static void host_log(int32_t level, const char *message) {
	std::printf("[log %d] %s\n", level, message);
}

static int32_t host_is_valid(OEGObject *object) {
	return object != nullptr;
}

static const char *host_class_name(OEGObject *) {
	return "Node3D";
}

static const char *host_node_name(OEGObject *) {
	return "Player";
}

static OEGObject *host_get_node(OEGObject *, const char *) {
	return nullptr;
}

static OEGObject *host_get_parent(OEGObject *) {
	return nullptr;
}

static int32_t host_call(OEGObject *, const char *, const OEGValue *, int32_t, OEGValue *) {
	return 1;
}

static int32_t host_get_property(OEGObject *, const char *name, OEGValue *ret) {
	if (std::strcmp(name, "position") == 0) {
		ret->type = OEG_VALUE_VECTOR3;
		ret->data.vector3[0] = last_x;
		ret->data.vector3[1] = last_y;
		ret->data.vector3[2] = last_z;
		return 0;
	}
	return 1;
}

static int32_t host_set_property(OEGObject *, const char *name, const OEGValue *value) {
	if (std::strcmp(name, "position") == 0 && value->type == OEG_VALUE_VECTOR3) {
		last_x = value->data.vector3[0];
		last_y = value->data.vector3[1];
		last_z = value->data.vector3[2];
		return 0;
	}
	return 1;
}

static void host_emit_signal(OEGObject *, const char *signal, const OEGValue *args, int32_t arg_count) {
	if (std::strcmp(signal, "bumped") == 0) {
		signal_count++;
	}
	std::printf("signal=%s args=%d first=%lld\n", signal, arg_count,
			arg_count > 0 ? static_cast<long long>(args[0].data.integer) : -1LL);
}

static int32_t host_connect(OEGObject *, const char *, OEGSignalCallback, void *) {
	return 0;
}

static void host_disconnect(OEGObject *, const char *, OEGSignalCallback, void *) {
}

static OEGResource *host_load_resource(const char *) {
	return nullptr;
}

static OEGObject *host_instantiate_scene(const char *) {
	return nullptr;
}

static void host_free(OEGObject *) {
}

static int32_t host_action(const char *) {
	return 0;
}

static int32_t host_frame() {
	return 0;
}

int main(int argc, char **argv) {
	if (argc != 2) {
		std::fprintf(stderr, "usage: %s <libscript.so>\n", argv[0]);
		return 2;
	}

	void *library = dlopen(argv[1], RTLD_NOW | RTLD_LOCAL);
	if (!library) {
		std::fprintf(stderr, "dlopen failed: %s\n", dlerror());
		return 1;
	}

	auto get_info = reinterpret_cast<OEGScriptInfo *(*)()>(dlsym(library, "openenginegame_script_info"));
	auto create = reinterpret_cast<void *(*)(const OEGHostAPI *, OEGObject *)>(dlsym(library, "openenginegame_script_create"));
	auto destroy = reinterpret_cast<void (*)(void *)>(dlsym(library, "openenginegame_script_destroy"));
	CHECK(get_info != nullptr);
	CHECK(create != nullptr);
	CHECK(destroy != nullptr);
	if (!get_info || !create || !destroy) {
		return 1;
	}

	OEGHostAPI host{};
	host.abi_version = OEG_ABI_VERSION;
	host.struct_size = sizeof(OEGHostAPI);
	host.log = host_log;
	host.is_instance_valid = host_is_valid;
	host.get_class_name = host_class_name;
	host.get_node_name = host_node_name;
	host.get_node = host_get_node;
	host.get_parent = host_get_parent;
	host.object_call = host_call;
	host.object_get_property = host_get_property;
	host.object_set_property = host_set_property;
	host.object_emit_signal = host_emit_signal;
	host.object_connect = host_connect;
	host.object_disconnect = host_disconnect;
	host.load_resource = host_load_resource;
	host.instantiate_scene = host_instantiate_scene;
	host.object_free = host_free;
	host.input_is_action_pressed = host_action;
	host.get_process_frame = host_frame;

	OEGScriptInfo *info = get_info();
	CHECK(info != nullptr);
	CHECK(info->abi_version == OEG_ABI_VERSION);
	CHECK(info->struct_size == sizeof(OEGScriptInfo));
	CHECK(std::strcmp(info->class_name, "Player") == 0);
	CHECK(std::strcmp(info->base_type, "Node3D") == 0);
	CHECK(info->method_count == 1);
	CHECK(std::strcmp(info->methods[0].name, "bump") == 0);
	CHECK(info->signal_count == 1);
	CHECK(std::strcmp(info->signals[0].name, "bumped") == 0);
	CHECK(info->property_count == 1);
	CHECK(std::strcmp(info->properties[0].name, "height") == 0);
	CHECK(info->properties[0].get != nullptr);
	CHECK(info->properties[0].set != nullptr);
	CHECK(info->callbacks.ready != nullptr);
	CHECK(info->callbacks.process != nullptr);

	OEGObject *fake_owner = reinterpret_cast<OEGObject *>(static_cast<uintptr_t>(1));
	void *instance = create(&host, fake_owner);
	CHECK(instance != nullptr);

	info->callbacks.ready(instance);
	CHECK(std::fabs(last_y - 1.0) < 0.0001);
	info->callbacks.process(instance, 0.5);
	CHECK(std::fabs(last_y - 1.5) < 0.0001);

	OEGValue property_value{};
	CHECK(info->properties[0].get(instance, &property_value) == 0);
	CHECK(property_value.type == OEG_VALUE_DOUBLE);
	CHECK(std::fabs(property_value.data.number - 0.5) < 0.0001);
	OEGValue new_property_value{};
	new_property_value.type = OEG_VALUE_DOUBLE;
	new_property_value.data.number = 2.0;
	CHECK(info->properties[0].set(instance, &new_property_value) == 0);
	CHECK(info->properties[0].get(instance, &property_value) == 0);
	CHECK(std::fabs(property_value.data.number - 2.0) < 0.0001);
	info->callbacks.process(instance, 0.5);
	CHECK(std::fabs(last_y - 3.5) < 0.0001);

	OEGValue ret{};
	info->methods[0].invoke(instance, nullptr, 0, &ret);
	CHECK(signal_count == 1);

	destroy(instance);
	dlclose(library);

	if (failures == 0) {
		std::printf("SDK ABI test passed\n");
		return 0;
	}
	std::printf("SDK ABI test failed: %d error(s)\n", failures);
	return 1;
}
