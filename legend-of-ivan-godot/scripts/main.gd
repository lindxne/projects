extends Node2D

const EXTERIOR_SIZE := Vector2(1240, 760)
const INTERIOR_SIZE := Vector2(620, 380)
const BUILDING_17 := Rect2(650, 150, 300, 220)
const DOOR_17 := Rect2(786, 338, 28, 36)
const EXIT_DOOR := Rect2(296, 340, 28, 30)

var inside := false
var nearby_door := false
var message := ""
var message_left := 0.0
var dummy_health := 3
var dummy_flash := 0.0
var solids: Array[StaticBody2D] = []
var player: CharacterBody2D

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
	nearby_door = _is_near_active_door()

	if Input.is_action_just_pressed("interact") and nearby_door:
		if inside:
			_leave_building()
		else:
			_enter_building()

	queue_redraw()

func _draw() -> void:
	if inside:
		_draw_interior()
	else:
		_draw_exterior()
	_draw_ui()

func _draw_exterior() -> void:
	draw_rect(Rect2(Vector2.ZERO, EXTERIOR_SIZE), Color("#78ad52"))
	_draw_grass_texture(EXTERIOR_SIZE)

	draw_colored_polygon(PackedVector2Array([
		Vector2(0, 515), Vector2(270, 485), Vector2(570, 500),
		Vector2(870, 535), Vector2(1240, 505), Vector2(1240, 660),
		Vector2(850, 678), Vector2(520, 642), Vector2(240, 625), Vector2(0, 646)
	]), Color("#9aa0a1"))
	draw_polyline(PackedVector2Array([
		Vector2(0, 536), Vector2(275, 505), Vector2(570, 520),
		Vector2(870, 555), Vector2(1240, 525)
	]), Color("#d8dcda"), 3.0)

	draw_colored_polygon(PackedVector2Array([
		Vector2(270, 0), Vector2(310, 100), Vector2(340, 250),
		Vector2(390, 430), Vector2(430, 500), Vector2(505, 508),
		Vector2(455, 415), Vector2(420, 245), Vector2(395, 85), Vector2(385, 0)
	]), Color("#b5aa8d"))
	draw_polyline(PackedVector2Array([
		Vector2(332, 0), Vector2(350, 90), Vector2(380, 245), Vector2(420, 430), Vector2(467, 503)
	]), Color("#ded3b6"), 4.0)

	_draw_apartment_17a()
	_draw_apartment_17()
	_draw_trees()

	if dummy_health > 0:
		var c := Color("#ffffff") if dummy_flash > 0.0 else Color("#76543f")
		draw_rect(Rect2(1030, 430, 8, 54), Color("#3d3026"))
		draw_circle(Vector2(1034, 423), 18.0, c)
		draw_line(Vector2(1018, 452), Vector2(1050, 452), Color("#3d3026"), 5.0)
		draw_string(ThemeDB.fallback_font, Vector2(990, 505), "тренировочный манекен", HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color("#25322a"))
	else:
		draw_string(ThemeDB.fallback_font, Vector2(988, 470), "манекен побеждён", HORIZONTAL_ALIGNMENT_LEFT, -1, 12, Color("#eef1d8"))

func _draw_apartment_17a() -> void:
	var body := PackedVector2Array([
		Vector2(30, 75), Vector2(225, 75), Vector2(225, 135),
		Vector2(260, 135), Vector2(260, 340), Vector2(30, 340)
	])
	draw_colored_polygon(body, Color("#d7c9ac"))
	draw_polyline(PackedVector2Array([
		Vector2(30, 75), Vector2(225, 75), Vector2(225, 135),
		Vector2(260, 135), Vector2(260, 340), Vector2(30, 340), Vector2(30, 75)
	]), Color("#4f554f"), 5.0)
	draw_rect(Rect2(24, 65, 207, 16), Color("#7c3733"))
	draw_rect(Rect2(220, 125, 46, 16), Color("#7c3733"))
	for y in range(100, 315, 42):
		for x in range(52, 220, 52):
			draw_rect(Rect2(x, y, 20, 24), Color("#a9d5df"))
			draw_rect(Rect2(x + 9, y, 2, 24), Color("#e7f0e8"))
	draw_string(ThemeDB.fallback_font, Vector2(42, 360), "Мира, 17А", HORIZONTAL_ALIGNMENT_LEFT, -1, 18, Color("#f4f2dd"))

func _draw_apartment_17() -> void:
	draw_rect(BUILDING_17, Color("#e6d7bd"))
	draw_rect(Rect2(642, 138, 316, 22), Color("#8b3f38"))
	draw_rect(Rect2(650, 210, 300, 8), Color("#c5b496"))
	draw_rect(Rect2(650, 280, 300, 8), Color("#c5b496"))
	for floor_y in [174, 240, 304]:
		for x in range(675, 930, 48):
			draw_rect(Rect2(x, floor_y, 20, 24), Color("#acd8e2"))
			draw_rect(Rect2(x + 9, floor_y, 2, 24), Color("#edf4eb"))
	draw_rect(DOOR_17, Color("#55352b"))
	draw_rect(Rect2(791, 346, 18, 28), Color("#7c5141"))
	draw_circle(Vector2(806, 359), 1.5, Color("#f5cf62"))
	draw_string(ThemeDB.fallback_font, Vector2(660, 395), "Мира, 17", HORIZONTAL_ALIGNMENT_LEFT, -1, 18, Color("#f4f2dd"))

func _draw_trees() -> void:
	for p in [Vector2(520, 125), Vector2(580, 95), Vector2(1040, 110), Vector2(1120, 150), Vector2(1130, 350), Vector2(535, 350)]:
		draw_rect(Rect2(p.x - 4, p.y + 12, 8, 22), Color("#5b3a28"))
		draw_circle(p, 24.0, Color("#315f3b"))
		draw_circle(p + Vector2(-10, -7), 15.0, Color("#477e45"))
		draw_circle(p + Vector2(10, -5), 14.0, Color("#5b924b"))

func _draw_grass_texture(size: Vector2) -> void:
	for y in range(20, int(size.y), 46):
		for x in range(18 + (y % 3) * 7, int(size.x), 58):
			draw_line(Vector2(x, y), Vector2(x - 2, y - 5), Color("#609447"), 2.0)
			draw_line(Vector2(x, y), Vector2(x + 3, y - 4), Color("#94c568"), 2.0)

func _draw_interior() -> void:
	draw_rect(Rect2(Vector2.ZERO, INTERIOR_SIZE), Color("#4a3c37"))
	draw_rect(Rect2(20, 20, INTERIOR_SIZE.x - 40, INTERIOR_SIZE.y - 40), Color("#d9bd87"))
	for x in range(24, int(INTERIOR_SIZE.x - 20), 24):
		draw_line(Vector2(x, 22), Vector2(x, INTERIOR_SIZE.y - 22), Color("#c9a971"), 1.0)

	draw_rect(Rect2(55, 55, 180, 88), Color("#9d4f3f"))
	draw_rect(Rect2(64, 64, 162, 70), Color("#c96d53"))
	draw_rect(Rect2(76, 76, 138, 46), Color("#e2a46d"))
	draw_rect(Rect2(365, 58, 180, 66), Color("#536b62"))
	draw_rect(Rect2(375, 68, 160, 46), Color("#779185"))
	draw_rect(Rect2(420, 174, 92, 54), Color("#76533c"))
	draw_rect(Rect2(432, 186, 68, 30), Color("#b98d5c"))
	draw_rect(Rect2(70, 210, 56, 95), Color("#8c5b3b"))
	for y in [224, 247, 270]:
		draw_line(Vector2(74, y), Vector2(121, y), Color("#dfb97a"), 4.0)
	draw_circle(Vector2(170, 278), 22.0, Color("#365e40"))
	draw_rect(Rect2(160, 291, 20, 16), Color("#a75e45"))
	draw_rect(EXIT_DOOR, Color("#4e3028"))
	draw_rect(Rect2(302, 345, 16, 30), Color("#7a4b3a"))
	draw_string(ThemeDB.fallback_font, Vector2(36, 44), "Подъезд Мира, 17", HORIZONTAL_ALIGNMENT_LEFT, -1, 18, Color("#f9f1db"))

func _draw_ui() -> void:
	var camera: Camera2D = player.get_node("Camera2D")
	var camera_pos := camera.get_screen_center_position() - Vector2(320, 180)
	var panel := Rect2(camera_pos + Vector2(12, 12), Vector2(310, 57))
	draw_rect(panel, Color(0.06, 0.08, 0.09, 0.86))
	draw_string(ThemeDB.fallback_font, panel.position + Vector2(12, 21), "WASD / стрелки: идти   J / Пробел: микрофон", HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("#f3f0d5"))
	draw_string(ThemeDB.fallback_font, panel.position + Vector2(12, 42), "E / Enter: войти или выйти", HORIZONTAL_ALIGNMENT_LEFT, -1, 13, Color("#b9d9c0"))

	if nearby_door:
		var prompt := "E: выйти на улицу" if inside else "E: войти в Мира, 17"
		var p := camera_pos + Vector2(205, 310)
		draw_rect(Rect2(p - Vector2(10, 20), Vector2(230, 32)), Color(0.06, 0.08, 0.09, 0.9))
		draw_string(ThemeDB.fallback_font, p, prompt, HORIZONTAL_ALIGNMENT_LEFT, -1, 15, Color("#ffe392"))

	if message_left > 0.0:
		var m := camera_pos + Vector2(175, 92)
		draw_rect(Rect2(m - Vector2(12, 23), Vector2(290, 36)), Color(0.06, 0.08, 0.09, 0.92))
		draw_string(ThemeDB.fallback_font, m, message, HORIZONTAL_ALIGNMENT_LEFT, -1, 15, Color("#ffe392"))

func _build_exterior_collision() -> void:
	_clear_solids()
	_add_solid(BUILDING_17, "Building17")
	_add_solid(Rect2(30, 75, 195, 265), "Building17A")
	_add_solid(Rect2(225, 135, 35, 205), "Building17AWing")
	_add_world_bounds(EXTERIOR_SIZE)

func _build_interior_collision() -> void:
	_clear_solids()
	_add_solid(Rect2(0, 0, INTERIOR_SIZE.x, 20), "WallNorth")
	_add_solid(Rect2(0, 360, INTERIOR_SIZE.x, 20), "WallSouth")
	_add_solid(Rect2(0, 0, 20, INTERIOR_SIZE.y), "WallWest")
	_add_solid(Rect2(600, 0, 20, INTERIOR_SIZE.y), "WallEast")
	_add_solid(Rect2(55, 55, 180, 88), "RugTable")
	_add_solid(Rect2(365, 58, 180, 66), "Sofa")
	_add_solid(Rect2(420, 174, 92, 54), "Table")
	_add_solid(Rect2(70, 210, 56, 95), "Shelf")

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
	var door_center := EXIT_DOOR.get_center() if inside else DOOR_17.get_center()
	return player.position.distance_to(door_center) < 54.0

func _enter_building() -> void:
	inside = true
	_build_interior_collision()
	player.position = Vector2(310, 318)
	_set_camera_limits(INTERIOR_SIZE)
	message = "Внутри всё отдельного масштаба, не пустой экран."
	message_left = 3.0
	queue_redraw()

func _leave_building() -> void:
	inside = false
	_build_exterior_collision()
	player.position = Vector2(DOOR_17.get_center().x, DOOR_17.end.y + 42)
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
	var hit_point := origin + direction * 32.0
	if hit_point.distance_to(Vector2(1034, 446)) < 44.0:
		dummy_health -= 1
		dummy_flash = 0.12
		message = "Микрофон: %d / 3 удара" % (3 - dummy_health)
		message_left = 1.2
		queue_redraw()

func _run_smoke() -> void:
	_enter_building()
	if not inside or player.position != Vector2(310, 318):
		push_error("Smoke failed: entering the building")
		get_tree().quit(1)
		return

	_leave_building()
	if inside:
		push_error("Smoke failed: leaving the building")
		get_tree().quit(1)
		return

	for hit in range(3):
		_on_microphone_swung(Vector2(990, 446), Vector2.RIGHT)
	if dummy_health != 0:
		push_error("Smoke failed: microphone combat")
		get_tree().quit(1)
		return

	print("SMOKE PASS: movement scene, interior transition, and microphone combat")
	get_tree().quit(0)
