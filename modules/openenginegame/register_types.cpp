/**************************************************************************/
/*  register_types.cpp                                                    */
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

#include "register_types.h"

#include "cpp_script.h"
#include "cpp_script_language.h"
#include "cpp_script_resource_format.h"

#include "core/io/resource_loader.h"
#include "core/io/resource_saver.h"
#include "core/object/class_db.h"

#ifdef TOOLS_ENABLED
#include "editor/cpp_script_editor_plugin.h"
#include "editor/plugins/editor_plugin.h"
#endif

static CppScriptLanguage *cpp_script_language = nullptr;
static Ref<ResourceFormatLoaderCppScript> cpp_script_loader;
static Ref<ResourceFormatSaverCppScript> cpp_script_saver;

void initialize_openenginegame_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SERVERS) {
		GDREGISTER_CLASS(CppScript);

		cpp_script_language = memnew(CppScriptLanguage);
		ScriptServer::register_language(cpp_script_language);

		cpp_script_loader.instantiate();
		ResourceLoader::add_resource_format_loader(cpp_script_loader);

		cpp_script_saver.instantiate();
		ResourceSaver::add_resource_format_saver(cpp_script_saver);
	}

#ifdef TOOLS_ENABLED
	if (p_level == MODULE_INITIALIZATION_LEVEL_EDITOR) {
		EditorPlugins::add_by_type<CppScriptEditorPlugin>();
	}
#endif
}

void uninitialize_openenginegame_module(ModuleInitializationLevel p_level) {
	if (p_level == MODULE_INITIALIZATION_LEVEL_SERVERS) {
		ResourceSaver::remove_resource_format_saver(cpp_script_saver);
		cpp_script_saver.unref();

		ResourceLoader::remove_resource_format_loader(cpp_script_loader);
		cpp_script_loader.unref();

		ScriptServer::unregister_language(cpp_script_language);
		memdelete(cpp_script_language);
		cpp_script_language = nullptr;
	}
}
