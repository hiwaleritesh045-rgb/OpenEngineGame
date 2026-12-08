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

	static String get_library_suffix();
};
