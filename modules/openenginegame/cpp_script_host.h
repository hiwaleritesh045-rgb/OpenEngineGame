/**************************************************************************/
/*  cpp_script_host.h                                                     */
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
#include "core/variant/variant.h"

#include "sdk/openenginegame_abi.h"

class Object;

const OEGHostAPI *cpp_script_get_host_api();

void cpp_script_host_release_connections(void *p_script_instance);

OEGObject *cpp_script_encode_object(Object *p_object);
Object *cpp_script_decode_object(OEGObject *p_object);

Variant cpp_script_oeg_value_to_variant(const OEGValue &p_value);
void cpp_script_variants_to_oeg_args(const Variant **p_args, int p_arg_count, Vector<CharString> &r_strings, Vector<OEGValue> &r_values);
