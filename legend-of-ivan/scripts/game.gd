extends Node
## Global game state, input setup.

var main: Node
var max_hp := 6
var hp := 6
var coins := 0
var keys := 0
var has_sword := false
var kills := 0
var play_time := 0.0
var boss_defeated := false
var current_map := "overworld"
var collected := {}
var opened := {}
var args := {}
var _input_block_until := 0
var _hit_stop_id := 0

const FEEDBACK := {"small": [0.15, 0.0], "medium": [0.4, 0.05], "large": [0.8, 0.12]}

## Juice for one impact: camera shake (trauma) plus a short real-time hit-stop.
func feedback(tier: String) -> void:
	var f: Array = FEEDBACK[tier]
	if main and main.world and main.world.player:
		main.world.player.add_trauma(f[0])
	if f[1] > 0.0:
		hit_stop(f[1])

func hit_stop(duration: float, slow := 0.05) -> void:
	_hit_stop_id += 1
	var my_id := _hit_stop_id
	Engine.time_scale = slow
	await get_tree().create_timer(duration, true, false, true).timeout
	if my_id == _hit_stop_id:
		Engine.time_scale = 1.0

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	for a in OS.get_cmdline_user_args():
		var s := String(a).trim_prefix("--")
		var parts := s.split("=", true, 1)
		args[parts[0]] = parts[1] if parts.size() > 1 else "1"
	_setup_input()

func reset() -> void:
	_hit_stop_id += 1
	Engine.time_scale = 1.0
	max_hp = 6
	hp = 6
	coins = 0
	keys = 0
	has_sword = false
	kills = 0
	play_time = 0.0
	boss_defeated = false
	current_map = "overworld"
	collected.clear()
	opened.clear()

func input_blocked() -> bool:
	return Time.get_ticks_msec() < _input_block_until

func block_input(ms := 200) -> void:
	_input_block_until = Time.get_ticks_msec() + ms

func message(text: String) -> void:
	if main and main.hud:
		main.hud.show_message(text)

func _process(delta: float) -> void:
	if main and main.world and not get_tree().paused:
		play_time += delta

func _unhandled_input(event: InputEvent) -> void:
	if event is InputEventKey and event.pressed and not event.echo and event.physical_keycode == KEY_F11:
		var fs := DisplayServer.window_get_mode() == DisplayServer.WINDOW_MODE_FULLSCREEN
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED if fs else DisplayServer.WINDOW_MODE_FULLSCREEN)

func _setup_input() -> void:
	_add_action("move_up", [KEY_W, KEY_UP], [JOY_BUTTON_DPAD_UP], [[JOY_AXIS_LEFT_Y, -1.0]])
	_add_action("move_down", [KEY_S, KEY_DOWN], [JOY_BUTTON_DPAD_DOWN], [[JOY_AXIS_LEFT_Y, 1.0]])
	_add_action("move_left", [KEY_A, KEY_LEFT], [JOY_BUTTON_DPAD_LEFT], [[JOY_AXIS_LEFT_X, -1.0]])
	_add_action("move_right", [KEY_D, KEY_RIGHT], [JOY_BUTTON_DPAD_RIGHT], [[JOY_AXIS_LEFT_X, 1.0]])
	_add_action("attack", [KEY_J, KEY_SPACE, KEY_Z], [JOY_BUTTON_A], [])
	_add_action("interact", [KEY_E, KEY_ENTER, KEY_KP_ENTER, KEY_K], [JOY_BUTTON_X, JOY_BUTTON_Y], [])
	_add_action("pause", [KEY_ESCAPE, KEY_P], [JOY_BUTTON_START], [])
	_add_action("ui_accept", [], [JOY_BUTTON_A], [])

func _add_action(action: String, keys_list: Array, buttons: Array, axes: Array) -> void:
	if not InputMap.has_action(action):
		InputMap.add_action(action, 0.35)
	for k in keys_list:
		var e := InputEventKey.new()
		e.physical_keycode = k
		InputMap.action_add_event(action, e)
	for b in buttons:
		var e := InputEventJoypadButton.new()
		e.button_index = b
		InputMap.action_add_event(action, e)
	for ax in axes:
		var e := InputEventJoypadMotion.new()
		e.axis = ax[0]
		e.axis_value = ax[1]
		InputMap.action_add_event(action, e)
