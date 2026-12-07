class_name Boss
extends Node3D
## Король Слизней. Три фазы: прыжки с ударной волной, деление на мелких слизней, ярость.

signal defeated

const MAX_HP := 44

var world: World
var hp := MAX_HP
var radius := 2.1
var rig: Node3D
var state := "sleep"
var t := 0.0
var phase := 1
var center := Vector3.ZERO
var arena_r := 15.0
var knock := Vector3.ZERO   # для совместимости с ударом игрока
var _from := Vector3.ZERO
var _to := Vector3.ZERO
var _jump_t := 0.8
var _hops := 0
var _jumps := 0
var _flash := 0.0
var _waves := []            # [центр, текущий радиус, предельный радиус, уже задело]


func setup(w: World, pos: Vector3, r: float) -> void:
	world = w
	center = pos
	arena_r = r
	position = pos


func _ready() -> void:
	if Glb.has("king_slime"):
		rig = Node3D.new()
		var body := Node3D.new()
		body.name = "body"
		var mi := MeshInstance3D.new()
		mi.mesh = Glb.mesh("king_slime", 1.15)
		var m: ShaderMaterial = Chars.mat(true).duplicate()
		m.set_shader_parameter("albedo_tex", Glb.texture("king_slime"))
		mi.material_override = m
		body.add_child(mi)
		rig.add_child(body)
	else:
		rig = Chars.slime(Color(0.3, 0.78, 0.4), true)
		rig.scale = Vector3.ONE * 4.0
	add_child(rig)
	add_child(Chars.blob_shadow(3.0))
	world.enemies.append(self)
	world.boss = self


func _exit_tree() -> void:
	world.enemies.erase(self)
	if world.boss == self:
		world.boss = null


func active() -> bool:
	return state != "sleep" and hp > 0


func reset() -> void:
	hp = MAX_HP
	phase = 1
	state = "sleep"
	position = center
	_waves.clear()
	Chars.set_tint(rig, Color.WHITE)


func _process(dt: float) -> void:
	dt = minf(dt, 0.05)
	if hp <= 0:
		return
	var p: Player = world.player
	if p == null:
		return
	t += dt
	_flash = maxf(0.0, _flash - dt)
	Chars.set_flash(rig, 1.0 if _flash > 0.0 else 0.0)
	var to := p.position - position
	to.y = 0
	var body: Node3D = rig.get_node("body")
	var breathe := 1.0 + 0.04 * sin(Time.get_ticks_msec() * 0.004)
	body.scale = body.scale.lerp(Vector3(breathe, 2.0 - breathe, breathe), 1.0 - exp(-dt * 8.0))
	if to.length() > 0.5 and state != "jump":
		rig.rotation.y = lerp_angle(rig.rotation.y, atan2(to.x, to.z), 1.0 - exp(-dt * 4.0))
	match state:
		"sleep":
			if p.position.distance_to(center) < arena_r - 1.0 and p.state != "dead":
				state = "roar"
				t = 0.0
				Sfx.play("roar")
				Sfx.play_music("boss")
				Game.shake(0.6)
				Game.message.emit("Король Слизней!")
		"roar":
			body.scale = Vector3(1.0 + 0.2 * sin(t * 30.0) * (1.0 - t), 1.0 + 0.25 * sin(t * 8.0), 1.0 + 0.2 * sin(t * 30.0) * (1.0 - t))
			if t > 1.2:
				_wait()
		"wait":
			var pause = [1.5, 1.1, 0.55][phase - 1]
			if phase == 3 and _hops >= 3:
				pause = 2.0
			# перед прыжком приседает
			if t > pause - 0.35:
				body.scale = Vector3(1.25, 0.7, 1.25)
			if t > pause:
				if phase == 3 and _hops >= 3:
					_hops = 0
				_jump(p)
		"jump":
			var k := clampf(t / _jump_t, 0.0, 1.0)
			position = _from.lerp(_to, k)
			rig.position.y = sin(k * PI) * (5.0 if phase < 3 else 3.6)
			body.scale = Vector3(0.85, 1.25, 0.85)
			if k >= 1.0:
				_land(p)
	# ударные волны
	for w in _waves:
		w[1] += dt * 11.0
		var d: float = Vector2(p.position.x - w[0].x, p.position.z - w[0].z).length()
		if not w[3] and absf(d - w[1]) < 0.7 and w[1] > 1.5:
			if p.hurt(2, w[0], false):
				w[3] = true
	_waves = _waves.filter(func(w): return w[1] < w[2])
	# касание
	if state != "jump" and state != "sleep" and to.length() < radius + 0.3:
		p.hurt(2, position)
	# если Иван убежал с поляны или погиб — король успокаивается
	if state != "sleep" and (p.state == "dead" or p.position.distance_to(center) > arena_r + 25.0):
		reset()
		Sfx.play_music("overworld")


func _wait() -> void:
	state = "wait"
	t = 0.0


func _jump(p: Player) -> void:
	state = "jump"
	t = 0.0
	_from = position
	var target := p.position
	var off := target - center
	off.y = 0
	if off.length() > arena_r - 2.5:
		target = center + off.normalized() * (arena_r - 2.5)
	var d := target - position
	d.y = 0
	_to = position + d.limit_length(9.0 if phase < 3 else 7.0)
	_jump_t = [0.85, 0.75, 0.55][phase - 1]
	_hops += 1
	_jumps += 1
	Sfx.play("jump")


func _land(p: Player) -> void:
	rig.position.y = 0.0
	rig.get_node("body").scale = Vector3(1.4, 0.55, 1.4)
	var r = [6.0, 7.0, 8.5][phase - 1]
	_waves.append([position, 1.0, r, false])
	Fx.ring(world, position, r, Color(1, 1, 1, 0.95), r / 11.0, 0.5)
	Fx.ring(world, position, r * 0.8, Color(0.6, 1.0, 0.6, 0.8), r / 11.0, 0.5)
	Fx.puff(world, position, Color(0.9, 0.85, 0.7), 14, 9.0, 0.4)
	Sfx.play("thud")
	Game.shake(0.7 if phase < 3 else 0.9)
	if Vector2(p.position.x - position.x, p.position.z - position.z).length() < radius + 0.4:
		p.hurt(3, position, false)
	if phase >= 2 and _jumps % 3 == 0:
		_spawn_minis(2)
	_wait()


func _spawn_minis(n: int) -> void:
	var alive := 0
	for e in world.enemies:
		if is_instance_valid(e) and e.get("kind") == "mini" and e.hp > 0:
			alive += 1
	for i in n:
		if alive + i >= 8:
			return
		var a := randf() * TAU
		var pos := world.level.free_near(position.x + cos(a) * 3.2, position.z + sin(a) * 3.2)
		var m := world.spawn_enemy("mini", pos, "")
		m.knock = Vector3(cos(a), 0, sin(a)) * 8.0
		Fx.puff(world, pos + Vector3(0, 0.4, 0), Color(0.5, 0.9, 0.5), 6, 3.0, 0.2)


func hurt(dmg: int, _dir: Vector3) -> bool:
	if hp <= 0 or state == "sleep" or (state == "jump" and rig.position.y > 1.6):
		return false
	hp -= dmg
	_flash = 0.1
	rig.get_node("body").scale = Vector3(1.25, 0.75, 1.25)
	Fx.hit(world, position + Vector3(0, 1.2, 0) - _dir * 1.5)
	Fx.puff(world, position + Vector3(0, 1.0, 0) - _dir * 1.8, Color(0.5, 0.9, 0.5), 5, 4.0, 0.22)
	Game.changed.emit()
	if hp <= 0:
		_die()
		return true
	var ph := 1 if hp > MAX_HP * 2 / 3 else (2 if hp > MAX_HP / 3 else 3)
	if ph != phase:
		phase = ph
		_hops = 0
		Sfx.play("roar")
		Game.shake(0.6)
		if phase == 2:
			Game.message.emit("Король делится на слизней!")
			_spawn_minis(4)
		else:
			Game.message.emit("Король в ярости!")
			Chars.set_tint(rig, Color(1.5, 0.45, 0.4))
	return true


func _die() -> void:
	state = "dead"
	Game.boss_dead = true
	Sfx.play("boss_die")
	Sfx.stop_music()
	Game.shake(1.0)
	for e in world.enemies.duplicate():
		if is_instance_valid(e) and e.get("kind") == "mini":
			e.hurt(99, Vector3.ZERO)
	for i in 4:
		Fx.puff(world, position + Vector3(0, 1.0 + i * 0.4, 0), Color(0.4, 0.9, 0.45), 14, 9.0, 0.5)
	Fx.ring(world, position, 12.0, Color(1, 1, 1, 0.9), 0.8, 0.5)
	for i in 12:
		world.spawn_pickup("coin", position + Vector3(randf_range(-3, 3), 0, randf_range(-3, 3)))
	Chars.set_flash(rig, 1.0)
	var tw := create_tween()
	tw.tween_property(rig, "scale", rig.scale * Vector3(1.5, 0.0125, 1.5), 0.5)
	tw.tween_callback(func():
		defeated.emit()
		queue_free())
