// OpenEngineGame native C++ script demo.
// Build from the editor (C++ panel) or with tools/build_cpp_script.sh.
#include <openenginegame_sdk.hpp>

using oeg::Node3D;
using oeg::Vector3;

class Player : public Node3D {
	GDCLASS(Player, Node3D)

	int bumps = 0;
	double height = 0.0;

public:
	double get_height() const { return height; }
	void set_height(double p_height) { height = p_height; }

	void _ready() override {
		oeg::log_info("Player C++ script ready");
		set_position(Vector3{ 0.0, 1.0, 0.0 });

		// Native -> GDScript call: the parent node is the GDScript test harness.
		oeg::Node parent = get_parent();
		if (parent.is_valid()) {
			parent.call("from_cpp", 7);
		}
	}

	void _process(double delta) override {
		height += delta;
		const Vector3 pos = get_position();
		set_position(Vector3{ pos.x, height + 1.0, pos.z });
	}

	void _physics_process(double /*delta*/) override {}

	// Callable from GDScript: $Player.bump()
	void bump() {
		bumps++;
		emit_signal("bumped", bumps);
	}

	void _notification(int what) override {
		(void)what;
	}

	int get_bumps() const { return bumps; }
};

// Exposes bump() to GDScript/C# through ScriptInstance::callp().
OPENENGINEGAME_SCRIPT(Player, OEG_EXPORT_METHOD(Player, bump))

// Exposed to the inspector and to GDScript/C# as a normal property.
OEG_REGISTER_PROPERTY(Player, height, OEG_VALUE_DOUBLE, get_height, set_height);
// Registered as a real Godot signal on the owner node.
OEG_REGISTER_SIGNAL_N(Player, bumped, 1);
