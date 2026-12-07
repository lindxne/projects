class_name Enemy
extends Node3D
## Слизень, гоблин с копьём, скелет-лучник. Простое поведение в реальном времени.

const STATS := {
	"slime": {"hp": 2, "r": 0.5, "speed": 3.2, "aggro": 11.0, "dmg": 1},
	"mini": {"hp": 1, "r": 0.35, "speed": 3.8, "aggro": 40.0, "dmg": 1},
	"goblin": {"hp": 6, "r": 0.45, "speed": 3.9, "aggro": 13.0, "dmg": 2},
	"archer": {"hp": 4, "r": 0.45, "speed": 3.0, "aggro": 16.0, "dmg": 1},
}

var world: World
var kind := "slime"
var id := ""
var hp := 2
var radius := 0.5
var rig: Node3D
var state := "idle"
var t := 0.0
var knock := Vector3.ZERO
var facing := Vector3(0, 0, 1)
var home := Vector3.ZERO
var _st := {}
var _flash := 0.0
var _dir := Vector3.ZERO
var _phase := 0.0
var _cool := 0.0
var _wander := Vector3.ZERO


func setup(w: World, k: String, pos: Vector3, eid: String) -> void:
	world = w
	kind = k
	id = eid
	position = pos
	home = pos
	_st = STATS[k]
	hp = _st.hp
	radius = _st.r
	t = randf() * 2.0


func _ready() -> void:
	match kind:
		"slime":
			rig = Chars.slime([Color(0.36, 0.82, 0.36), Color(0.3, 0.7, 0.9), Color(0.95, 0.55, 0.75)][hash(id) % 3 if id != "" else 0])
		"mini":
			rig = Chars.slime(Color(0.45, 0.88, 0.4))
			rig.scale = Vector3.ONE * 0.62
		"goblin":
			rig = Chars.goblin()
		"archer":
			rig = Chars.skeleton()
	add_child(rig)
	add_child(Chars.blob_shadow(radius * 1.3))
	world.enemies.append(self)


func _exit_tree() -> void:
	world.enemies.erase(self)


func _process(dt: float) -> void:
	dt = minf(dt, 0.05)
	if hp <= 0:
		return
	var p: Player = world.player
	if p == null:
		return
	var to := p.position - position
	to.y = 0
	var dist := to.length()
	if dist > 45.0:
		return
	t += dt
	_cool = maxf(0.0, _cool - dt)
	_flash = maxf(0.0, _flash - dt)
	Chars.set_flash(rig, 1.0 if _flash > 0.0 else 0.0)
	var vel := Vector3.ZERO
	var alive: bool = p.state != "dead"
	var aggro: bool = alive and dist < _st.aggro and (state != "idle" or dist < _st.aggro * 0.8)
	var toward := to / maxf(dist, 0.001)
	if kind == "slime" or kind == "mini":
		vel = _slime(dt, aggro, toward, dist)
	elif kind == "goblin":
		vel = _goblin(dt, aggro, toward, dist, p)
	else:
		vel = _archer(dt, aggro, toward, dist, p)
	# не толпиться
	for e in world.enemies:
		if e != self and is_instance_valid(e) and e.hp > 0 and e.get("kind") != null:
			var d: Vector3 = position - e.position
			if d.length() < radius + e.radius and d.length() > 0.01:
				vel += d.normalized() * 1.5
	knock = knock.lerp(Vector3.ZERO, 1.0 - exp(-dt * 8.0))
	vel += knock
	if vel.length() > 0.01:
		position = world.level.slide(position, vel * dt, radius)
	rig.rotation.y = lerp_angle(rig.rotation.y, atan2(facing.x, facing.z), 1.0 - exp(-dt * 10.0))
	rig.scale = rig.scale.lerp(Vector3.ONE * (0.62 if kind == "mini" else 1.0), 1.0 - exp(-dt * 10.0))
	# касание
	if alive and dist < radius + 0.45 and state != "rest":
		p.hurt(_st.dmg, position)


func _idle_walk(dt: float) -> Vector3:
	if t > 2.5:
		t = 0.0
		var a := randf() * TAU
		_wander = Vector3(cos(a), 0, sin(a)) if randf() < 0.6 else Vector3.ZERO
		if position.distance_to(home) > 6.0:
			_wander = (home - position).normalized()
	if _wander != Vector3.ZERO and t < 1.2:
		facing = _wander
		return _wander * _st.speed * 0.35
	return Vector3.ZERO


func _slime(dt: float, aggro: bool, toward: Vector3, _dist: float) -> Vector3:
	var vel := Vector3.ZERO
	if aggro:
		if state == "idle":
			state = "chase"
			t = 0.0
		facing = toward
		_phase += dt
		var cyc := fmod(_phase, 0.85)
		if cyc < 0.45:
			vel = toward * _st.speed * 1.6
			rig.position.y = sin(cyc / 0.45 * PI) * 0.55
			rig.get_node("body").scale = Vector3(0.9, 1.15, 0.9)
		else:
			rig.position.y = 0.0
			var s := 1.0 + 0.18 * sin((cyc - 0.45) / 0.4 * PI)
			rig.get_node("body").scale = Vector3(s, 2.0 - s, s)
	else:
		state = "idle"
		vel = _idle_walk(dt)
		rig.position.y = absf(sin(Time.get_ticks_msec() * 0.005 + home.x)) * 0.08
		var s := 1.0 + 0.06 * sin(Time.get_ticks_msec() * 0.006 + home.z)
		rig.get_node("body").scale = Vector3(s, 2.0 - s, s)
	return vel


func _walk_anim(dt: float, moving: bool) -> void:
	var sw := 0.0
	if moving:
		_phase += dt * 12.0
		sw = sin(_phase)
	rig.get_node("leg_l").rotation.x = sw * 0.7
	rig.get_node("leg_r").rotation.x = -sw * 0.7
	rig.get_node("arm_l").rotation.x = -sw * 0.6
	rig.position.y = absf(sw) * 0.06


func _goblin(dt: float, aggro: bool, toward: Vector3, dist: float, p: Player) -> Vector3:
	var vel := Vector3.ZERO
	var spear: Node3D = rig.get_node("weapon")
	spear.position = Vector3(-0.4, 0.6, 0.1)
	match state:
		"idle":
			vel = _idle_walk(dt)
			if aggro:
				state = "chase"
		"chase":
			facing = toward
			if not aggro:
				state = "idle"
			elif dist < 3.0 and _cool <= 0.0:
				state = "windup"
				t = 0.0
				_dir = toward
			elif dist > 2.4:
				vel = toward * _st.speed
			else:
				vel = Vector3(-toward.z, 0, toward.x) * _st.speed * 0.5
		"windup":
			spear.position = Vector3(-0.4, 0.75, -0.25)
			rig.scale = Vector3(1.1, 0.88, 1.1)
			_flash = 0.02 if int(t * 20.0) % 2 == 0 else 0.0
			if t > 0.45:
				state = "lunge"
				t = 0.0
				Sfx.play("lunge")
		"lunge":
			spear.position = Vector3(-0.3, 0.7, 0.6)
			vel = _dir * 12.0
			if (p.position - (position + _dir * 1.2)).length() < 1.0:
				p.hurt(_st.dmg, position)
			if t > 0.26:
				state = "rest"
				t = 0.0
				_cool = 1.2
		"rest":
			if t > 0.7:
				state = "chase"
	_walk_anim(dt, vel.length() > 0.5)
	return vel


func _archer(dt: float, aggro: bool, toward: Vector3, dist: float, p: Player) -> Vector3:
	var vel := Vector3.ZERO
	match state:
		"idle":
			vel = _idle_walk(dt)
			if aggro:
				state = "chase"
				_cool = 1.0
		"chase":
			facing = toward
			if not aggro:
				state = "idle"
			elif dist < 6.0:
				vel = -toward * _st.speed
			elif dist > 11.0:
				vel = toward * _st.speed
			else:
				vel = Vector3(-toward.z, 0, toward.x) * _st.speed * 0.4 * (1.0 if int(home.x) % 2 == 0 else -1.0)
			if _cool <= 0.0 and dist < 15.0 and world.level.line_free(position, p.position):
				state = "aim"
				t = 0.0
		"aim":
			facing = toward
			rig.get_node("arm_r").rotation.x = -1.5
			rig.get_node("arm_l").rotation.x = -1.5
			rig.get_node("weapon").position = Vector3(-0.2, 0.9, 0.5)
			if t > 0.55:
				var a := Arrow.new()
				a.setup(world, position + toward * 0.6, toward)
				world.add_child(a)
				Sfx.play("shoot")
				state = "chase"
				_cool = 2.3
				rig.get_node("arm_r").rotation.x = 0.0
				rig.get_node("weapon").position = Vector3(-0.42, 0.7, 0.3)
	_walk_anim(dt, vel.length() > 0.5)
	return vel


func hurt(dmg: int, dir: Vector3) -> bool:
	if hp <= 0:
		return false
	hp -= dmg
	knock = dir * 11.0
	_flash = 0.12
	rig.scale = Vector3(1.3, 0.7, 1.3) * rig.scale.x
	Fx.hit(world, position + Vector3(0, 0.6, 0))
	if state == "windup" or state == "aim":
		state = "chase"
		_cool = 0.8
	if hp <= 0:
		_die()
	return true


func _die() -> void:
	if id != "":
		world.dead[id] = true
	Sfx.play("enemy_die")
	var col := Color(0.4, 0.85, 0.4) if kind in ["slime", "mini", "goblin"] else Color(0.95, 0.95, 0.9)
	Fx.puff(world, position + Vector3(0, 0.5, 0), col, 12, 5.0, 0.3)
	Fx.puff(world, position + Vector3(0, 0.5, 0), Color.WHITE, 6, 3.0, 0.25)
	if kind != "mini":
		var r := randf()
		if r < 0.45:
			world.spawn_pickup("coin", position)
		elif r < 0.6:
			world.spawn_pickup("heart", position)
	Chars.set_flash(rig, 1.0)
	var tw := create_tween()
	tw.tween_property(rig, "scale", Vector3(1.6, 0.05, 1.6), 0.15)
	tw.tween_callback(queue_free)
