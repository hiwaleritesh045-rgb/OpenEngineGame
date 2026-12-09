/**************************************************************************/
/*  cpp_script_compiler.h                                                 */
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

#include "core/string/ustring.h"

#include "sdk/openenginegame_abi.h"

struct CppCompileResult {
	String library_path;
	String compiler_output;
	String error;
	void *library_handle = nullptr;
	OEGScriptInfo *info = nullptr;
	void *(*create_func)(const OEGHostAPI *, OEGObject *) = nullptr;
	void (*destroy_func)(void *) = nullptr;
};

class CppScriptCompiler {
public:
	/*
	 * Compiles p_source_code into a cached shared library and loads it. The
	 * returned handle and metadata stay valid for the lifetime of the process.
	 * The compiler executable can be overridden with the OEG_CXX environment
	 * variable.
	 */
	static Error compile_and_load(const String &p_source_path, const String &p_source_code, CppCompileResult &r_result);

	/*
	 * Ensures the embedded SDK headers are written to p_sdk_dir.
	 * Returns OK on success, or an error code if the directory cannot be created
	 * or the headers cannot be written. Sets r_error with a description on failure.
	 */
	static Error ensure_sdk_headers(const String &p_sdk_dir, String &r_error);

	/*
	 * Finds a suitable C++ compiler (clang++, g++, or c++) from PATH or OEG_CXX.
	 * Returns the compiler path on success, or an empty string if none is found.
	 */
	static String find_compiler();

	/*
	 * Returns a fingerprint string that changes when the SDK headers or the
	 * compiler toolchain change. Use this as part of a cache key to invalidate
	 * compiled script caches when the SDK or toolchain is updated.
	 */
	static String get_dependency_fingerprint(const String &p_source_path, const String &p_source_code);

	/*
	 * Returns the file name expected for a prebuilt (cross-compiled) script
	 * library. Platforms without a runtime C++ compiler (e.g. Android) load
	 * these from res://openenginegame_prebuilt/.
	 */
	static String get_prebuilt_library_name(const String &p_source_path, const String &p_source_code);

	static String get_library_suffix();
};
