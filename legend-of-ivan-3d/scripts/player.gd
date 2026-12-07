class_name Player
extends Node3D
## Иван: ходьба в 8 направлений, удар микрофоном, круговой удар, щит-крышка, перекат, поднять/бросить.

signal died

const SPEED := 7.0
const RADIUS := 0.4
const SWING_T := 0.26
const SPIN_T := 0.5
const ROLL_T := 0.42
const CHARGE_T := 0.55

var world: World
var level: Level
var rig: Node3D
var facing := Vector3(0, 0, 1)
var state := "move"
var t := 0.0
var inv := 0.0
var knock := Vector3.ZERO
var carry: Node3D
var charge := 0.0
var god := false
var prompt := ""
var moving := false
var _phase := 0.0
var _yaw := 0.0
var _hit_done := false
var _spin_hits := {}
var _roll_dir := Vector3.ZERO
var _dust := 0.0
var _p := {}


func setup(w: World) -> void:
	world = w
	level = w.level
	w.player = self
	rig = Chars.ivan()
	add_child(rig)
	add_child(Chars.blob_shadow(0.55))
	for n in ["head", "body", "arm_l", "arm_r", "leg_l", "leg_r", "mic", "shield"]:
		_p[n] = rig.get_node(n)


func reset_pose() -> void:
	state = "move"
	t = 0.0
	inv = 0.0
	knock = Vector3.ZERO
	charge = 0.0
	if carry and is_instance_valid(carry):
		carry.drop()
	carry = null
	rig.scale = Vector3.ONE
	rig.rotation = Vector3(0, _yaw, 0)
	rig.visible = true
	Chars.set_flash(rig, 0.0)


func _input_dir() -> Vector3:
	var v := Input.get_vector("move_left", "move_right", "move_up", "move_down")
	return Vector3(v.x, 0, v.y)


func _process(dt: float) -> void:
	dt = minf(dt, 0.05)
	t += dt
	inv = maxf(0.0, inv - dt)
	var dir := _input_dir()
	var vel := Vector3.ZERO
	moving = false
	match state:
		"move":
			var guard := Input.is_action_pressed("guard") and carry == null
			if dir.length() > 0.2:
				facing = dir.normalized()
				vel = dir.limit_length(1.0) * SPEED * (0.35 if guard else (0.8 if carry else 1.0))
				moving = true
			if Engine.get_process_frames() <= Game.ui_closed_frame + 1:
				pass
			elif Input.is_action_just_pressed("guard") and dir.length() > 0.2 and carry == null:
				_start("roll")
				_roll_dir = facing
				Sfx.play("roll")
			elif Input.is_action_just_pressed("attack"):
				if carry:
					_throw()
				elif Game.has_mic:
					_start_swing()
			elif Input.is_action_just_pressed("interact"):
				_interact()
			_update_prompt()
		"swing":
			vel = dir.limit_length(1.0) * SPEED * 0.3
			if not _hit_done and t >= 0.07:
				_hit_done = true
				_strike(facing, 1.35, 2.5, 2, {})
			if t >= SWING_T:
				if Input.is_action_pressed("attack"):
					_start("charge")
					charge = 0.0
				else:
					_start("move")
		"charge":
			if dir.length() > 0.2:
				facing = dir.normalized()
				vel = dir.limit_length(1.0) * SPEED * 0.45
				moving = true
			var before := charge
			charge += dt
			if before < CHARGE_T and charge >= CHARGE_T:
				Sfx.play("charged")
				Fx.ring(world, position, 1.6, Color(1, 1, 0.6, 0.9), 0.25)
			if not Input.is_action_pressed("attack"):
				if charge >= CHARGE_T:
					_start("spin")
					_spin_hits = {}
					Sfx.play("spin")
					Fx.slash(world, self, 0.0, TAU, 3.3, Color(1, 0.95, 0.5, 0.9))
					Game.shake(0.25)
				else:
					_start("move")
		"spin":
			vel = dir.limit_length(1.0) * SPEED * 0.3
			if t < 0.35:
				_strike(facing, PI, 3.3, 4, _spin_hits)
			if t >= SPIN_T:
				_start("move")
		"roll":
			vel = _roll_dir * 13.5 * (1.0 - 0.5 * t / ROLL_T)
			_dust -= dt
			if _dust <= 0.0:
				_dust = 0.07
				Fx.dust(world, position)
			if t >= ROLL_T:
				_start("move")
		"hurt":
			if t >= 0.28:
				_start("move")
		"lift":
			if t >= 0.22:
				_start("move")
		"item":
			if t >= 2.0:
				_start("move")
		"dead":
			pass
	knock = knock.lerp(Vector3.ZERO, 1.0 - exp(-dt * 9.0))
	vel += knock
	if vel.length() > 0.01 and state != "dead":
		position = level.slide(position, vel * dt, RADIUS)
	if carry and is_instance_valid(carry):
		carry.position = position + Vector3(0, 1.75, 0)
	_animate(dt)


func _start(s: String) -> void:
	state = s
	t = 0.0


func _start_swing() -> void:
	_start("swing")
	_hit_done = false
	Sfx.play("swing")
	rig.scale = Vector3(1.12, 0.9, 1.12)
	var yaw := atan2(facing.x, facing.z)
	Fx.slash(world, self, yaw + 1.35, yaw - 1.35, 2.5)


## Удар по врагам, горшкам и траве в секторе. half_arc — половина угла, done — кого уже задели.
func _strike(dir: Vector3, half_arc: float, reach: float, dmg: int, done: Dictionary) -> void:
	var any := false
	for e in world.enemies.duplicate():
		if not is_instance_valid(e) or e.hp <= 0 or done.has(e):
			continue
		var to: Vector3 = e.position - position
		to.y = 0
		var d := to.length()
		if d > reach + e.radius:
			continue
		if d > 0.3 and half_arc < PI and absf(dir.signed_angle_to(to, Vector3.UP)) > half_arc:
			continue
		done[e] = true
		if e.hurt(dmg, to.normalized() if d > 0.01 else dir):
			any = true
	for l in world.liftables.duplicate():
		if is_instance_valid(l) and l.state == "ground" and l.position.distance_to(position + dir * 1.2) < reach * 0.6 and not done.has(l):
			done[l] = true
			l.smash()
			any = true
	var cut := world.cut(position + dir * (1.3 if half_arc < PI else 0.0), 1.5 if half_arc < PI else reach)
	if cut > 0:
		Sfx.play("cut")
	if any:
		Sfx.play("hit")
		Game.shake(0.3)
		Game.hitstop(0.07)


func _interact() -> void:
	if carry:
		_throw()
		return
	var best: Node3D = null
	var bd := 2.4
	for n in world.npcs:
		if is_instance_valid(n) and n.position.distance_to(position) < bd:
			bd = n.position.distance_to(position)
			best = n
	if best:
		var to: Vector3 = best.position - position
		facing = Vector3(to.x, 0, to.z).normalized()
		best.talk()
		return
	var l := _near_liftable()
	if l:
		carry = l
		l.lift()
		_start("lift")
		Sfx.play("lift")


func _near_liftable() -> Node3D:
	var best: Node3D = null
	var bd := 1.7
	for l in world.liftables:
		if is_instance_valid(l) and l.state == "ground":
			var d: float = l.position.distance_to(position + facing * 0.5)
			if d < bd:
				bd = d
				best = l
	return best


func _update_prompt() -> void:
	prompt = ""
	if carry:
		prompt = "J / E — бросить"
		return
	for n in world.npcs:
		if is_instance_valid(n) and n.position.distance_to(position) < 2.4:
			prompt = "E — поговорить"
			return
	if _near_liftable():
		prompt = "E — поднять"


func _throw() -> void:
	if carry and is_instance_valid(carry):
		carry.throw(facing)
		Sfx.play("throw")
	carry = null
	rig.scale = Vector3(0.92, 1.12, 0.92)


func guarding() -> bool:
	return state == "move" and Input.is_action_pressed("guard") and carry == null


## Урон в половинках сердца. Возвращает true, если Иван его получил.
func hurt(half: int, from: Vector3, blockable := true) -> bool:
	if state == "dead" or state == "item" or inv > 0.0 or state == "roll":
		return false
	var away := position - from
	away.y = 0
	away = away.normalized() if away.length() > 0.01 else -facing
	if blockable and guarding() and facing.dot(-away) > 0.25:
		knock = away * 5.0
		Sfx.play("block")
		Fx.hit(world, position + facing * 0.6 + Vector3(0, 0.8, 0))
		inv = 0.25
		return false
	if god:
		return false
	Game.hearts = maxi(0, Game.hearts - half)
	Game.changed.emit()
	inv = 1.1
	knock = away * 10.0
	Sfx.play("hurt")
	Game.shake(0.5)
	Game.hitstop(0.09)
	Chars.set_flash(rig, 0.8)
	rig.scale = Vector3(1.2, 0.8, 1.2)
	if carry and is_instance_valid(carry):
		carry.drop()
		carry = null
	if Game.hearts <= 0:
		_start("dead")
		Sfx.play("gameover")
		died.emit()
	else:
		_start("hurt")
	return true


func hold_up_item() -> void:
	_start("item")
	facing = Vector3(0, 0, 1)


func _animate(dt: float) -> void:
	var yaw := atan2(facing.x, facing.z)
	_yaw = lerp_angle(_yaw, yaw, 1.0 - exp(-dt * 18.0))
	rig.scale = rig.scale.lerp(Vector3.ONE, 1.0 - exp(-dt * 12.0))
	rig.rotation = Vector3(0, _yaw, 0)
	rig.position.y = 0.0
	var mic: Node3D = _p.mic
	var sh: Node3D = _p.shield
	mic.visible = Game.has_mic
	sh.visible = Game.has_mic
	var sw := 0.0
	if moving:
		_phase += dt * 13.0
		sw = sin(_phase)
		rig.position.y = absf(sin(_phase)) * 0.07
	else:
		_phase = 0.0
		rig.position.y = sin(Time.get_ticks_msec() * 0.004) * 0.012
	_p.leg_l.rotation.x = sw * 0.8
	_p.leg_r.rotation.x = -sw * 0.8
	_p.arm_l.rotation = Vector3(-sw * 0.7, 0, 0.12)
	_p.arm_r.rotation = Vector3(sw * 0.7, 0, -0.12)
	_p.head.rotation.x = 0.0
	_p.body.rotation.x = 0.08 if moving else 0.0
	mic.scale = Vector3.ONE
	mic.position = Vector3(-0.44, 0.52, 0.12)
	mic.basis = Basis(Vector3.RIGHT, -1.15)
	sh.position = Vector3(0, 0.72, -0.3)
	sh.basis = Basis(Vector3.UP, PI)
	if carry:
		_p.arm_l.rotation = Vector3(PI, 0, 0.2)
		_p.arm_r.rotation = Vector3(PI, 0, -0.2)
	match state:
		"swing":
			var k := clampf(t / (SWING_T * 0.75), 0.0, 1.0)
			k = 1.0 - (1.0 - k) * (1.0 - k)
			mic.position = Vector3(0, 0.78, 0)
			mic.basis = Basis(Vector3.UP, lerpf(1.5, -1.5, k)) * Basis(Vector3.RIGHT, -0.1)
			mic.scale = Vector3.ONE * 1.5
			_p.arm_r.rotation = Vector3(-1.4, lerpf(1.2, -1.2, k), 0)
			_p.body.rotation.y = lerpf(0.5, -0.5, k)
		"charge":
			mic.position = Vector3(-0.3, 0.8, -0.1)
			mic.basis = Basis(Vector3.UP, -2.3) * Basis(Vector3.RIGHT, -0.4)
			mic.scale = Vector3.ONE * 1.5
			_p.arm_r.rotation = Vector3(0.9, 0, -0.4)
			var ready := charge >= CHARGE_T
			Chars.set_flash(mic, (0.5 + 0.5 * sin(Time.get_ticks_msec() * 0.03)) if ready else 0.0)
			if not ready:
				rig.position.x = 0.0
		"spin":
			rig.rotation.y = _yaw - t / SPIN_T * TAU * 1.5
			mic.position = Vector3(0, 0.78, 0)
			mic.basis = Basis(Vector3.RIGHT, -0.05)
			mic.scale = Vector3.ONE * 1.8
			_p.arm_r.rotation = Vector3(-1.5, 0, 0)
			_p.arm_l.rotation = Vector3(0, 0, 1.3)
		"roll":
			var k := t / ROLL_T
			rig.rotation = Vector3(0, _yaw, 0)
			rig.rotate_object_local(Vector3.RIGHT, k * TAU)
			rig.position.y = 0.55 * sin(k * PI) + 0.3 * sin(k * PI)
			rig.scale = Vector3(1.0, 0.8, 1.0)
		"hurt":
			_p.head.rotation.x = -0.4
			_p.arm_l.rotation = Vector3(0, 0, 1.2)
			_p.arm_r.rotation = Vector3(0, 0, -1.2)
		"item":
			_p.arm_r.rotation = Vector3(PI, 0, 0)
			mic.position = Vector3(-0.36, 1.45, 0)
			mic.basis = Basis(Vector3.RIGHT, -PI * 0.5)
			mic.scale = Vector3.ONE * 1.4
			rig.position.y = absf(sin(t * 9.0)) * 0.12 * maxf(0.0, 1.0 - t)
		"dead":
			rig.rotation = Vector3(-PI * 0.5 * minf(t * 3.0, 1.0), _yaw, 0)
			rig.position.y = 0.25 * minf(t * 3.0, 1.0)
	if state != "charge":
		Chars.set_flash(mic, 0.0)
	if guarding():
		sh.position = Vector3(0.12, 0.68, 0.48)
		sh.basis = Basis.IDENTITY
		_p.arm_l.rotation = Vector3(-1.3, -0.4, 0)
	# мигание при неуязвимости
	if state != "dead":
		rig.visible = inv <= 0.0 or state == "hurt" or int(Time.get_ticks_msec() / 70) % 2 == 0
	if inv < 0.85:
		for part in ["head", "body", "arm_l", "arm_r", "leg_l", "leg_r"]:
			Chars.set_flash(_p[part], 0.0)
