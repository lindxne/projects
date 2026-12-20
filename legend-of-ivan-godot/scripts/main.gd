extends Node2D

const VIEWPORT_SIZE := Vector2(768, 512)
const INTERIOR_SIZE := Vector2(384, 256)
const INTERIOR_DOOR := Vector2(192, 228)
const INTERIOR_SPAWN := Vector2(192, 207)
const PICKUP_DISTANCE := 26.0
const CHEST_PICKUP_DISTANCE := 34.0
const PICKUP_PRESENTATION_TIME := 1.4
const EXTERIOR_ZOOM_MIN := 1.5
const EXTERIOR_ZOOM_MAX := 3.0
const EXTERIOR_ZOOM_STEP := 0.25
const EXTERIOR_TEXTURE := preload("res://assets/mira-exterior.png")
const MIRA17_SCREEN_TEXTURE := preload("res://assets/mira17-tiled-screen.png")
const MIRA17_CANOPY_TEXTURE := preload("res://assets/mira17-canopies.png")
const MIRA17_DOOR_IN_SCREEN := Vector2(344, 73)
const MIRA17_SCREEN_SIZE := Vector2(512, 384)
const MIRA17_SOLIDS := [
	[Vector2(0, 33), Vector2(326, 40), "Mira17FacadeLeft"],
	[Vector2(362, 33), Vector2(150, 40), "Mira17FacadeRight"],
	[Vector2(-16, 0), Vector2(16, 384), "Mira17WestEdge"],
	[Vector2(512, 0), Vector2(16, 384), "Mira17EastEdge"],
	[Vector2(0, 384), Vector2(512, 16), "Mira17SouthEdge"],
	[Vector2(62, 45), Vector2(52, 52), "Mira17TreeA"],
	[Vector2(162, 85), Vector2(52, 55), "Mira17TreeB"],
	[Vector2(432, 85), Vector2(52, 55), "Mira17TreeC"],
	[Vector2(112, 182), Vector2(48, 60), "Mira17TreeD"],
	[Vector2(60, 265), Vector2(56, 67), "Mira17TreeE"],
	[Vector2(430, 188), Vector2(56, 62), "Mira17TreeF"],
	[Vector2(392, 265), Vector2(56, 67), "Mira17TreeG"],
	[Vector2(0, 70), Vector2(122, 92), "Mira17Playground"],
	[Vector2(0, 55), Vector2(150, 20), "Mira17HedgeWest"],
	[Vector2(172, 55), Vector2(138, 25), "Mira17HedgeMiddle"],
	[Vector2(382, 58), Vector2(86, 22), "Mira17HedgeEast"],
	[Vector2(251, 108), Vector2(40, 16), "Mira17BenchNorth"],
	[Vector2(335, 180), Vector2(48, 16), "Mira17BenchSouth"],
	[Vector2(232, 136), Vector2(12, 12), "Mira17LampWest"],
	[Vector2(409, 188), Vector2(12, 14), "Mira17LampEast"],
	[Vector2(39, 210), Vector2(36, 22), "Mira17Bush0"],
	[Vector2(191, 200), Vector2(36, 22), "Mira17Bush1"],
	[Vector2(166, 259), Vector2(36, 22), "Mira17Bush2"],
	[Vector2(12, 330), Vector2(36, 22), "Mira17Bush3"],
	[Vector2(156, 326), Vector2(36, 22), "Mira17Bush4"],
	[Vector2(314, 208), Vector2(36, 22), "Mira17Bush5"],
	[Vector2(369, 221), Vector2(36, 22), "Mira17Bush6"],
	[Vector2(327, 287), Vector2(36, 22), "Mira17Bush7"],
	[Vector2(456, 330), Vector2(36, 22), "Mira17Bush8"],
	[Vector2(482, 108), Vector2(36, 22), "Mira17Bush9"],
	[Vector2(242, 70), Vector2(36, 22), "Mira17Bush10"],
]
const INTERIOR_TEXTURE := preload("res://assets/mira-interior.png")
const EXTERIOR_LAYOUT_PATH := "res://maps/khatezhino-slice.json"

var exterior_layout: Dictionary
var exterior_size: Vector2
var exterior_door: Vector2
var exterior_spawn: Vector2
var dummy_position: Vector2
var chest_position: Vector2
var microphone_pickup_position: Vector2
var mira17_screen_origin: Vector2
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
var exterior_zoom := 2.25
var canopy_layer: Node2D
var microphone_collected := false
var armor_collected := false
var chest_unlocked := false
var chest_opened := false
var chapter_complete := false
var pickup_presenting := false
var pickup_title := ""

func _ready() -> void:
	player = $Player
	exterior_layout = JSON.parse_string(FileAccess.get_file_as_string(EXTERIOR_LAYOUT_PATH))
	exterior_size = _map_point([exterior_layout.width, exterior_layout.height])
	exterior_door = _map_point(exterior_layout.markers.door)
	exterior_spawn = _map_point(exterior_layout.markers.spawn)
	mira17_screen_origin = exterior_door - MIRA17_DOOR_IN_SCREEN
	dummy_position = _map_point(exterior_layout.markers.dummy)
	chest_position = _map_point(exterior_layout.markers.chest)
	microphone_pickup_position = _map_point(exterior_layout.markers.microphone)
	player.position = exterior_spawn
	player.get_node("Camera2D").zoom = Vector2.ONE * exterior_zoom
	player.microphone_swung.connect(_on_microphone_swung)
	_build_exterior_collision()
	_set_camera_limits(exterior_size)
	canopy_layer = Node2D.new()
	canopy_layer.z_index = 25
	canopy_layer.draw.connect(_draw_canopies)
	add_child(canopy_layer)
	queue_redraw()
	if canopy_layer:
		canopy_layer.queue_redraw()
	if "--smoke" in OS.get_cmdline_user_args():
		_run_smoke.call_deferred()

func _process(delta: float) -> void:
	message_left = maxf(message_left - delta, 0.0)
	dummy_flash = maxf(dummy_flash - delta, 0.0)
	help_left = maxf(help_left - delta, 0.0)
	nearby_door = _is_near_active_door()
	$FadeLayer/FadeRect.color.a = fade_amount
	if not inside and not microphone_collected and not pickup_presenting:
		if player.position.distance_to(microphone_pickup_position) < PICKUP_DISTANCE:
			_collect_microphone()
	if not inside and chest_unlocked and not chest_opened and not pickup_presenting:
		if player.position.distance_to(chest_position) < CHEST_PICKUP_DISTANCE:
			_open_armor_chest()

	var move_input := Input.get_vector("move_left", "move_right", "move_up", "move_down")
	if nearby_door and not transitioning and _is_moving_through_door(move_input):
		_transition_location(not inside)

	queue_redraw()
	if canopy_layer:
		canopy_layer.queue_redraw()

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
	if canopy_layer:
		canopy_layer.queue_redraw()

func _draw() -> void:
	var texture := INTERIOR_TEXTURE if inside else EXTERIOR_TEXTURE
	var size := INTERIOR_SIZE if inside else exterior_size
	draw_texture_rect(texture, Rect2(Vector2.ZERO, size), false)
	if not inside:
		draw_texture(MIRA17_SCREEN_TEXTURE, mira17_screen_origin)
		_draw_exterior_labels()
		_draw_training_dummy()
		_draw_reward_chest()
		_draw_microphone_pickup()

func _draw_canopies() -> void:
	_draw_canopy_crops()
	_draw_ui(canopy_layer)

func _draw_canopy_crops() -> void:
	if not inside:
		canopy_layer.draw_texture(MIRA17_CANOPY_TEXTURE, mira17_screen_origin)

func _draw_exterior_labels() -> void:
	var font := ThemeDB.fallback_font
	var camera: Camera2D = player.get_node("Camera2D")
	if camera.zoom.x >= 0.85:
		return
	for label: Dictionary in exterior_layout.labels:
		if label.kind == "path":
			continue
		var point := _map_point(label.point)
		var text: String = label.text
		var font_size := 15 if label.kind != "path" else 11
		var width := font.get_string_size(text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size).x
		var origin := point - Vector2(width * 0.5, 0.0)
		draw_rect(Rect2(origin - Vector2(5, font_size - 2), Vector2(width + 10, font_size + 4)), Color("#2e433b"))
		draw_string(font, origin, text, HORIZONTAL_ALIGNMENT_LEFT, -1, font_size, Color("#f4e6bb"))

func _draw_microphone_pickup() -> void:
	if microphone_collected:
		return
	draw_set_transform(microphone_pickup_position)
	draw_ellipse(Vector2(0, 6), Vector2(7, 2), Color(0.05, 0.07, 0.08, 0.3))
	draw_line(Vector2(-4, 4), Vector2(3, -3), Color("#353b49"), 4.0)
	draw_line(Vector2(-3, 3), Vector2(3, -3), Color("#7b8790"), 2.0)
	draw_ellipse(Vector2(6, -6), Vector2(5, 4), Color("#252238"))
	draw_ellipse(Vector2(5, -7), Vector2(4, 3), Color("#9daeb2"))
	draw_line(Vector2(2, -8), Vector2(8, -4), Color("#4c626c"), 1.0)
	draw_line(Vector2(4, -9), Vector2(10, -5), Color("#d5e0d5"), 1.0)
	draw_line(Vector2(-10, -7), Vector2(-7, -7), Color("#f7d66d"), 1.0)
	draw_set_transform(Vector2.ZERO)

func _draw_training_dummy() -> void:
	if dummy_health <= 0:
		return

	var flash_color := Color("#fff6cf") if dummy_flash > 0.0 else Color("#b98a55")
	draw_set_transform(dummy_position)
	draw_ellipse(Vector2(0, 16), Vector2(11, 4), Color(0.05, 0.07, 0.08, 0.35))
	draw_rect(Rect2(-3, -2, 6, 25), Color("#4a3024"))
	draw_rect(Rect2(-12, 5, 24, 5), Color("#4a3024"))
	draw_circle(Vector2(0, -8), 10.0, flash_color)
	draw_arc(Vector2.ZERO, 18.0, 0.2, 2.9, 12, Color("#e3b761"), 2.0)
	draw_set_transform(Vector2.ZERO)

func _draw_reward_chest() -> void:
	draw_set_transform(chest_position)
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

func _draw_ui(canvas: CanvasItem) -> void:
	var camera: Camera2D = player.get_node("Camera2D")
	var view_size := VIEWPORT_SIZE / camera.zoom.x
	var camera_pos := camera.get_screen_center_position() - view_size * 0.5
	if help_left > 0.0:
		var panel := Rect2(camera_pos + Vector2(8, 8), Vector2(270, 32))
		canvas.draw_rect(panel, Color(0.04, 0.055, 0.06, 0.88))
		canvas.draw_rect(Rect2(panel.position, Vector2(3, panel.size.y)), Color("#d3a94f"))
		canvas.draw_string(ThemeDB.fallback_font, panel.position + Vector2(9, 13), "WASD / стрелки: идти    J: микрофон    Ctrl + колесо: масштаб", HORIZONTAL_ALIGNMENT_LEFT, -1, 8, Color("#fff8dc"))
		canvas.draw_string(ThemeDB.fallback_font, panel.position + Vector2(9, 26), "Вход: идти прямо в дверь", HORIZONTAL_ALIGNMENT_LEFT, -1, 8, Color("#bde0c4"))

	if message_left > 0.0:
		var message_width := ThemeDB.fallback_font.get_string_size(message, HORIZONTAL_ALIGNMENT_LEFT, -1, 10).x
		var m := camera_pos + Vector2((view_size.x - message_width) * 0.5, 55)
		canvas.draw_rect(Rect2(m - Vector2(8, 13), Vector2(message_width + 16, 21)), Color(0.04, 0.055, 0.06, 0.92))
		canvas.draw_string(ThemeDB.fallback_font, m, message, HORIZONTAL_ALIGNMENT_LEFT, -1, 10, Color("#ffe28a"))
	if pickup_presenting:
		var title_position := camera_pos + Vector2(view_size.x * 0.5 - 92, view_size.y * 0.18)
		canvas.draw_rect(Rect2(title_position - Vector2(10, 16), Vector2(184, 28)), Color(0.04, 0.055, 0.06, 0.94))
		canvas.draw_rect(Rect2(title_position - Vector2(10, 16), Vector2(184, 28)), Color("#d3a94f"), false, 1.0)
		canvas.draw_string(ThemeDB.fallback_font, title_position, pickup_title, HORIZONTAL_ALIGNMENT_CENTER, 164, 11, Color("#ffe28a"))

func _build_exterior_collision() -> void:
	_clear_solids()
	for feature: Dictionary in exterior_layout.buildings:
		_add_map_polygon(feature.points, "OSM%d" % int(feature.id), CollisionPolygon2D.BUILD_SOLIDS)
		for face: Array in _building_facades(feature):
			_add_map_polygon(face, "Facade%d" % int(feature.id), CollisionPolygon2D.BUILD_SOLIDS)
	for solid: Array in MIRA17_SOLIDS:
		_add_solid(Rect2(mira17_screen_origin + solid[0], solid[1]), solid[2])
	_add_solid(Rect2(chest_position - Vector2(15, 10), Vector2(30, 22)), "RewardChest")
	if dummy_health > 0:
		_add_solid(Rect2(dummy_position + Vector2(-10, -2), Vector2(20, 12)), "TrainingDummy")
	_add_map_polygon(exterior_layout.boundary, "SliceBoundary", CollisionPolygon2D.BUILD_SEGMENTS)
	_add_world_bounds(exterior_size)

func _map_point(point: Array) -> Vector2:
	return Vector2(point[0], point[1]) * float(exterior_layout.scale)

func _map_polygon(points: Array) -> PackedVector2Array:
	var polygon := PackedVector2Array()
	for point: Array in points:
		polygon.append(_map_point(point))
	return polygon

func _building_facades(feature: Dictionary) -> Array:
	var points: Array = feature.points
	var polygon := _map_polygon(points)
	var offset: Array = feature.get("projection", exterior_layout.building_projection[feature.kind])
	var direction := _map_point(offset)
	var winding := -1.0 if Geometry2D.is_polygon_clockwise(polygon) else 1.0
	var faces := []
	for i in points.size():
		var next := (i + 1) % points.size()
		if (polygon[next] - polygon[i]).cross(direction) * winding >= 0:
			continue
		var a: Array = points[i]
		var b: Array = points[next]
		faces.append([a, b, [b[0] + offset[0], b[1] + offset[1]], [a[0] + offset[0], a[1] + offset[1]]])
	return faces

func _add_map_polygon(points: Array, body_name: String, mode: CollisionPolygon2D.BuildMode) -> void:
	var body := StaticBody2D.new()
	body.name = body_name
	var shape := CollisionPolygon2D.new()
	shape.build_mode = mode
	shape.polygon = _map_polygon(points)
	body.add_child(shape)
	add_child(body)
	solids.append(body)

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
	var door_position := INTERIOR_DOOR if inside else exterior_door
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
	await _present_important_item("armor", "Жилет «Ритм»", "Глава 1 завершена: жилет получен")
	chapter_complete = true
	message_left = 3.0

func _present_important_item(item_kind: String, title: String, completion_message: String) -> void:
	pickup_presenting = true
	pickup_title = title
	player.controls_enabled = false
	player.present_item(item_kind)
	queue_redraw()
	if canopy_layer:
		canopy_layer.queue_redraw()
	await get_tree().create_timer(PICKUP_PRESENTATION_TIME).timeout
	player.clear_presented_item()
	player.controls_enabled = true
	pickup_presenting = false
	message = completion_message
	message_left = 1.5
	queue_redraw()
	if canopy_layer:
		canopy_layer.queue_redraw()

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
		player.position = exterior_spawn
		camera.zoom = Vector2.ONE * exterior_zoom
		_set_camera_limits(exterior_size)
		queue_redraw()
		if canopy_layer:
			canopy_layer.queue_redraw()

func _set_camera_limits(size: Vector2) -> void:
	var camera: Camera2D = player.get_node("Camera2D")
	var bounds := Rect2(Vector2.ZERO, size)
	if size == exterior_size:
		bounds = Rect2(mira17_screen_origin, MIRA17_SCREEN_SIZE)
	camera.limit_left = int(bounds.position.x)
	camera.limit_top = int(bounds.position.y)
	camera.limit_right = int(bounds.end.x)
	camera.limit_bottom = int(bounds.end.y)
	camera.reset_smoothing()

func _on_microphone_swung(origin: Vector2, direction: Vector2) -> void:
	if inside or dummy_health <= 0:
		return
	var hit_point := origin + direction * 22.0
	if hit_point.distance_to(dummy_position) < 30.0:
		dummy_health -= 1
		dummy_flash = 0.12
		if dummy_health <= 0:
			chest_unlocked = true
			_build_exterior_collision()
			message = "Манекен побеждён. Сундук разблокирован"
		else:
			message = "Микрофон: %d / 3 удара" % (3 - dummy_health)
		message_left = 1.2
		queue_redraw()
		if canopy_layer:
			canopy_layer.queue_redraw()

func draw_ellipse(center: Vector2, radii: Vector2, color: Color) -> void:
	var points := PackedVector2Array()
	for i in range(20):
		var angle := TAU * float(i) / 20.0
		points.append(center + Vector2(cos(angle) * radii.x, sin(angle) * radii.y))
	draw_colored_polygon(points, color)

func _smoke_approach_door(action: StringName) -> void:
	Input.action_press(action)
	for frame in range(90):
		await get_tree().physics_frame
		if transitioning:
			break
	Input.action_release(action)
	while transitioning:
		await get_tree().process_frame

func _is_grid_aligned(points: Array, closed: bool) -> bool:
	var grid := int(exterior_layout.terrain_grid)
	var previous := _map_point(points[-1 if closed else 0])
	for point: Array in points:
		var position := _map_point(point)
		if int(position.x) % grid != 0 or int(position.y) % grid != 0:
			return false
		if position.x != previous.x and position.y != previous.y:
			return false
		previous = position
	return true

func _road_segment_hits_building(start: Vector2, end: Vector2) -> bool:
	var segment := PackedVector2Array([start, end])
	var sample_count := maxi(1, ceili(start.distance_to(end) / float(exterior_layout.scale)))
	for body in solids:
		var shape := body.get_child(0) as CollisionPolygon2D
		if shape == null or shape.build_mode != CollisionPolygon2D.BUILD_SOLIDS:
			continue
		if not Geometry2D.intersect_polyline_with_polygon(segment, shape.polygon).is_empty():
			return true
		for i in range(sample_count + 1):
			if Geometry2D.is_point_in_polygon(start.lerp(end, float(i) / sample_count), shape.polygon):
				return true
	return false

func _run_smoke() -> void:
	if EXTERIOR_TEXTURE.get_size() != exterior_size:
		push_error("Smoke failed: exterior texture and geometry sizes differ")
		get_tree().quit(1)
		return
	if MIRA17_SCREEN_TEXTURE.get_size() != Vector2(512, 384):
		push_error("Smoke failed: Mira 17 screen has unexpected dimensions")
		get_tree().quit(1)
		return
	if mira17_screen_origin + MIRA17_DOOR_IN_SCREEN != exterior_door:
		push_error("Smoke failed: Mira 17 screen door is not aligned to map geometry")
		get_tree().quit(1)
		return
	for building: Dictionary in exterior_layout.buildings:
		if not _is_grid_aligned(building.points, true):
			push_error("Smoke failed: building footprint off the terrain grid")
			get_tree().quit(1)
			return
	for road: Dictionary in exterior_layout.roads:
		if not _is_grid_aligned(road.points, false):
			push_error("Smoke failed: road centerline off the terrain grid")
			get_tree().quit(1)
			return
		for i in range(1, road.points.size()):
			var start := _map_point(road.points[i - 1])
			var end := _map_point(road.points[i])
			if _road_segment_hits_building(start, end):
				push_error("Smoke failed: road/path %d crosses a building collider" % int(road.id))
				get_tree().quit(1)
				return
	if not _is_grid_aligned(exterior_layout.boundary, true):
		push_error("Smoke failed: slice boundary off the terrain grid")
		get_tree().quit(1)
		return
	var outline := _map_polygon(exterior_layout.boundary)
	for label: Dictionary in exterior_layout.labels:
		if not Geometry2D.is_point_in_polygon(_map_point(label.point), outline):
			push_error("Smoke failed: exterior label outside the boundary: %s" % label.text)
			get_tree().quit(1)
			return
	for marker: Array in exterior_layout.markers.values():
		var point := _map_point(marker)
		if not Geometry2D.is_point_in_polygon(point, outline):
			push_error("Smoke failed: marker outside the exterior boundary")
			get_tree().quit(1)
			return
		for feature: Dictionary in exterior_layout.buildings:
			if Geometry2D.is_point_in_polygon(point, _map_polygon(feature.points)):
				push_error("Smoke failed: exterior marker inside a building footprint")
				get_tree().quit(1)
				return
			for face: Array in _building_facades(feature):
				if Geometry2D.is_point_in_polygon(point, _map_polygon(face)):
					push_error("Smoke failed: exterior marker inside a building façade")
					get_tree().quit(1)
					return
	await get_tree().physics_frame
	await get_tree().physics_frame
	var facade_probe := PhysicsPointQueryParameters2D.new()
	facade_probe.position = exterior_door - Vector2(0, 18)
	if get_world_2d().direct_space_state.intersect_point(facade_probe).is_empty():
		push_error("Smoke failed: the wall above the entrance has no collision")
		get_tree().quit(1)
		return
	player.position.x = exterior_door.x
	await _smoke_approach_door(&"move_up")
	if not inside or player.position != INTERIOR_SPAWN:
		push_error("Smoke failed: entering the building")
		get_tree().quit(1)
		return

	await _smoke_approach_door(&"move_down")
	if inside or player.position != exterior_spawn:
		push_error("Smoke failed: leaving the building")
		get_tree().quit(1)
		return

	for hit in range(3):
		_on_microphone_swung(dummy_position - Vector2(40, 0), Vector2.RIGHT)
	if dummy_health != 0 or not chest_unlocked:
		push_error("Smoke failed: microphone combat")
		get_tree().quit(1)
		return

	await _open_armor_chest()
	if not chest_opened or not armor_collected or not chapter_complete or pickup_presenting or not player.controls_enabled:
		push_error("Smoke failed: armor reward chest")
		get_tree().quit(1)
		return

	await _collect_microphone()
	if not microphone_collected or pickup_presenting or not player.controls_enabled:
		push_error("Smoke failed: important item pickup")
		get_tree().quit(1)
		return

	print("SMOKE PASS: exterior geometry and markers, automatic doors, combat reward chest, and important item pickups")
	get_tree().quit(0)
