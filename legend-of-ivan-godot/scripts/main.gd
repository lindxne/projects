extends Node2D

const VIEWPORT_SIZE := Vector2(768, 512)
const EXTERIOR_SIZE := Vector2(4608, 3072)
const INTERIOR_SIZE := Vector2(384, 256)
const EXTERIOR_DOOR := Vector2(2520, 1980)
const INTERIOR_DOOR := Vector2(192, 228)
const EXTERIOR_SPAWN := Vector2(2520, 2045)
const INTERIOR_SPAWN := Vector2(192, 207)
const DUMMY_POSITION := Vector2(3030, 2160)
const CHEST_POSITION := Vector2(3100, 2160)
const MICROPHONE_PICKUP_POSITION := Vector2(2740, 2140)
const PICKUP_DISTANCE := 26.0
const PICKUP_PRESENTATION_TIME := 1.4
const EXTERIOR_ZOOM_MIN := 0.75
const EXTERIOR_ZOOM_MAX := 1.5
const EXTERIOR_ZOOM_STEP := 0.1
const EXTERIOR_TEXTURE := preload("res://assets/mira-exterior.png")
const INTERIOR_TEXTURE := preload("res://assets/mira-interior.png")

var inside := false
var nearby_door := false
var message := ""
var message_left := 0.0
var dummy_health := 3
var dummy_flash := 0.0
var solids: Array[StaticBody2D] = []
var player: CharacterBody2D
var fade_amount := 0.0
var transitioning := false
var help_left := 5.0
var exterior_zoom := 1.0
var microphone_collected := false
var armor_collected := false
var chest_unlocked := false
var chest_opened := false
var pickup_presenting := false
var pickup_title := ""

func _ready() -> void:
	player = $Player
	player.microphone_swung.connect(_on_microphone_swung)
	_build_exterior_collision()
	_set_camera_limits(EXTERIOR_SIZE)
	queue_redraw()
	if "--smoke" in OS.get_cmdline_user_args():
		_run_smoke.call_deferred()

func _process(delta: float) -> void:
	message_left = maxf(message_left - delta, 0.0)
	dummy_flash = maxf(dummy_flash - delta, 0.0)
	help_left = maxf(help_left - delta, 0.0)
	nearby_door = _is_near_active_door()
	$FadeLayer/FadeRect.color.a = fade_amount
	if not inside and not microphone_collected and not pickup_presenting:
		if player.position.distance_to(MICROPHONE_PICKUP_POSITION) < PICKUP_DISTANCE:
			_collect_microphone()
	if not inside and chest_unlocked and not chest_opened and not pickup_presenting:
		if player.position.distance_to(CHEST_POSITION) < PICKUP_DISTANCE:
			_open_armor_chest()

	var move_input := Input.get_vector("move_left", "move_right", "move_up", "move_down")
	if nearby_door and not transitioning and _is_moving_through_door(move_input):
		_transition_location(not inside)

	queue_redraw()

func _unhandled_input(event: InputEvent) -> void:
	if inside or transitioning or not (event is InputEventMouseButton):
		return
	var mouse_event := event as InputEventMouseButton
	if not mouse_event.ctrl_pressed or not mouse_event.pressed:
		return
	if mouse_event.button_index == MOUSE_BUTTON_WHEEL_UP:
		exterior_zoom = minf(exterior_zoom + EXTERIOR_ZOOM_STEP, EXTERIOR_ZOOM_MAX)
	elif mouse_event.button_index == MOUSE_BUTTON_WHEEL_DOWN:
		exterior_zoom = maxf(exterior_zoom - EXTERIOR_ZOOM_STEP, EXTERIOR_ZOOM_MIN)
	else:
		return
	var camera: Camera2D = player.get_node("Camera2D")
	camera.zoom = Vector2.ONE * exterior_zoom
	get_viewport().set_input_as_handled()
	queue_redraw()

func _draw() -> void:
	var texture := INTERIOR_TEXTURE if inside else EXTERIOR_TEXTURE
	var size := INTERIOR_SIZE if inside else EXTERIOR_SIZE
	draw_texture_rect(texture, Rect2(Vector2.ZERO, size), false)
	if not inside:
		_draw_training_dummy()
		_draw_reward_chest()
		_draw_microphone_pickup()
	_draw_ui()

func _draw_microphone_pickup() -> void:
	if microphone_collected:
		return
	draw_set_transform(MICROPHONE_PICKUP_POSITION)
	draw_ellipse(Vector2(0, 7), Vector2(9, 3), Color(0.05, 0.07, 0.08, 0.35))
	draw_line(Vector2(-5, 5), Vector2(5, -5), Color("#4c5260"), 5.0)
	draw_circle(Vector2(8, -8), 7.0, Color("#252238"))
	draw_circle(Vector2(6, -10), 2.0, Color("#80b8c2"))
	draw_line(Vector2(-14, -10), Vector2(-10, -10), Color("#f7d66d"), 2.0)
	draw_line(Vector2(10, -18), Vector2(10, -14), Color("#f7d66d"), 2.0)
	draw_set_transform(Vector2.ZERO)

func _draw_training_dummy() -> void:
	if dummy_health <= 0:
		draw_string(ThemeDB.fallback_font, DUMMY_POSITION + Vector2(-46, 34), "манекен побеждён", HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color("#f7e8b0"))
		return

	var flash_color := Color("#fff6cf") if dummy_flash > 0.0 else Color("#b98a55")
	draw_set_transform(DUMMY_POSITION)
	draw_ellipse(Vector2(0, 16), Vector2(11, 4), Color(0.05, 0.07, 0.08, 0.35))
	draw_rect(Rect2(-3, -2, 6, 25), Color("#4a3024"))
	draw_rect(Rect2(-12, 5, 24, 5), Color("#4a3024"))
	draw_circle(Vector2(0, -8), 10.0, flash_color)
	draw_arc(Vector2.ZERO, 18.0, 0.2, 2.9, 12, Color("#e3b761"), 2.0)
	draw_set_transform(Vector2.ZERO)

func _draw_reward_chest() -> void:
	draw_set_transform(CHEST_POSITION)
	draw_ellipse(Vector2(0, 10), Vector2(13, 4), Color(0.05, 0.07, 0.08, 0.35))
	if chest_opened:
		draw_rect(Rect2(-13, 1, 26, 13), Color("#74472d"))
		draw_rect(Rect2(-11, 3, 22, 4), Color("#d3a94f"))
		draw_rect(Rect2(-13, -12, 26, 9), Color("#9d6438"))
		draw_line(Vector2(-13, -3), Vector2(-10, -12), Color("#4a3024"), 2.0)
		draw_line(Vector2(13, -3), Vector2(10, -12), Color("#4a3024"), 2.0)
	else:
		var wood := Color("#a86a38") if chest_unlocked else Color("#76503a")
		var metal := Color("#f0c65c") if chest_unlocked else Color("#8d8377")
		draw_rect(Rect2(-13, -8, 26, 22), wood)
		draw_rect(Rect2(-13, -8, 26, 6), wood.lightened(0.12))
		draw_line(Vector2(-13, -1), Vector2(13, -1), Color("#4a3024"), 2.0)
		draw_rect(Rect2(-3, -3, 6, 9), metal)
	draw_set_transform(Vector2.ZERO)

func _draw_ui() -> void:
	var camera: Camera2D = player.get_node("Camera2D")
	var view_size := VIEWPORT_SIZE / camera.zoom.x
	var camera_pos := camera.get_screen_center_position() - view_size * 0.5
	if help_left > 0.0:
		var panel := Rect2(camera_pos + Vector2(8, 8), Vector2(270, 32))
		draw_rect(panel, Color(0.04, 0.055, 0.06, 0.88))
		draw_rect(Rect2(panel.position, Vector2(3, panel.size.y)), Color("#d3a94f"))
		draw_string(ThemeDB.fallback_font, panel.position + Vector2(9, 13), "WASD / стрелки: идти    J: микрофон    Ctrl + колесо: масштаб", HORIZONTAL_ALIGNMENT_LEFT, -1, 8, Color("#fff8dc"))
		draw_string(ThemeDB.fallback_font, panel.position + Vector2(9, 26), "Вход: идти прямо в дверь", HORIZONTAL_ALIGNMENT_LEFT, -1, 8, Color("#bde0c4"))

	if message_left > 0.0:
		var m := camera_pos + Vector2(view_size.x * 0.5 - 66, 55)
		draw_rect(Rect2(m - Vector2(8, 13), Vector2(210, 21)), Color(0.04, 0.055, 0.06, 0.92))
		draw_string(ThemeDB.fallback_font, m, message, HORIZONTAL_ALIGNMENT_LEFT, -1, 10, Color("#ffe28a"))
	if pickup_presenting:
		var title_position := camera_pos + Vector2(view_size.x * 0.5 - 92, view_size.y * 0.72)
		draw_rect(Rect2(title_position - Vector2(10, 16), Vector2(184, 28)), Color(0.04, 0.055, 0.06, 0.94))
		draw_rect(Rect2(title_position - Vector2(10, 16), Vector2(184, 28)), Color("#d3a94f"), false, 1.0)
		draw_string(ThemeDB.fallback_font, title_position, pickup_title, HORIZONTAL_ALIGNMENT_CENTER, 164, 11, Color("#ffe28a"))

func _build_exterior_collision() -> void:
	_clear_solids()
	_add_solid(Rect2(1440, 1005, 840, 165), "Mira17ATop")
	_add_solid(Rect2(1440, 1005, 522, 600), "Mira17ASide")
	_add_solid(Rect2(2300, 1562, 356, 424), "Mira17Upper")
	_add_solid(Rect2(2300, 1862, 396, 124), "Mira17Bottom")
	_add_solid(Rect2(2445, 1005, 360, 144), "NorthApartment")
	_add_solid(Rect2(2865, 1335, 354, 144), "EastApartment")
	_add_solid(Rect2(3414, 1080, 192, 510), "EastTower")
	_add_world_bounds(EXTERIOR_SIZE)

func _build_interior_collision() -> void:
	_clear_solids()
	_add_solid(Rect2(18, 16, 347, 19), "NorthWall")
	_add_solid(Rect2(18, 16, 20, 223), "WestWall")
	_add_solid(Rect2(345, 16, 20, 223), "EastWall")
	_add_solid(Rect2(18, 221, 146, 18), "SouthWallLeft")
	_add_solid(Rect2(220, 221, 145, 18), "SouthWallRight")
	_add_solid(Rect2(224, 48, 48, 57), "BedLeft")
	_add_solid(Rect2(286, 48, 48, 57), "BedRight")
	_add_solid(Rect2(58, 120, 90, 46), "Table")
	_add_solid(Rect2(257, 162, 69, 53), "Cabinet")
	_add_solid(Rect2(55, 48, 75, 29), "Shelf")
	_add_world_bounds(INTERIOR_SIZE)

func _add_solid(rect: Rect2, node_name: String) -> void:
	var body := StaticBody2D.new()
	body.name = node_name
	var shape := CollisionShape2D.new()
	var rectangle := RectangleShape2D.new()
	rectangle.size = rect.size
	shape.shape = rectangle
	shape.position = rect.position + rect.size * 0.5
	body.add_child(shape)
	add_child(body)
	solids.append(body)

func _add_world_bounds(size: Vector2) -> void:
	_add_solid(Rect2(-20, -20, size.x + 40, 20), "NorthBound")
	_add_solid(Rect2(-20, size.y, size.x + 40, 20), "SouthBound")
	_add_solid(Rect2(-20, 0, 20, size.y), "WestBound")
	_add_solid(Rect2(size.x, 0, 20, size.y), "EastBound")

func _clear_solids() -> void:
	for body in solids:
		if is_instance_valid(body):
			body.queue_free()
	solids.clear()

func _is_near_active_door() -> bool:
	var door_position := INTERIOR_DOOR if inside else EXTERIOR_DOOR
	var door_delta := player.position - door_position
	var doorway_half_width := 28.0 if inside else 14.0
	return absf(door_delta.x) < doorway_half_width and absf(door_delta.y) < 30.0

func _is_moving_through_door(move_input: Vector2) -> bool:
	return move_input.y > 0.5 if inside else move_input.y < -0.5

func _collect_microphone() -> void:
	microphone_collected = true
	await _present_important_item("microphone", "Микрофон «Эхо-58»", "Новый микрофон добавлен")

func _open_armor_chest() -> void:
	chest_opened = true
	armor_collected = true
	await _present_important_item("armor", "Жилет «Ритм»", "Новая броня добавлена")

func _present_important_item(item_kind: String, title: String, completion_message: String) -> void:
	pickup_presenting = true
	pickup_title = title
	player.controls_enabled = false
	player.present_item(item_kind)
	queue_redraw()
	await get_tree().create_timer(PICKUP_PRESENTATION_TIME).timeout
	player.clear_presented_item()
	player.controls_enabled = true
	pickup_presenting = false
	message = completion_message
	message_left = 1.5
	queue_redraw()

func _transition_location(target_inside: bool) -> void:
	transitioning = true
	player.controls_enabled = false
	var fade_out := create_tween()
	fade_out.tween_property(self, "fade_amount", 1.0, 0.18)
	await fade_out.finished
	_apply_location(target_inside)
	var fade_in := create_tween()
	fade_in.tween_property(self, "fade_amount", 0.0, 0.18)
	await fade_in.finished
	player.controls_enabled = true
	transitioning = false

func _apply_location(target_inside: bool) -> void:
	inside = target_inside
	var camera: Camera2D = player.get_node("Camera2D")
	if inside:
		_build_interior_collision()
		player.position = INTERIOR_SPAWN
		camera.zoom = Vector2(2.0, 2.0)
		_set_camera_limits(INTERIOR_SIZE)
		message = "Мира, 17"
		message_left = 1.5
	else:
		_build_exterior_collision()
		player.position = EXTERIOR_SPAWN
		camera.zoom = Vector2.ONE * exterior_zoom
		_set_camera_limits(EXTERIOR_SIZE)
	queue_redraw()

func _set_camera_limits(size: Vector2) -> void:
	var camera: Camera2D = player.get_node("Camera2D")
	camera.limit_left = 0
	camera.limit_top = 0
	camera.limit_right = int(size.x)
	camera.limit_bottom = int(size.y)
	camera.reset_smoothing()

func _on_microphone_swung(origin: Vector2, direction: Vector2) -> void:
	if inside or dummy_health <= 0:
		return
	var hit_point := origin + direction * 22.0
	if hit_point.distance_to(DUMMY_POSITION) < 30.0:
		dummy_health -= 1
		dummy_flash = 0.12
		if dummy_health <= 0:
			chest_unlocked = true
			message = "Манекен побеждён. Сундук разблокирован"
		else:
			message = "Микрофон: %d / 3 удара" % (3 - dummy_health)
		message_left = 1.2
		queue_redraw()

func draw_ellipse(center: Vector2, radii: Vector2, color: Color) -> void:
	var points := PackedVector2Array()
	for i in range(20):
		var angle := TAU * float(i) / 20.0
		points.append(center + Vector2(cos(angle) * radii.x, sin(angle) * radii.y))
	draw_colored_polygon(points, color)

func _run_smoke() -> void:
	_apply_location(true)
	if not inside or player.position != INTERIOR_SPAWN:
		push_error("Smoke failed: entering the building")
		get_tree().quit(1)
		return

	_apply_location(false)
	if inside:
		push_error("Smoke failed: leaving the building")
		get_tree().quit(1)
		return

	for hit in range(3):
		_on_microphone_swung(Vector2(2990, 2160), Vector2.RIGHT)
	if dummy_health != 0 or not chest_unlocked:
		push_error("Smoke failed: microphone combat")
		get_tree().quit(1)
		return

	await _open_armor_chest()
	if not chest_opened or not armor_collected or pickup_presenting or not player.controls_enabled:
		push_error("Smoke failed: armor reward chest")
		get_tree().quit(1)
		return

	await _collect_microphone()
	if not microphone_collected or pickup_presenting or not player.controls_enabled:
		push_error("Smoke failed: important item pickup")
		get_tree().quit(1)
		return

	print("SMOKE PASS: automatic doors, combat reward chest, and important item pickups")
	get_tree().quit(0)
