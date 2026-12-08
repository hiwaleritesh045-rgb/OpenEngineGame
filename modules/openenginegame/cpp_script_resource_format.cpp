/**************************************************************************/
/*  cpp_script_resource_format.cpp                                        */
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

#include "cpp_script_resource_format.h"

#include "cpp_script.h"
#include "cpp_script_language.h"

#include "core/io/file_access.h"
#include "core/object/script_language.h"

Ref<Resource> ResourceFormatLoaderCppScript::load(const String &p_path, const String &p_original_path, Error *r_error, bool p_use_sub_threads, float *r_progress, CacheMode p_cache_mode) {
	Ref<CppScript> script;
	script.instantiate();
	script->set_path(p_path);
	Error err = script->load_from_path(p_path);
	if (r_error) {
		// Keep the resource alive even when compilation fails so that the editor
		// can display diagnostics instead of silently dropping the script.
		*r_error = OK;
	}
	if (err != OK) {
		ERR_PRINT(vformat("OpenEngineGame C++ script '%s' loaded with errors: %s", p_path, script->get_compile_error()));
	}
	return script;
}

void ResourceFormatLoaderCppScript::get_recognized_extensions(List<String> *p_extensions) const {
	p_extensions->push_back("cpp");
}

bool ResourceFormatLoaderCppScript::handles_type(const String &p_type) const {
	return p_type == "Script" || p_type == "CppScript";
}

String ResourceFormatLoaderCppScript::get_resource_type(const String &p_path) const {
	if (p_path.get_extension().to_lower() == "cpp") {
		return "CppScript";
	}
	return String();
}

void ResourceFormatLoaderCppScript::get_classes_used(const String &p_path, HashSet<StringName> *r_classes) {
	String base_type;
	String class_name = CppScriptLanguage::get_singleton()->get_global_class_name(p_path, &base_type);
	if (!class_name.is_empty()) {
		r_classes->insert(class_name);
	}
	if (!base_type.is_empty()) {
		r_classes->insert(base_type);
	}
}

Error ResourceFormatSaverCppScript::save(const Ref<Resource> &p_resource, const String &p_path, uint32_t p_flags) {
	Ref<CppScript> script = p_resource;
	ERR_FAIL_COND_V(script.is_null(), ERR_INVALID_PARAMETER);

	Error err = OK;
	Ref<FileAccess> file = FileAccess::open(p_path, FileAccess::WRITE, &err);
	ERR_FAIL_COND_V_MSG(file.is_null(), err, vformat("Cannot open '%s' for writing.", p_path));
	file->store_string(script->get_source_code());
	if (file->get_error() != OK && file->get_error() != ERR_FILE_EOF) {
		return ERR_CANT_CREATE;
	}

	if (ScriptServer::is_reload_scripts_on_save_enabled()) {
		CppScriptLanguage::get_singleton()->reload_tool_script(p_resource);
	}
	return OK;
}

void ResourceFormatSaverCppScript::get_recognized_extensions(const Ref<Resource> &p_resource, List<String> *p_extensions) const {
	Ref<CppScript> script = p_resource;
	if (script.is_valid()) {
		p_extensions->push_back("cpp");
	}
}

bool ResourceFormatSaverCppScript::recognize(const Ref<Resource> &p_resource) const {
	return Ref<CppScript>(p_resource).is_valid();
}
