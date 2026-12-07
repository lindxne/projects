extends Node
## Автозагрузка: состояние игры, раскладка управления, сохранение.

signal changed
signal message(text: String)

const SAVE_PATH := "user://save.json"
const MAX_HEARTS_START := 3

var hearts := 6          # в половинках
var max_hearts := 6
var coins := 0
var has_mic := false
var boss_dead := false
var collected := {}      # id предмета -> true
var pos := Vector3.ZERO
var has_pos := false
var music_volume := 0.7
var sfx_volume := 0.9
var smoke := false
var shots := false
var ui: Node           # интерфейс (scripts/ui.gd)
var cam: Camera3D      # камера (scripts/camera_rig.gd)
var ui_closed_frame := -10   # кадр, когда закрылось окно: то же нажатие не должно сработать в игре
var _stop_id := 0


func _init() -> void:
	_setup_input()


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	var args := OS.get_cmdline_user_args()
	smoke = "--smoke" in args
	shots = "--shots" in args
	load_settings()


func _setup_input() -> void:
	var keys := {
		"move_left": [KEY_A, KEY_LEFT], "move_right": [KEY_D, KEY_RIGHT], "move_up": [KEY_W, KEY_UP], "move_down": [KEY_S, KEY_DOWN],
		"attack": [KEY_J, KEY_SPACE], "guard": [KEY_K], "interact": [KEY_E, KEY_ENTER], "pause": [KEY_ESCAPE], "fullscreen": [KEY_F11],
	}
	var pads := {"attack": [JOY_BUTTON_A], "guard": [JOY_BUTTON_B, JOY_BUTTON_RIGHT_SHOULDER], "interact": [JOY_BUTTON_X, JOY_BUTTON_Y], "pause": [JOY_BUTTON_START],
		"move_left": [JOY_BUTTON_DPAD_LEFT], "move_right": [JOY_BUTTON_DPAD_RIGHT], "move_up": [JOY_BUTTON_DPAD_UP], "move_down": [JOY_BUTTON_DPAD_DOWN]}
	var axes := {"move_left": [JOY_AXIS_LEFT_X, -1.0], "move_right": [JOY_AXIS_LEFT_X, 1.0], "move_up": [JOY_AXIS_LEFT_Y, -1.0], "move_down": [JOY_AXIS_LEFT_Y, 1.0]}
	for action in keys:
		if not InputMap.has_action(action):
			InputMap.add_action(action, 0.25)
		for k in keys[action]:
			var ev := InputEventKey.new()
			ev.physical_keycode = k
			InputMap.action_add_event(action, ev)
		for b in pads.get(action, []):
			var ev := InputEventJoypadButton.new()
			ev.button_index = b
			InputMap.action_add_event(action, ev)
		if axes.has(action):
			var ev := InputEventJoypadMotion.new()
			ev.axis = axes[action][0]
			ev.axis_value = axes[action][1]
			InputMap.action_add_event(action, ev)


func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("fullscreen"):
		var full := DisplayServer.window_get_mode() == DisplayServer.WINDOW_MODE_FULLSCREEN
		DisplayServer.window_set_mode(DisplayServer.WINDOW_MODE_WINDOWED if full else DisplayServer.WINDOW_MODE_FULLSCREEN)


func new_game() -> void:
	hearts = MAX_HEARTS_START * 2
	max_hearts = MAX_HEARTS_START * 2
	coins = 0
	has_mic = false
	boss_dead = false
	collected = {}
	has_pos = false
	changed.emit()


func heal(half: int) -> void:
	hearts = min(max_hearts, hearts + half)
	changed.emit()


func add_coins(n: int) -> void:
	coins += n
	changed.emit()


func has_save() -> bool:
	return FileAccess.file_exists(SAVE_PATH) and not smoke and not shots


func save_game() -> void:
	if smoke or shots:
		return
	var f := FileAccess.open(SAVE_PATH, FileAccess.WRITE)
	if f == null:
		return
	f.store_string(JSON.stringify({
		"hearts": hearts, "max_hearts": max_hearts, "coins": coins, "has_mic": has_mic, "boss_dead": boss_dead,
		"collected": collected.keys(), "pos": [pos.x, pos.z],
	}))
	message.emit("Игра сохранена")


func load_game() -> bool:
	if not FileAccess.file_exists(SAVE_PATH):
		return false
	var d = JSON.parse_string(FileAccess.get_file_as_string(SAVE_PATH))
	if typeof(d) != TYPE_DICTIONARY:
		return false
	max_hearts = int(d.get("max_hearts", 6))
	hearts = clampi(int(d.get("hearts", 6)), 2, max_hearts)
	coins = int(d.get("coins", 0))
	has_mic = bool(d.get("has_mic", false))
	boss_dead = bool(d.get("boss_dead", false))
	collected = {}
	for k in d.get("collected", []):
		collected[str(k)] = true
	var p = d.get("pos", [])
	has_pos = p is Array and p.size() == 2
	if has_pos:
		pos = Vector3(p[0], 0, p[1])
	changed.emit()
	return true


func load_settings() -> void:
	var cfg := ConfigFile.new()
	if cfg.load("user://settings.cfg") == OK:
		music_volume = cfg.get_value("audio", "music", music_volume)
		sfx_volume = cfg.get_value("audio", "sfx", sfx_volume)


func save_settings() -> void:
	if smoke or shots:
		return
	var cfg := ConfigFile.new()
	cfg.set_value("audio", "music", music_volume)
	cfg.set_value("audio", "sfx", sfx_volume)
	cfg.save("user://settings.cfg")


func shake(v: float) -> void:
	if cam:
		cam.add_shake(v)


## Короткая остановка времени в момент удара.
func hitstop(sec: float) -> void:
	if smoke:
		return
	_stop_id += 1
	var my := _stop_id
	Engine.time_scale = 0.05
	await get_tree().create_timer(sec, true, false, true).timeout
	if my == _stop_id:
		Engine.time_scale = 1.0
