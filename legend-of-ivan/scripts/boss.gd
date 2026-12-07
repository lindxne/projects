class_name Boss
extends Entity

const MAX_HP := 24

var hp := MAX_HP
var state := "sleep"
var timer := 0.0
var dir := Vector2.ZERO
var anim_t := 0.0
var spray_left := 0
var spray_off := 0.0
var arena := Rect2()

func blocked_at(at: Vector2) -> bool:
	if arena.has_area() and not arena.encloses(feet_rect(at)):
		return true
	return super.blocked_at(at)

func _ready() -> void:
	box = Vector2(22, 12)
	hurt_size = Vector2(26, 24)
	add_shadow(28)
	sprite = Sprite2D.new()
	sprite.texture = Art.boss_frames[0]
	sprite.position = Vector2(0, -12)
	add_child(sprite)

func enraged() -> bool:
	return hp <= MAX_HP / 2

func _process(delta: float) -> void:
	if state == "dead":
		return
	anim_t += delta
	sprite.texture = Art.boss_frames[int(anim_t * (5.0 if enraged() else 3.0)) % 2]
	invuln = maxf(invuln - delta, 0.0)
	sprite.modulate = Color(4, 4, 4) if invuln > 0.25 else (Color(1.3, 0.8, 0.8) if enraged() else Color.WHITE)
	var pl: Player = world.player
	if pl == null or pl.dead:
		return
	var to_p := pl.position - position
	apply_knock(delta, 400.0)
	match state:
		"sleep":
			if to_p.length() < 120.0:
				wake()
		"idle":
			timer -= delta
			move_by(to_p.normalized() * (34.0 if enraged() else 22.0) * delta)
			if timer <= 0.0:
				_choose()
		"telegraph":
			timer -= delta
			sprite.position.x = randf_range(-1.5, 1.5)
			if timer <= 0.0:
				sprite.position.x = 0.0
				state = "charge"
				timer = 0.9
				dir = to_p.normalized()
		"charge":
			timer -= delta
			var b := move_by(dir * (210.0 if enraged() else 165.0) * delta)
			if b != Vector2.ZERO or timer <= 0.0:
				if b != Vector2.ZERO:
					Sfx.play("thud")
				state = "idle"
				timer = 0.9 if enraged() else 1.3
		"spray":
			timer -= delta
			if timer <= 0.0:
				_fire_ring()
				spray_left -= 1
				timer = 0.35
				if spray_left <= 0:
					state = "idle"
					timer = 1.2
	if hurt_rect().grow(-3).intersects(pl.hurt_rect()):
		pl.take_damage(2, position)

func wake() -> void:
	if state != "sleep":
		return
	state = "idle"
	timer = 1.5
	Sfx.play("roar")
	Sfx.play_music("boss")
	Game.message("КОРОЛЬ СЛИЗНЕЙ пробудился!")

func _choose() -> void:
	if randf() < 0.5:
		state = "telegraph"
		timer = 0.6
		Sfx.play("roar")
	else:
		state = "spray"
		spray_left = 3 if enraged() else 1
		timer = 0.1
	if enraged() and randf() < 0.35 and world.enemies.size() < 6:
		world.spawn_enemy("slime", position + Vector2(randf_range(-20, 20), 14))

func _fire_ring() -> void:
	var n := 14 if enraged() else 10
	for i in n:
		var a := spray_off + TAU * i / n
		world.spawn_projectile(position + Vector2(0, -12), Vector2.from_angle(a) * 72.0, "fireball", 1)
	spray_off += 0.3
	Sfx.play("shoot")

func hurt(dmg: int, from: Vector2) -> void:
	if invuln > 0.0 or state == "dead":
		return
	wake()
	hp -= dmg
	invuln = 0.4
	knock = (position - from).normalized() * 80.0
	Sfx.play("hit")
	Game.feedback("large" if hp <= dmg else "medium")
	world.spawn_fx("hit_spark", position + Vector2(0, -6), (position - from).x < 0.0)
	if hp <= 0:
		die()

func die() -> void:
	state = "dead"
	Game.boss_defeated = true
	Sfx.stop_music()
	Sfx.play("boss_die")
	world.spawn_fx("boss_boom", position + Vector2(0, -12), false, 8)
	for i in 4:
		world.spawn_fx("poof", position + Vector2(randf_range(-20, 20), randf_range(-8, 8)), i % 2 == 0)
	world.on_boss_defeated(position)
	queue_free()
