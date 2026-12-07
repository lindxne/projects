class_name Player
extends Entity

const SPEED := 74.0
const SWING_TIME := 0.24

var facing := Vector2.DOWN
var anim_t := 0.0
var swing_t := 0.0
var swing_hits := {}
var sword: Sprite2D
var arc: Sprite2D
var cam: Camera2D
var trauma := 0.0
var _shake_t := 0.0
var dead := false

func _ready() -> void:
	box = Vector2(10, 7)
	hurt_size = Vector2(10, 13)
	add_shadow(12)
	sprite = Sprite2D.new()
	sprite.texture = Art.player_frames["down"][0]
	sprite.position = Vector2(0, -9)
	add_child(sprite)
	arc = Sprite2D.new()
	arc.texture = Art.swing_arc
	arc.position = Vector2(0, -5)
	arc.visible = false
	arc.z_index = 2
	add_child(arc)
	sword = Sprite2D.new()
	sword.texture = Art.sword_texture
	sword.offset = Vector2(0, -4)
	sword.visible = false
	add_child(sword)
	cam = Camera2D.new()
	cam.position_smoothing_enabled = true
	cam.position_smoothing_speed = 9.0
	add_child(cam)
	cam.make_current()

func set_camera_limits(w: int, h: int) -> void:
	cam.limit_left = 0
	cam.limit_top = 0
	cam.limit_right = w
	cam.limit_bottom = h
	cam.reset_smoothing()

func add_trauma(amount: float) -> void:
	trauma = clampf(trauma + amount, 0.0, 1.0)

func _update_shake(delta: float) -> void:
	if trauma <= 0.0:
		return
	var real_dt := delta / maxf(Engine.time_scale, 0.0001)
	trauma = maxf(trauma - 1.6 * real_dt, 0.0)
	_shake_t += real_dt * 30.0
	var s := trauma * trauma
	cam.offset = Vector2(6.0 * s * sin(_shake_t * 1.7), 4.0 * s * sin(_shake_t * 2.3)).round()
	if trauma == 0.0:
		cam.offset = Vector2.ZERO

func _process(delta: float) -> void:
	_update_shake(delta)
	if dead:
		sprite.rotation += delta * 12.0
		return
	invuln = maxf(invuln - delta, 0.0)
	sprite.visible = invuln <= 0.0 or int(invuln * 20.0) % 2 == 0
	var dir := Input.get_vector("move_left", "move_right", "move_up", "move_down", 0.3)
	var moving := false
	if apply_knock(delta, 900.0):
		pass
	elif swing_t <= 0.0 and dir != Vector2.ZERO:
		moving = true
		var m := dir * SPEED * delta
		var b := move_by(m)
		if b.x > 0.0 and absf(dir.y) < 0.2:
			_nudge(Vector2(signf(dir.x), 0), 1, SPEED * delta * 0.8)
		if b.y > 0.0 and absf(dir.x) < 0.2:
			_nudge(Vector2(0, signf(dir.y)), 0, SPEED * delta * 0.8)
		if absf(dir.x) > absf(dir.y) + 0.05:
			facing = Vector2(signf(dir.x), 0)
		elif absf(dir.y) > absf(dir.x) + 0.05:
			facing = Vector2(0, signf(dir.y))
		elif facing.dot(dir) <= 0.0:
			facing = Vector2(signf(dir.x), 0) if dir.x != 0.0 else Vector2(0, signf(dir.y))
	if swing_t > 0.0:
		_update_swing(delta)
	if not Game.input_blocked():
		if Input.is_action_just_pressed("attack"):
			start_swing()
		elif Input.is_action_just_pressed("interact"):
			world.try_interact(self)
	_animate(delta, moving)

func _nudge(dirv: Vector2, axis: int, amount: float) -> void:
	for d in range(1, 7):
		for s in [-1, 1]:
			var test := position
			test[axis] += d * s
			if not blocked_at(test) and not blocked_at(test + dirv):
				_move_axis(s * amount, axis)
				return

func _animate(delta: float, moving: bool) -> void:
	var key := "down"
	if facing.y < 0:
		key = "up"
	elif facing.x != 0:
		key = "right"
	sprite.flip_h = facing.x < 0
	var frame := 0
	if moving:
		anim_t += delta
		frame = 1 + int(anim_t * 8.0) % 4
	sprite.texture = Art.player_frames[key][frame]

func start_swing() -> void:
	if swing_t > 0.0:
		return
	if not Game.has_sword:
		Game.message("У тебя нет микрофона! Поговори со стариком (E).")
		return
	swing_t = SWING_TIME
	swing_hits.clear()
	sword.visible = true
	Sfx.play("swing")
	_update_swing(0.0)

func _update_swing(delta: float) -> void:
	swing_t -= delta
	var p := clampf((1.0 - swing_t / SWING_TIME) * 1.4, 0.0, 1.0)
	var origin := Vector2(0, -5) + facing * 3.0
	sword.position = origin
	sword.rotation = facing.angle() + PI / 2.0 + lerpf(-1.3, 1.1, p)
	sword.z_index = -1 if facing == Vector2.UP else 1
	arc.visible = true
	arc.rotation = facing.angle()
	arc.modulate.a = 1.0 - p * 0.7
	arc.scale = Vector2.ONE * (0.8 + p * 0.25)
	var center := position + origin + facing * 11.0
	world.sword_hit(Rect2(center - Vector2(10, 10), Vector2(20, 20)), self)
	if swing_t <= 0.0:
		sword.visible = false
		arc.visible = false

func take_damage(amount: int, from: Vector2) -> void:
	if invuln > 0.0 or dead or Game.boss_defeated:
		return
	Game.hp = maxi(Game.hp - amount, 0)
	var away := position - from
	if away.length() < 0.1:
		away = -facing
	knock = away.normalized() * 220.0
	invuln = 1.0
	Sfx.play("hurt")
	Game.feedback("medium")
	world.spawn_fx("hurt_spark", position, away.x < 0.0, 6)
	if Game.hp <= 0:
		dead = true
		sword.visible = false
		arc.visible = false
		sprite.visible = true
		Sfx.stop_music()
		world.after(1.2, func(): Game.main.game_over())
