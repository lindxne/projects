extends Node
## Режим --shots: снимает кадры для README в screenshots/ и выходит.

var main: Node
var world: World
var player: Player
var ui: Ui


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	main = get_parent()
	_run.call_deferred()


func _wait(frames: int) -> void:
	for i in frames:
		await get_tree().process_frame


func _snap(shot: String) -> void:
	await _wait(3)
	await RenderingServer.frame_post_draw
	DirAccess.make_dir_recursive_absolute(ProjectSettings.globalize_path("res://screenshots"))
	get_viewport().get_texture().get_image().save_png("res://screenshots/%s.png" % shot)
	print("shot: ", shot)


func _go(pos: Vector3, face := Vector3(0, 0, 1)) -> void:
	player.position = world.level.free_near(pos.x, pos.z)
	player.facing = face
	player.inv = 0.0
	world.stream_now(player.position)
	main.cam.target = player
	main.cam.snap()
	await _wait(20)
	main.cam.snap()


func _clear_enemies() -> void:
	for e in world.enemies.duplicate():
		if is_instance_valid(e) and e.get("kind") != null:
			e.free()


func _run() -> void:
	world = main.world
	player = main.player
	ui = main.ui
	player.god = true
	var lv := world.level
	await _wait(30)
	await _snap("title")
	main._start(false)
	Game.has_mic = true
	Game.coins = 27
	Game.hearts = 5
	Game.changed.emit()
	await _go(lv.spawn + Vector3(0, 0, 3))
	await _snap("street")
	# двор с грядками: ближайшая грядка к старту
	var bed := lv.nearest_prop("bed", lv.spawn)
	await _go(bed + Vector3(-3, 0, 1.5), Vector3(1, 0, 0))
	await _snap("yard")
	# диалог
	var om: Dictionary = lv.data.oldman
	Game.has_mic = false
	await _go(Vector3(om.x, 0, om.z + 1.6), Vector3(0, 0, -1))
	for n in world.npcs:
		if n.is_oldman:
			n.talk()
	await _wait(70)
	await _snap("dialog")
	ui.set_mode("play")
	Game.has_mic = true
	Game.changed.emit()
	# бой
	await _go(lv.spawn + Vector3(4, 0, 6))
	_clear_enemies()
	var p := player.position
	world.spawn_enemy("slime", p + Vector3(2.2, 0, 0.5), "s1")
	world.spawn_enemy("slime", p + Vector3(-3.5, 0, 1.5), "s2")
	world.spawn_enemy("goblin", p + Vector3(3.5, 0, -2.5), "")
	world.spawn_enemy("archer", p + Vector3(-5, 0, -3), "")
	player.facing = Vector3(1, 0, 0.2).normalized()
	await _wait(12)
	player._start_swing()
	await _wait(5)
	await _snap("combat")
	_clear_enemies()
	# босс
	await _go(lv.boss + Vector3(3, 0, 6.5), Vector3(-0.4, 0, -1).normalized())
	await _wait(150)
	await _snap("boss")
	get_tree().quit()
