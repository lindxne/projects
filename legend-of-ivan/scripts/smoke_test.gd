extends RefCounted
## Automated run: `godot --path . -- --smoke [--shots=/dir]`. Exits 0 on success.

var main: Node
var tree: SceneTree
var shots := ""

func run(m: Node) -> void:
	main = m
	tree = m.get_tree()
	shots = Game.args.get("shots", "")
	_run()

func _frames(n: int) -> void:
	for i in n:
		await tree.process_frame
	while Engine.time_scale < 1.0:
		await tree.process_frame

func _shot(name_: String) -> void:
	if shots == "":
		return
	await tree.process_frame
	var img := main.get_viewport().get_texture().get_image()
	img.save_png("%s/%s.png" % [shots, name_])

func _press(action: String, frames: int) -> void:
	var e := InputEventAction.new()
	e.action = action
	e.pressed = true
	Input.parse_input_event(e)
	await _frames(frames)
	var r := InputEventAction.new()
	r.action = action
	r.pressed = false
	Input.parse_input_event(r)
	await _frames(2)

func _check(cond: bool, what: String) -> void:
	if not cond:
		push_error("SMOKE FAIL: " + what)
		tree.quit(1)

func _run() -> void:
	print("smoke start")
	main.show_title()
	await _frames(20)
	await _shot("01_title")
	print("title ok")
	main.start_game()
	await _frames(30)
	var w: World = main.world
	_check(w != null and w.player != null, "overworld loaded")
	print("overworld %dx%d enemies=%d npcs=%d pickups=%d" % [w.w, w.h, w.enemies.size(), w.npcs.size(), w.pickups.size()])
	await _shot("02_overworld")
	if shots != "":
		var home := w.player.position
		w.player.position = w.cell_center(Vector2i(754, 491))
		await _frames(40)
		await _shot("02b_village")
		w.player.position = w.cell_center(Vector2i(836, 415))
		await _frames(40)
		await _shot("02c_yards")
		w.player.position = home
		await _frames(40)
	# talk to old man
	var old: NPC = null
	for n in w.npcs:
		if n.is_old_man:
			old = n
	_check(old != null, "old man exists")
	w.player.position = old.position + Vector2(0, -14)
	w.player.facing = Vector2.DOWN
	await _frames(5)
	await _press("interact", 2)
	await _frames(10)
	await _shot("03_dialog")
	for i in 60:
		if not main.dialog.is_open:
			break
		await _press("interact", 2)
		await _frames(25)
	_check(Game.has_sword, "got sword")
	await _frames(20)
	await _press("move_up", 30)
	await _press("move_left", 40)
	await _press("attack", 3)
	await _frames(4)
	await _shot("04_swing")
	# fight an enemy
	var e: Enemy = w.enemies[0]
	var kills := Game.kills
	for i in 8:
		if not is_instance_valid(e):
			break
		w.player.position = e.position + Vector2(-14, 0)
		w.player.facing = Vector2.RIGHT
		w.player.invuln = 1.0
		await _press("attack", 2)
		if i == 0:
			await _frames(3)
			_check(w.get_children().any(func(c): return c is Fx), "hit spark effect plays")
			await _shot("05_hit")
		await _frames(20)
	_check(Game.kills > kills, "killed enemy")
	Game.hit_stop(0.05)
	await tree.create_timer(0.03, true, false, true).timeout
	Game.hit_stop(0.1)
	await tree.create_timer(0.2, true, false, true).timeout
	_check(is_equal_approx(Engine.time_scale, 1.0), "hit-stop restores time scale")
	w.player.add_trauma(1.0)
	await tree.create_timer(0.8, true, false, true).timeout
	_check(w.player.trauma == 0.0 and w.player.cam.offset == Vector2.ZERO, "shake decays to rest")
	_check(w.cave_cell.x < 0, "no cave on the Khatezhino map")
	_check(w.get_children().any(func(c): return c is Fx and c.info == Fx.sheet("chimney")), "chimneys smoke on the roofs")
	var named := 0
	for n in w.npcs:
		if not n.is_old_man and not n.speaker in World.NPC_NAMES:
			named += 1
	_check(named >= 10, "named NPCs from overworld.json")
	# boss in the forest clearing
	var b: Boss = w.boss
	_check(b != null, "boss exists")
	Game.max_hp = 40
	Game.hp = 40
	w.player.position = b.position + Vector2(0, 40)
	await _frames(60)
	await _shot("06_boss")
	for i in 200:
		if not is_instance_valid(b):
			break
		w.player.position = b.position + Vector2(0, 18)
		w.player.facing = Vector2.UP
		Game.hp = 40
		w.player.invuln = 2.0
		w.player.knock = Vector2.ZERO
		await _press("attack", 2)
		await _frames(24)
	_check(Game.boss_defeated, "boss defeated")
	await tree.create_timer(0.5).timeout
	await _shot("08_boss_boom")
	await tree.create_timer(4.0).timeout
	await _frames(5)
	await _shot("07_victory")
	_check(main.world == null and main.screen != null, "victory screen")
	print("SMOKE OK")
	tree.quit(0)
