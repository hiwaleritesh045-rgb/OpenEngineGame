/**************************************************************************/
/*  cpp_script_compiler.cpp                                               */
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

#include "cpp_script_compiler.h"

#include "cpp_script_sdk_embedded.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/os.h"
#include "core/string/print_string.h"

namespace {

String _globalize(const String &p_path) {
	ProjectSettings *settings = ProjectSettings::get_singleton();
	if (!settings) {
		return String();
	}
	return settings->globalize_path(p_path);
}

Error _make_dir(const String &p_global_path) {
	if (p_global_path.is_empty()) {
		return ERR_UNCONFIGURED;
	}
	Error err = DirAccess::make_dir_recursive_absolute(p_global_path);
	if (err != OK && err != ERR_ALREADY_EXISTS) {
		return err;
	}
	return OK;
}

Error _write_if_changed(const String &p_path, const String &p_content) {
	Error read_error = OK;
	String old = FileAccess::get_file_as_string(p_path, &read_error);
	if (read_error == OK && old == p_content) {
		return OK;
	}

	Error err = OK;
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::WRITE, &err);
	if (file.is_null()) {
		return err == OK ? ERR_CANT_CREATE : err;
	}
	file->store_string(p_content);
	return OK;
}

String _find_compiler() {
	String configured = OS::get_singleton()->get_environment("OEG_CXX");
	if (!configured.is_empty()) {
		return configured;
	}

	Vector<String> directories = OS::get_singleton()->get_environment("PATH").split(":");
	directories.push_back("/usr/bin");
	directories.push_back("/usr/local/bin");

	const char *names[] = { "clang++", "g++", "c++" };
	for (const String &directory : directories) {
		if (directory.is_empty()) {
			continue;
		}
		for (const char *name : names) {
			String candidate = directory.path_join(name);
			if (FileAccess::exists(candidate)) {
				return candidate;
			}
		}
	}
	return String();
}

String _sanitize_name(const String &p_name) {
	String out;
	for (int i = 0; i < p_name.length(); i++) {
		char32_t c = p_name[i];
		if ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '_' || c == '-') {
			out += String::chr(c);
		} else {
			out += "_";
		}
	}
	if (out.is_empty()) {
		out = "script";
	}
	return out;
}

String _sdk_fingerprint() {
	return String::utf8(oeg_sdk_abi_header).md5_text() + String::utf8(oeg_sdk_cpp_header).md5_text();
}

String _script_fingerprint(const String &p_source_code) {
	return (p_source_code + _sdk_fingerprint()).md5_text();
}

Error _load_library(const String &p_library_path, CppCompileResult &r_result) {
	void *handle = nullptr;
	Error err = OS::get_singleton()->open_dynamic_library(p_library_path, handle);
	if (err != OK || !handle) {
		r_result.error = vformat("Cannot load compiled script library '%s' (error %d).", p_library_path, (int)err);
		return err != OK ? err : ERR_CANT_OPEN;
	}

	void *info_symbol = nullptr;
	err = OS::get_singleton()->get_dynamic_library_symbol_handle(handle, "openenginegame_script_info", info_symbol);
	if (err != OK || !info_symbol) {
		OS::get_singleton()->close_dynamic_library(handle);
		r_result.error = "Compiled script does not export openenginegame_script_info.";
		return ERR_INVALID_DATA;
	}

	void *create_symbol = nullptr;
	err = OS::get_singleton()->get_dynamic_library_symbol_handle(handle, "openenginegame_script_create", create_symbol);
	if (err != OK || !create_symbol) {
		OS::get_singleton()->close_dynamic_library(handle);
		r_result.error = "Compiled script does not export openenginegame_script_create.";
		return ERR_INVALID_DATA;
	}

	void *destroy_symbol = nullptr;
	err = OS::get_singleton()->get_dynamic_library_symbol_handle(handle, "openenginegame_script_destroy", destroy_symbol);
	if (err != OK || !destroy_symbol) {
		OS::get_singleton()->close_dynamic_library(handle);
		r_result.error = "Compiled script does not export openenginegame_script_destroy.";
		return ERR_INVALID_DATA;
	}

	using InfoFn = OEGScriptInfo *(*)();
	OEGScriptInfo *info = ((InfoFn)info_symbol)();
	if (!info) {
		OS::get_singleton()->close_dynamic_library(handle);
		r_result.error = "openenginegame_script_info returned null.";
		return ERR_INVALID_DATA;
	}
	if (info->abi_version != OEG_ABI_VERSION || info->struct_size < sizeof(OEGScriptInfo)) {
		OS::get_singleton()->close_dynamic_library(handle);
		r_result.error = vformat("Script ABI mismatch: script=%u/%u engine=%u/%u.", info->abi_version, info->struct_size, OEG_ABI_VERSION, (uint32_t)sizeof(OEGScriptInfo));
		return ERR_INVALID_DATA;
	}
	if (!info->class_name || !info->base_type || info->class_name[0] == '\0' || info->base_type[0] == '\0') {
		OS::get_singleton()->close_dynamic_library(handle);
		r_result.error = "Compiled script metadata is missing its class or base type.";
		return ERR_INVALID_DATA;
	}
	if ((info->method_count > 0 && !info->methods) || (info->property_count > 0 && !info->properties) || (info->signal_count > 0 && !info->signals)) {
		OS::get_singleton()->close_dynamic_library(handle);
		r_result.error = "Compiled script metadata contains null arrays.";
		return ERR_INVALID_DATA;
	}

	r_result.library_path = p_library_path;
	r_result.library_handle = handle;
	r_result.info = info;
	r_result.create_func = (void *(*)(const OEGHostAPI *, OEGObject *))create_symbol;
	r_result.destroy_func = (void (*)(void *))destroy_symbol;
	return OK;
}

Error _load_prebuilt_script(const String &p_source_path, const String &p_source_code, CppCompileResult &r_result) {
	const String library_name = CppScriptCompiler::get_prebuilt_library_name(p_source_path, p_source_code);
	const String resource_path = "res://openenginegame_prebuilt/" + library_name;

	if (!FileAccess::exists(resource_path)) {
		r_result.error = vformat("No C++ compiler is available on this platform, and no prebuilt script library was found at '%s'. Cross-compile the script for the target platform during export.", resource_path);
		return ERR_FILE_NOT_FOUND;
	}

	PackedByteArray bytes = FileAccess::get_file_as_bytes(resource_path);
	if (bytes.is_empty()) {
		r_result.error = vformat("Prebuilt script library '%s' is empty or cannot be read.", resource_path);
		return ERR_FILE_CANT_READ;
	}

	const String user_dir = "user://openenginegame/prebuilt";
	Error err = _make_dir(_globalize(user_dir));
	if (err != OK) {
		r_result.error = vformat("Cannot create the prebuilt script cache directory '%s' (error %d).", user_dir, (int)err);
		return err;
	}

	const String user_path = user_dir.path_join(library_name);
	if (FileAccess::get_file_as_bytes(user_path) != bytes) {
		Ref<FileAccess> file = FileAccess::open(user_path, FileAccess::WRITE, &err);
		if (file.is_null()) {
			r_result.error = vformat("Cannot write the prebuilt script library to '%s' (error %d).", user_path, (int)err);
			return err == OK ? ERR_CANT_CREATE : err;
		}
		file->store_buffer(bytes.ptr(), bytes.size());
		if (file->get_error() != OK) {
			r_result.error = vformat("Failed to write the prebuilt script library to '%s'.", user_path);
			return ERR_CANT_CREATE;
		}
	}

	print_verbose(vformat("OpenEngineGame: loading prebuilt C++ script library '%s' for '%s'.", resource_path, p_source_path));
	return _load_library(_globalize(user_path), r_result);
}

} // namespace

String CppScriptCompiler::get_library_suffix() {
#if defined(WINDOWS_ENABLED)
	return "dll";
#elif defined(MACOS_ENABLED)
	return "dylib";
#else
	return "so";
#endif
}

Error CppScriptCompiler::compile_and_load(const String &p_source_path, const String &p_source_code, CppCompileResult &r_result) {
	r_result = CppCompileResult();

	String project_sdk_dir = _globalize("res://.openenginegame/sdk");
	String project_cache_dir = _globalize("res://.openenginegame/cache");
	if (project_sdk_dir.is_empty() || project_cache_dir.is_empty()) {
		r_result.error = "No project is loaded; cannot resolve res:// paths for the C++ compiler.";
		return ERR_UNCONFIGURED;
	}

	const bool prebuilt_only = OS::get_singleton()->get_environment("OEG_PREBUILT_ONLY") == "1";
	String compiler;
#if !defined(WINDOWS_ENABLED) && !defined(ANDROID_ENABLED) && !defined(IOS_ENABLED)
	compiler = _find_compiler();
#endif

	// Platforms without a runtime compiler (notably Android) load a library
	// that was cross-compiled during export and shipped inside the project.
	if (prebuilt_only || compiler.is_empty()) {
		Error prebuilt_error = _load_prebuilt_script(p_source_path, p_source_code, r_result);
		if (prebuilt_error == OK) {
			return OK;
		}
#ifdef WINDOWS_ENABLED
		r_result.error = "Native C++ script compilation on Windows requires the MSVC build path, which is not implemented yet. No prebuilt script library was available either.";
		return ERR_UNAVAILABLE;
#else
		return prebuilt_error;
#endif
	}

	Error err = _make_dir(project_sdk_dir);
	if (err == OK) {
		err = _make_dir(project_cache_dir);
	}
	if (err != OK) {
		r_result.error = vformat("Cannot create the C++ build directories under res://.openenginegame (error %d).", (int)err);
		return err;
	}

	err = _write_if_changed(project_sdk_dir.path_join("openenginegame_abi.h"), String::utf8(oeg_sdk_abi_header));
	if (err == OK) {
		err = _write_if_changed(project_sdk_dir.path_join("openenginegame_sdk.hpp"), String::utf8(oeg_sdk_cpp_header));
	}
	if (err != OK) {
		r_result.error = "Cannot write the embedded OpenEngineGame SDK headers.";
		return err;
	}

	const String sdk_fingerprint = _sdk_fingerprint();
	// The cache key must distinguish architectures and toolchains, otherwise a
	// project copied between two machines could load an incompatible library.
	const String toolchain_fingerprint = compiler + "|" + OS::get_singleton()->get_executable_path();
	const String hash = (p_source_code + sdk_fingerprint + toolchain_fingerprint).md5_text();
	const String base_name = p_source_path.is_empty() ? String("script") : p_source_path.get_file().get_basename();
	const String library_name = _sanitize_name(base_name) + "_" + hash.substr(0, 16) + "." + get_library_suffix();
	const String library_path = project_cache_dir.path_join(library_name);

	if (!FileAccess::exists(library_path)) {
		String compile_source = _globalize(p_source_path);
		if (compile_source.is_empty() || !FileAccess::exists(compile_source)) {
			compile_source = project_cache_dir.path_join(_sanitize_name(base_name) + "_" + hash.substr(0, 16) + ".cpp");
			err = _write_if_changed(compile_source, p_source_code);
			if (err != OK) {
				r_result.error = "Cannot write the source file for the C++ compiler.";
				return err;
			}
		}

		List<String> args;
		args.push_back("-std=c++17");
		args.push_back("-shared");
		args.push_back("-fPIC");
		args.push_back("-fvisibility=hidden");
		args.push_back("-O2");
		args.push_back("-Wno-unused-parameter");
		args.push_back("-I" + project_sdk_dir);
		args.push_back("-o");
		args.push_back(library_path);
		args.push_back(compile_source);

		String output;
		int exit_code = -1;
		err = OS::get_singleton()->execute(compiler, args, &output, &exit_code, true);
		r_result.compiler_output = output;
		if (err != OK || exit_code != 0) {
			r_result.error = vformat("C++ compilation failed (exit code %d).\n%s", exit_code, output.strip_edges());
			return err != OK ? err : ERR_COMPILATION_FAILED;
		}
		if (!FileAccess::exists(library_path)) {
			r_result.error = "The C++ compiler reported success but did not produce a shared library.";
			return ERR_CANT_CREATE;
		}
	}

	return _load_library(library_path, r_result);
}

Error CppScriptCompiler::ensure_sdk_headers(const String &p_sdk_dir, String &r_error) {
	if (p_sdk_dir.is_empty()) {
		r_error = "SDK directory path is empty.";
		return ERR_INVALID_PARAMETER;
	}

	Error err = _make_dir(p_sdk_dir);
	if (err != OK) {
		r_error = vformat("Cannot create SDK directory '%s' (error %d).", p_sdk_dir, (int)err);
		return err;
	}

	err = _write_if_changed(p_sdk_dir.path_join("openenginegame_abi.h"), String::utf8(oeg_sdk_abi_header));
	if (err == OK) {
		err = _write_if_changed(p_sdk_dir.path_join("openenginegame_sdk.hpp"), String::utf8(oeg_sdk_cpp_header));
	}
	if (err != OK) {
		r_error = "Cannot write the embedded OpenEngineGame SDK headers.";
		return err;
	}

	return OK;
}

String CppScriptCompiler::find_compiler() {
	return _find_compiler();
}

String CppScriptCompiler::get_dependency_fingerprint(const String &p_source_path, const String &p_source_code) {
	const String sdk_fingerprint = _sdk_fingerprint();
	const String compiler = _find_compiler();
	const String toolchain_fingerprint = compiler + "|" + OS::get_singleton()->get_executable_path();
	const String hash = (p_source_code + sdk_fingerprint + toolchain_fingerprint).md5_text();
	return hash;
}

String CppScriptCompiler::get_prebuilt_library_name(const String &p_source_path, const String &p_source_code) {
	const String base_name = p_source_path.is_empty() ? String("script") : p_source_path.get_file().get_basename();
	const String hash = _script_fingerprint(p_source_code);
	return _sanitize_name(base_name) + "_" + hash.substr(0, 16) + "." + get_library_suffix();
}
