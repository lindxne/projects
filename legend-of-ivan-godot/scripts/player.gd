extends CharacterBody2D

signal microphone_swung(origin: Vector2, direction: Vector2)

const SPEED := 122.0
const ATTACK_TIME := 0.22

var facing := Vector2.DOWN
var attack_left := 0.0
var controls_enabled := true

func _ready() -> void:
	z_index = 20
	queue_redraw()

func _physics_process(delta: float) -> void:
	if attack_left > 0.0:
		attack_left = maxf(attack_left - delta, 0.0)
		queue_redraw()

	var movement := Vector2.ZERO
	if controls_enabled:
		movement = Input.get_vector("move_left", "move_right", "move_up", "move_down")
		if movement.length_squared() > 0.01:
			if absf(movement.x) > absf(movement.y):
				facing = Vector2(signf(movement.x), 0.0)
			else:
				facing = Vector2(0.0, signf(movement.y))
		velocity = movement.normalized() * SPEED
	else:
		velocity = Vector2.ZERO

	move_and_slide()

	if controls_enabled and Input.is_action_just_pressed("attack") and attack_left <= 0.0:
		attack_left = ATTACK_TIME
		microphone_swung.emit(global_position, facing)
		queue_redraw()

func _draw() -> void:
	var moving := velocity.length_squared() > 1.0
	var bob := 1.0 if moving and (Time.get_ticks_msec() / 140) % 2 == 0 else 0.0

	draw_rect(Rect2(-7, 7 + bob, 5, 7), Color("#263648"))
	draw_rect(Rect2(2, 7 + bob, 5, 7), Color("#263648"))
	draw_rect(Rect2(-8, -4 + bob, 16, 13), Color("#e14d3f"))
	draw_rect(Rect2(-6, -2 + bob, 12, 9), Color("#f47b45"))
	draw_rect(Rect2(-6, -14 + bob, 12, 11), Color("#f2b98c"))
	draw_rect(Rect2(-7, -15 + bob, 14, 5), Color("#4b2c24"))
	draw_rect(Rect2(-5, -16 + bob, 10, 2), Color("#6b3d2e"))

	var eye_x := 3.0 if facing.x >= 0.0 else -5.0
	if facing.y < 0.0:
		draw_rect(Rect2(-5, -13 + bob, 10, 5), Color("#4b2c24"))
	else:
		draw_rect(Rect2(eye_x, -9 + bob, 2, 2), Color("#22303a"))

	if attack_left > 0.0:
		var tip := facing * 28.0
		var side := Vector2(-facing.y, facing.x)
		draw_line(facing * 5.0, tip, Color("#3a4652"), 4.0)
		draw_circle(tip + side * 1.0, 5.0, Color("#171d24"))
		draw_circle(tip + side * 1.0, 3.0, Color("#7a8b9a"))
