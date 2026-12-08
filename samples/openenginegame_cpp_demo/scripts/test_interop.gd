# GDScript <-> native C++ interop test for OpenEngineGame.
# Run with: godot --headless --path samples/openenginegame_cpp_demo
extends Node

var got_signal := false
var signal_count := -1
var cpp_calls := 0
var failures: PackedStringArray = []

func _check(condition: bool, message: String) -> void:
	if condition:
		print("OEG_TEST PASS: ", message)
	else:
		print("OEG_TEST FAIL: ", message)
		failures.append(message)

func from_cpp(value: int) -> void:
	cpp_calls = value
	print("OEG_TEST native_to_gdscript=", value)

func _ready() -> void:
	var player = get_node("Player")
	var script = player.get_script()

	_check(cpp_calls == 7, "C++ called a GDScript method on its parent")
	_check(script != null, "native script resource is attached")
	if script == null:
		print("OEG_TEST_RESULT: FAILED (native script did not compile)")
		get_tree().quit(1)
		return
	if script != null:
		print("OEG_TEST script_path=", script.resource_path)
		print("OEG_TEST script_class=", script.get_class())
		_check(script.resource_path.ends_with("scripts/player.cpp"), "script path is player.cpp")
		_check(script.can_instantiate(), "script compiled and can be instantiated")

	_check(player.has_method("bump"), "exported C++ method is visible to GDScript")
	_check(player.has_method("_process"), "virtual _process is visible")

	var property_names: Array[StringName] = []
	for property in player.get_property_list():
		property_names.append(property.name)
	_check(property_names.has(&"height"), "registered C++ property appears in property list")

	player.connect("bumped", Callable(self, "_on_bumped"))
	player.set("height", 2.5)
	var height = player.get("height")
	print("OEG_TEST height=", height)
	_check(is_equal_approx(float(height), 2.5), "C++ property get/set round-trips through GDScript")

	player.call("bump")
	_check(got_signal, "C++ emit_signal reached GDScript connection")
	_check(signal_count == 1, "C++ signal argument is 1")

	var initial_position: Vector3 = player.position
	print("OEG_TEST position_initial=", initial_position)
	await get_tree().process_frame
	await get_tree().process_frame
	await get_tree().process_frame
	var later_position: Vector3 = player.position
	print("OEG_TEST position_later=", later_position)
	_check(later_position.y > initial_position.y, "C++ _process updated node position")

	if failures.is_empty():
		print("OEG_TEST_RESULT: OK")
		get_tree().quit(0)
	else:
		print("OEG_TEST_RESULT: FAILED (", failures.size(), ")")
		get_tree().quit(1)

func _on_bumped(count: int) -> void:
	got_signal = true
	signal_count = count
	print("OEG_TEST bumped count=", count)
