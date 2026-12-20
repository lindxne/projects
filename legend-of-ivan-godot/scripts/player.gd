extends CharacterBody2D

signal microphone_swung(origin: Vector2, direction: Vector2)

const SPEED := 96.0
const ATTACK_TIME := 0.22

var facing := Vector2.DOWN
var attack_left := 0.0
var controls_enabled := true
var presented_item := ""
@onready var sprite: Sprite2D = $Sprite2D

func _ready() -> void:
	z_index = 20
	_update_sprite(false)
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
	_update_sprite(movement.length_squared() > 0.01)

	if controls_enabled and Input.is_action_just_pressed("attack") and attack_left <= 0.0:
		attack_left = ATTACK_TIME
		microphone_swung.emit(global_position, facing)
		queue_redraw()

func _draw() -> void:
	_draw_ellipse(Vector2(0, 14), Vector2(7, 3), Color(0.08, 0.1, 0.11, 0.35))
	if not presented_item.is_empty():
		_draw_pickup_presentation()
	if attack_left > 0.0:
		var side := Vector2(-facing.y, facing.x)
		var start := facing * 10.0 - side * 8.0
		var finish := facing * 20.0 + side * 8.0
		draw_arc(Vector2.ZERO, 21.0, start.angle(), finish.angle(), 7, Color("#f7d66d"), 3.0)

func present_item(item_kind: String) -> void:
	presented_item = item_kind
	queue_redraw()

func clear_presented_item() -> void:
	presented_item = ""
	queue_redraw()

func _draw_pickup_presentation() -> void:
	draw_line(Vector2(-4, -3), Vector2(-8, -17), Color("#d99a66"), 4.0)
	draw_line(Vector2(4, -3), Vector2(8, -17), Color("#d99a66"), 4.0)
	if presented_item == "microphone":
		draw_line(Vector2(0, -21), Vector2(0, -34), Color("#4c5260"), 4.0)
		draw_circle(Vector2(0, -38), 6.0, Color("#252238"))
		draw_circle(Vector2(-2, -40), 2.0, Color("#80b8c2"))
		draw_line(Vector2(-13, -34), Vector2(-9, -34), Color("#f7d66d"), 2.0)
		draw_line(Vector2(9, -34), Vector2(13, -34), Color("#f7d66d"), 2.0)
	elif presented_item == "armor":
		var vest := PackedVector2Array([
			Vector2(-10, -43),
			Vector2(-3, -46),
			Vector2(0, -40),
			Vector2(3, -46),
			Vector2(10, -43),
			Vector2(8, -25),
			Vector2(-8, -25),
		])
		draw_colored_polygon(vest, Color("#4f7180"))
		draw_polyline(vest, Color("#253a46"), 2.0)
		draw_line(Vector2(0, -40), Vector2(0, -26), Color("#d3a94f"), 2.0)

func _update_sprite(moving: bool) -> void:
	var pair := 0
	if facing.x < 0.0:
		pair = 2
	elif facing.x > 0.0:
		pair = 4
	elif facing.y < 0.0:
		pair = 6
	var step := 1 if moving and (Time.get_ticks_msec() / 150) % 2 == 1 else 0
	sprite.frame = pair + step

func _draw_ellipse(center: Vector2, radii: Vector2, color: Color) -> void:
	var points := PackedVector2Array()
	for i in range(16):
		var angle := TAU * float(i) / 16.0
		points.append(center + Vector2(cos(angle) * radii.x, sin(angle) * radii.y))
	draw_colored_polygon(points, color)
