extends Node
## Автотест: godot --headless --path . -- --smoke
## Проходит игру: старт, диалог со стариком, удар, убийство врага, подбор монеты, щит, перекат, горшок, босс, победа.

var main: Node
var world: World
var player: Player
var ui: Ui


func _ready() -> void:
	process_mode = Node.PROCESS_MODE_ALWAYS
	main = get_parent()
	_run.call_deferred()


func _fail(why: String) -> void:
	push_error("SMOKE FAIL: " + why)
	print("SMOKE FAIL: ", why)
	Engine.time_scale = 1.0
	get_tree().quit(1)
	await get_tree().create_timer(999.0).timeout


func _check(ok: bool, why: String) -> void:
	if not ok:
		await _fail(why)
	else:
		print("  ok: ", why)


func _frames(n: int) -> void:
	for i in n:
		await get_tree().process_frame


## Ждать условия не дольше sec игровых секунд.
func _until(cond: Callable, sec: float) -> bool:
	var t := 0.0
	while t < sec:
		if cond.call():
			return true
		await get_tree().process_frame
		t += get_process_delta_time()
	return cond.call()


func _tap(action: String) -> void:
	Input.action_press(action)
	await _frames(3)
	Input.action_release(action)
	await _frames(2)


func _press(action: String) -> void:
	var ev := InputEventAction.new()
	ev.action = action
	ev.pressed = true
	Input.parse_input_event(ev)
	await _frames(2)
	var up := InputEventAction.new()
	up.action = action
	up.pressed = false
	Input.parse_input_event(up)
	await _frames(2)


func _run() -> void:
	world = main.world
	player = main.player
	ui = main.ui
	var lv := world.level
	Engine.time_scale = 3.0
	await _frames(5)
	await _check(ui.mode == "title", "заставка")
	await _check(lv.w > 2000 and lv.data.buildings.size() > 500 and lv.data.npcs.size() >= 20, "уровень загружен: %dx%d м" % [lv.w, lv.h])
	await _check(not lv.blocked(lv.spawn.x, lv.spawn.z, 0.4), "старт свободен")
	# рядом со стартом нет врагов
	var near := 0
	for e in lv.data.enemies:
		for p in e_list(e):
			if Vector2(p[0] - lv.spawn.x, p[1] - lv.spawn.z).length() < 60.0:
				near += 1
	await _check(near == 0, "у старта нет врагов")
	# новая игра
	ui._sel = 1
	await _press("interact")
	await _check(ui.mode == "play" and not Game.has_mic and Game.hearts == 6, "новая игра")
	# ходьба
	var p0 := player.position
	Input.action_press("move_down")
	await _until(func(): return player.position.distance_to(p0) > 2.0, 3.0)
	Input.action_release("move_down")
	await _check(player.position.distance_to(p0) > 2.0, "ходьба")
	# без микрофона удара нет
	await _tap("attack")
	await _check(player.state == "move", "без микрофона удара нет")
	# старик и диалог
	var om: Dictionary = lv.data.oldman
	main._place(Vector3(om.x, 0, om.z + 1.5))
	await _frames(5)
	await _press("interact")
	await _check(ui.mode == "dialog", "диалог открыт")
	await _check(str(om.lines[0]).begins_with("Опасно идти одному! Возьми это"), "реплика старика")
	for i in 40:
		if ui.mode != "dialog":
			break
		await _press("interact")
	await _check(ui.mode == "play" and Game.has_mic, "микрофон получен")
	await _until(func(): return player.state == "move", 4.0)
	# житель
	var npc: Dictionary = lv.data.npcs[0]
	main._place(Vector3(npc.x, 0, npc.z + 1.5))
	await _frames(5)
	await _press("interact")
	await _check(ui.mode == "dialog", "житель говорит")
	for i in 10:
		if ui.mode != "dialog":
			break
		await _press("interact")
	# бой: слизень
	main._place(lv.spawn)
	await _frames(5)
	player.facing = Vector3(1, 0, 0)
	var s := world.spawn_enemy("slime", player.position + Vector3(1.6, 0, 0), "")
	var coins := Game.coins
	for i in 12:
		if not is_instance_valid(s) or s.hp <= 0:
			break
		if is_instance_valid(s):
			player.facing = (s.position - player.position).normalized()
		await _tap("attack")
		await _until(func(): return player.state == "move", 1.0)
	if is_instance_valid(s) and s.hp > 0:
		print("dbg ", ui.mode, " ", player.state, " mic=", Game.has_mic, " hp=", s.hp, " d=", s.position - player.position, " paused=", get_tree().paused)
	await _check(not is_instance_valid(s) or s.hp <= 0, "слизень побеждён")
	# подбор
	world.spawn_pickup("coin", player.position + Vector3(0.5, 0, 0.5), "")
	await _until(func(): return Game.coins > coins, 3.0)
	await _check(Game.coins > coins, "монета подобрана")
	# круговой удар
	var g := world.spawn_enemy("goblin", player.position + Vector3(-2.0, 0, 0), "")
	player.god = true
	Input.action_press("attack")
	await _until(func(): return player.state == "charge" and player.charge > Player.CHARGE_T + 0.05, 3.0)
	Input.action_release("attack")
	await _until(func(): return player.state == "spin", 0.5)
	await _check(player.state == "spin", "круговой удар")
	await _until(func(): return player.state == "move", 2.0)
	if is_instance_valid(g):
		g.hurt(99, Vector3.RIGHT)
	player.god = false
	# урон и щит
	var h := Game.hearts
	player.inv = 0.0
	player.hurt(1, player.position + Vector3(1, 0, 0))
	await _check(Game.hearts == h - 1, "урон проходит")
	await _until(func(): return player.state == "move", 1.0)
	player.inv = 0.0
	player.facing = Vector3(1, 0, 0)
	Input.action_press("guard")
	await _frames(3)
	player.hurt(1, player.position + Vector3(1, 0, 0))
	await _check(Game.hearts == h - 1, "щит блокирует")
	Input.action_release("guard")
	await _frames(20)
	# перекат
	Input.action_press("move_right")
	await _frames(3)
	await _tap("guard")
	await _check(player.state == "roll", "перекат")
	Input.action_release("move_right")
	await _until(func(): return player.state == "move", 2.0)
	# горшок: поднять и бросить
	var pot := Liftable.new()
	var pp := lv.free_near(player.position.x + 1.0, player.position.z)
	pot.setup(world, "pot", pp, "")
	world.add_child(pot)
	player.facing = (pot.position - player.position).normalized()
	player.position = pot.position - player.facing * 1.0
	await _frames(3)
	await _press("interact")
	await _check(player.carry == pot, "горшок поднят")
	await _until(func(): return player.state == "move", 1.0)
	await _tap("attack")
	var pid := pot.get_instance_id()
	await _until(func(): return not is_instance_id_valid(pid), 2.0)
	await _check(not is_instance_id_valid(pid), "горшок брошен и разбит")
	# трава
	var cut_ok := false
	var tall := lv.find_deco(Level.Deco.TALL, player.position)
	if tall != Vector3.ZERO:
		main._place(tall + Vector3(0, 0, 1.0))
		player.position = tall + Vector3(0, 0, 1.0)
		cut_ok = world.cut(tall, 1.5) > 0
	await _check(cut_ok, "трава косится")
	# пауза
	await _press("pause")
	await _check(ui.mode == "pause" and get_tree().paused, "пауза")
	await _press("pause")
	await _check(ui.mode == "play" and not get_tree().paused, "снятие паузы")
	# тропа к боссу проходима: проверено генератором, здесь просто идём на поляну
	Game.hearts = Game.max_hearts
	player.god = true
	main._place(lv.boss + Vector3(0, 0, 7.0))
	var boss: Boss = main.boss
	await _check(boss != null and world.boss == boss, "босс на поляне")
	await _until(func(): return boss.active(), 3.0)
	await _check(boss.active(), "босс проснулся")
	var phases := {}
	var won := [false]
	boss.defeated.connect(func(): won[0] = true)
	var t := 0.0
	while t < 240.0 and not won[0]:
		await get_tree().process_frame
		t += get_process_delta_time()
		if not is_instance_valid(boss) or boss.hp <= 0:
			continue
		phases[boss.phase] = true
		var to: Vector3 = boss.position - player.position
		to.y = 0
		Input.action_release("move_left")
		Input.action_release("move_right")
		Input.action_release("move_up")
		Input.action_release("move_down")
		if to.length() > boss.radius + 1.6:
			Input.action_press("move_right" if to.x > 0 else "move_left", minf(1.0, absf(to.x)))
			Input.action_press("move_down" if to.z > 0 else "move_up", minf(1.0, absf(to.z)))
		elif player.state == "move":
			player.facing = to.normalized()
			player._start_swing()
	for a in ["move_left", "move_right", "move_up", "move_down"]:
		Input.action_release(a)
	await _check(won[0], "Король Слизней побеждён")
	await _check(phases.has(1) and phases.has(2) and phases.has(3), "три фазы босса")
	await _until(func(): return ui.mode == "win", 8.0)
	await _check(ui.mode == "win" and Game.boss_dead, "экран победы и титры")
	await _press("interact")
	await _check(ui.mode == "title", "возврат на заставку")
	Engine.time_scale = 1.0
	print("SMOKE OK")
	get_tree().quit(0)


func e_list(e) -> Array:
	return [[e[1], e[2]]] if e is Array else [[e.x, e.z]]
