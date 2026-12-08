/**************************************************************************/
/*  cpp_script_editor_plugin.cpp                                          */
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

#include "cpp_script_editor_plugin.h"

#include "../cpp_script.h"
#include "../cpp_script_language.h"

#include "core/object/callable_mp.h"

void CppScriptEditorPlugin::_rebuild_all() {
	CppScriptLanguage *language = CppScriptLanguage::get_singleton();
	if (language) {
		language->reload_all_scripts();
	}
}

String CppScriptEditorPlugin::get_plugin_name() const {
	return "CppScript";
}

void CppScriptEditorPlugin::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			if (!menu_added) {
				add_tool_menu_item("Rebuild C++ Scripts", callable_mp(this, &CppScriptEditorPlugin::_rebuild_all));
				menu_added = true;
				print_verbose("OpenEngineGame: C++ script editor plugin initialized.");
			}
		} break;
		case NOTIFICATION_EXIT_TREE: {
			if (menu_added) {
				remove_tool_menu_item("Rebuild C++ Scripts");
				menu_added = false;
			}
		} break;
	}
}

CppScriptEditorPlugin::CppScriptEditorPlugin() {
}

CppScriptEditorPlugin::~CppScriptEditorPlugin() {
}
