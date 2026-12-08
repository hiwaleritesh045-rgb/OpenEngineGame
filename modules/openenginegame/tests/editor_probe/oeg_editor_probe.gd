@tool
extends EditorPlugin

## Test-only editor plugin. It loads the demo C++ script through the editor
## resource system and checks that the native language metadata is available.
## The script quits the editor with exit code 0 or 1 after reporting results.

const FRAMES_BEFORE_CHECKS := 30

var _frames := 0

func _enter_tree() -> void:
	print("OEG_EDITOR_PROBE: plugin entered")
	set_process(true)

func _process(_delta: float) -> void:
	_frames += 1
	if _frames < FRAMES_BEFORE_CHECKS:
		return
	set_process(false)
	_run_checks()

func _check(condition: bool, label: String, failures: Array[String]) -> void:
	if condition:
		print("OEG_EDITOR_PROBE PASS: ", label)
	else:
		failures.append(label)
		print("OEG_EDITOR_PROBE FAIL: ", label)

func _method_names(script: Script) -> Array[String]:
	var names: Array[String] = []
	for method in script.get_script_method_list():
		names.append(String(method.get("name", "")))
	return names

func _property_names(script: Script) -> Array[String]:
	var names: Array[String] = []
	for property in script.get_script_property_list():
		names.append(String(property.get("name", "")))
	return names

func _signal_names(script: Script) -> Array[String]:
	var names: Array[String] = []
	for signal_info in script.get_script_signal_list():
		names.append(String(signal_info.get("name", "")))
	return names

func _run_checks() -> void:
	var failures: Array[String] = []

	var extensions := ResourceLoader.get_recognized_extensions_for_type("Script")
	_check("cpp" in extensions, ".cpp is registered for Script resources", failures)

	var script := ResourceLoader.load("res://scripts/player.cpp", "", ResourceLoader.CACHE_MODE_IGNORE) as Script
	_check(script != null, ".cpp resource loads as a Script", failures)
	if script == null:
		_finish(failures)
		return

	print("OEG_EDITOR_PROBE class=", script.get_class(), " path=", script.resource_path, " base=", script.get_instance_base_type())
	_check(script.get_class() == "CppScript", "resource class is CppScript", failures)
	_check(script.can_instantiate(), "script reports can_instantiate()", failures)
	_check(script.get_instance_base_type() == "Node3D", "instance base type is Node3D", failures)
	_check(script.has_source_code(), "script exposes its source code", failures)
	_check(script.resource_path == "res://scripts/player.cpp", "resource path is preserved", failures)

	var methods := _method_names(script)
	_check("bump" in methods, "exported method bump is listed", failures)
	_check("_process" in methods, "virtual _process is listed", failures)

	var properties := _property_names(script)
	_check("height" in properties, "registered property height is listed", failures)

	var signals := _signal_names(script)
	_check("bumped" in signals, "registered signal bumped is listed", failures)

	_finish(failures)

func _finish(failures: Array[String]) -> void:
	if failures.is_empty():
		print("OEG_EDITOR_TEST_RESULT: OK")
		get_tree().quit(0)
	else:
		print("OEG_EDITOR_TEST_RESULT: FAILED count=", failures.size())
		for failure in failures:
			print("OEG_EDITOR_TEST_FAILURE: ", failure)
		get_tree().quit(1)
