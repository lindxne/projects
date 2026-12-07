extends Node

var world: World
var screen: Control
var ui_layer: CanvasLayer
var hud: CanvasLayer
var dialog: CanvasLayer
var pause_menu: CanvasLayer
var smoke: RefCounted

func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	Game.main = self
	hud = preload("res://scripts/hud.gd").new()
	add_child(hud)
	dialog = preload("res://scripts/dialog.gd").new()
	add_child(dialog)
	pause_menu = preload("res://scripts/pause_menu.gd").new()
	add_child(pause_menu)
	ui_layer = CanvasLayer.new()
	ui_layer.layer = 30
	add_child(ui_layer)
	if Game.args.has("smoke"):
		smoke = preload("res://scripts/smoke_test.gd").new()
		smoke.run(self)
	else:
		show_title()

func _clear() -> void:
	if world:
		world.queue_free()
		world = null
	if screen:
		screen.queue_free()
		screen = null
	if dialog.is_open:
		dialog.is_open = false
		dialog.visible = false
	pause_menu.visible = false
	get_tree().paused = false
	hud.visible = false

func _show_screen(s: Control) -> void:
	screen = s
	ui_layer.add_child(s)

func show_title() -> void:
	_clear()
	_show_screen(UI.screen(Color(0.06, 0.12, 0.08), [
		UI.label("ЛЕГЕНДА ОБ ИВАНЕ", 22, Color(1, 0.84, 0.3)),
		UI.label("приключение в Хатежино", 8, Color(0.8, 0.9, 0.8)),
		UI.hero_image(3),
	], [
		["Новая игра", start_game],
		["Выход", func(): get_tree().quit()],
	]))
	var hint := UI.label("WASD/стрелки — ходить   J/Пробел — микрофон   E — говорить   Esc — пауза   F11 — экран", 6, Color(0.7, 0.7, 0.7))
	hint.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	hint.position = Vector2(0, 168)
	hint.size = Vector2(320, 10)
	screen.add_child(hint)
	Sfx.play_music("title")

func start_game() -> void:
	Game.reset()
	enter_world("overworld", false)
	Game.message("Найди старика и поговори с ним (E)")

func enter_world(map: String, from_dungeon := false) -> void:
	_clear()
	world = World.new()
	world.process_mode = Node.PROCESS_MODE_PAUSABLE
	add_child(world)
	world.setup(map, from_dungeon)
	hud.visible = true
	hud.fade_in()
	Game.block_input(200)

func game_over() -> void:
	Engine.time_scale = 1.0
	_clear()
	Sfx.stop_music()
	Sfx.play("gameover")
	_show_screen(UI.screen(Color(0.15, 0.02, 0.04), [
		UI.label("ИВАН ПАЛ...", 20, Color(1, 0.3, 0.3)),
		UI.label("Но легенды не умирают так просто.", 8),
		UI.spacer(6),
	], [
		["Попробовать снова", func():
			Game.hp = Game.max_hp
			enter_world(Game.current_map, false)],
		["Главное меню", show_title],
	]))

func victory() -> void:
	Engine.time_scale = 1.0
	_clear()
	Sfx.play_music("overworld")
	var t := int(Game.play_time)
	_show_screen(UI.screen(Color(0.08, 0.08, 0.2), [
		UI.label("ИВАН СПАС ХАТЕЖИНО!", 18, Color(1, 0.84, 0.3)),
		UI.hero_image(3),
		UI.label("Время: %d:%02d   Монеты: %d   Врагов побеждено: %d" % [t / 60, t % 60, Game.coins, Game.kills], 8),
		UI.label("Спасибо за игру!", 8, Color(0.8, 0.9, 1)),
		UI.spacer(4),
	], [
		["В главное меню", show_title],
	]))

func _unhandled_input(event: InputEvent) -> void:
	if event.is_action_pressed("pause") and world and not dialog.is_open:
		if world.player and world.player.dead:
			return
		pause_menu.toggle()
		get_viewport().set_input_as_handled()
