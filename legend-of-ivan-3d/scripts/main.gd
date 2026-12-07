extends Node
## Точка входа: собирает мир, Ивана, камеру и интерфейс; заставка, смерть, победа, автосохранение.

var level: Level
var world: World
var player: Player
var cam: CameraRig
var ui: Ui
var boss: Boss
var _save_t := 0.0
var _title_t := 0.0


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	level = Level.new()
	level.load_level()
	world = World.new()
	world.headless = DisplayServer.get_name() == "headless"
	world.process_mode = Node.PROCESS_MODE_PAUSABLE
	add_child(world)
	world.setup(level)
	player = Player.new()
	world.add_child(player)
	player.setup(world)
	player.died.connect(_on_died)
	cam = CameraRig.new()
	cam.target = player
	add_child(cam)
	cam.current = true
	Game.cam = cam
	ui = Ui.new()
	ui.world = world
	add_child(ui)
	ui.start_game.connect(_start)
	ui.retry.connect(_retry)
	ui.to_title.connect(_to_title)
	_place(level.spawn)
	_spawn_boss()
	Sfx.play_music("title")
	if Game.smoke:
		add_child(load("res://scripts/smoke_test.gd").new())
	elif Game.shots:
		add_child(load("res://scripts/shots.gd").new())


func _place(pos: Vector3) -> void:
	player.position = level.free_near(pos.x, pos.z)
	player.reset_pose()
	world.stream_now(player.position)
	cam.snap()


func _spawn_boss() -> void:
	if boss and is_instance_valid(boss):
		boss.queue_free()
	boss = null
	if Game.boss_dead:
		return
	boss = Boss.new()
	boss.setup(world, level.boss, level.boss_r)
	world.add_child(boss)
	boss.defeated.connect(_on_win)


func _start(continue_save: bool) -> void:
	if continue_save and Game.load_game():
		pass
	else:
		Game.new_game()
	world.dead.clear()
	_respawn_world()
	_place(Game.pos if Game.has_pos else level.spawn)
	_spawn_boss()
	ui.set_mode("play")
	Sfx.play_music("overworld")
	if not Game.has_mic:
		Game.message.emit("Найди старика рядом с домом")


func _respawn_world() -> void:
	world.reset_entities()


func _on_died() -> void:
	await get_tree().create_timer(1.3, true).timeout
	ui.set_mode("over")


func _retry() -> void:
	Game.hearts = Game.max_hearts
	Game.changed.emit()
	if boss and is_instance_valid(boss):
		boss.reset()
	_respawn_world()
	_place(Game.pos if Game.has_pos else level.spawn)
	ui.set_mode("play")
	Sfx.play_music("overworld")


func _on_win() -> void:
	Game.pos = player.position
	Game.has_pos = true
	Game.save_game()
	await get_tree().create_timer(2.2, true).timeout
	ui.show_win()


func _to_title() -> void:
	ui.set_mode("title")
	Sfx.play_music("title")


func _process(dt: float) -> void:
	if ui.mode == "title":
		# на заставке камера медленно плывёт над деревней
		_title_t += dt
		cam.zoom = 1.25
		cam.target = null
		cam.focus = player.position + Vector3(sin(_title_t * 0.15) * 7.0, 0, cos(_title_t * 0.11) * 4.0)
		return
	cam.target = player
	cam.zoom = 1.25 if (boss and is_instance_valid(boss) and boss.active()) else 1.0
	if ui.mode != "play":
		return
	# автосохранение: раз в 20 с, в спокойном месте
	_save_t += dt
	if _save_t > 20.0 and player.state == "move" and world.nearest_enemy(player.position, 14.0) == null:
		_save_t = 0.0
		Game.pos = player.position
		Game.has_pos = true
		Game.save_game()
