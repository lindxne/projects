class_name Enemy
extends Entity

var kind := "slime"
var hp := 2
var speed := 22.0
var damage := 1
var dir := Vector2.ZERO
var think_t := 0.0
var shoot_t := 2.0
var anim_t := 0.0
var active := false
var frames: Array = []

func setup(k: String) -> void:
	kind = k
	match k:
		"slime":
			hp = 2
			speed = 22.0
			damage = 1
		"goblin":
			hp = 3
			speed = 28.0
			damage = 2
		"archer":
			hp = 2
			speed = 18.0
			damage = 1
	box = Vector2(10, 6)

func _ready() -> void:
	frames = Art.enemy_frames[kind]
	add_shadow(12)
	sprite = Sprite2D.new()
	sprite.texture = frames[0]
	sprite.position = Vector2(0, -4)
	add_child(sprite)
	anim_t = randf() * 2.0
	think_t = randf() * 1.5
	shoot_t = randf_range(1.0, 3.0)

func _process(delta: float) -> void:
	if not active:
		return
	anim_t += delta
	sprite.texture = frames[int(anim_t * 4.0) % 2]
	invuln = maxf(invuln - delta, 0.0)
	sprite.modulate = Color(4, 4, 4) if invuln > 0.15 else Color.WHITE
	var pl: Player = world.player
	if not apply_knock(delta, 700.0):
		_ai(delta, pl)
	if pl and not pl.dead and hurt_rect().grow(-2).intersects(pl.hurt_rect()):
		pl.take_damage(damage, position)

func _wander(delta: float, spd: float) -> void:
	think_t -= delta
	if think_t <= 0.0:
		think_t = randf_range(0.8, 2.2)
		dir = Vector2.ZERO if randf() < 0.3 else Vector2.from_angle(randf() * TAU)
	var b := move_by(dir * spd * delta)
	if b != Vector2.ZERO:
		dir = Vector2.from_angle(randf() * TAU)

func _ai(delta: float, pl: Player) -> void:
	var to_p := Vector2.ZERO
	var dist := 99999.0
	if pl and not pl.dead:
		to_p = pl.position - position
		dist = to_p.length()
	match kind:
		"slime":
			_wander(delta, speed)
		"goblin":
			if dist < 110.0:
				var b := move_by(to_p.normalized() * speed * 1.7 * delta)
				if b.x > 0.0:
					move_by(Vector2(0, signf(to_p.y)) * speed * delta)
				if b.y > 0.0:
					move_by(Vector2(signf(to_p.x), 0) * speed * delta)
			else:
				_wander(delta, speed)
		"archer":
			if dist < 48.0:
				move_by(-to_p.normalized() * speed * 1.5 * delta)
			else:
				_wander(delta, speed)
			shoot_t -= delta
			if dist < 150.0 and shoot_t <= 0.0:
				shoot_t = randf_range(1.8, 2.8)
				world.spawn_projectile(position + Vector2(0, -6), to_p.normalized() * 95.0, "arrow", 1)
				Sfx.play("shoot")

func hurt(dmg: int, from: Vector2) -> void:
	if invuln > 0.0:
		return
	hp -= dmg
	invuln = 0.3
	knock = (position - from).normalized() * 230.0
	Sfx.play("hit")
	Game.feedback("medium")
	world.spawn_fx("hit_spark", position, (position - from).x < 0.0)
	_pop()
	if hp <= 0:
		die()

var _pop_tw: Tween

func _pop() -> void:
	if _pop_tw:
		_pop_tw.kill()
	sprite.scale = Vector2(1.3, 0.7)
	_pop_tw = create_tween()
	_pop_tw.tween_property(sprite, "scale", Vector2.ONE, 0.18).set_trans(Tween.TRANS_BACK).set_ease(Tween.EASE_OUT)

func die() -> void:
	world.spawn_fx("poof", position + Vector2(0, 4))
	Sfx.play("enemy_die")
	Game.kills += 1
	var r := randf()
	if r < 0.22:
		world.spawn_pickup("heart", position, true)
	elif r < 0.6:
		world.spawn_pickup("coin", position, true)
	world.enemies.erase(self)
	queue_free()
