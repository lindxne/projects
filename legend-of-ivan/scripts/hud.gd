extends CanvasLayer

var drawer: Control
var fade: ColorRect
var msg := ""
var msg_t := 0.0

func _ready() -> void:
	layer = 10
	drawer = Control.new()
	drawer.set_anchors_preset(Control.PRESET_FULL_RECT)
	drawer.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(drawer)
	drawer.draw.connect(_draw_hud)
	fade = ColorRect.new()
	fade.color = Color(0, 0, 0, 0)
	fade.set_anchors_preset(Control.PRESET_FULL_RECT)
	fade.mouse_filter = Control.MOUSE_FILTER_IGNORE
	add_child(fade)

func show_message(text: String) -> void:
	msg = text
	msg_t = 3.0

func fade_in() -> void:
	fade.color.a = 1.0
	create_tween().tween_property(fade, "color:a", 0.0, 0.45)

func _process(delta: float) -> void:
	if get_tree().paused:
		return
	msg_t = maxf(msg_t - delta, 0.0)
	drawer.queue_redraw()

func _text(pos: Vector2, t: String, size := 8, col := Color.WHITE) -> void:
	var font := ThemeDB.fallback_font
	drawer.draw_string_outline(font, pos, t, HORIZONTAL_ALIGNMENT_LEFT, -1, size, 3, Color(0.12, 0.06, 0.1))
	drawer.draw_string(font, pos, t, HORIZONTAL_ALIGNMENT_LEFT, -1, size, col)

func _slot(c: Vector2, label: String, item: Texture2D) -> void:
	drawer.draw_circle(c, 11.0, Color(0.22, 0.12, 0.1))
	drawer.draw_circle(c, 10.0, Color(0.93, 0.84, 0.56))
	drawer.draw_circle(c, 8.0, Color(0.99, 0.95, 0.78))
	if item:
		drawer.draw_set_transform(c, PI / 4.0, Vector2(0.9, 0.9))
		drawer.draw_texture(item, -item.get_size() / 2.0)
		drawer.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
	_text(c + Vector2(4, 11), label, 7, Color(1, 0.9, 0.4))

func _draw_hud() -> void:
	var font := ThemeDB.fallback_font
	var hearts := Game.max_hp / 2
	for i in hearts:
		var v := Game.hp - i * 2
		var tex: Texture2D = Art.heart_full if v >= 2 else (Art.heart_half if v == 1 else Art.heart_empty)
		drawer.draw_texture(tex, Vector2(6 + (i % 10) * 8, 5 + (i / 10) * 8))
	var y := 5 + int(ceil(hearts / 10.0)) * 8 + 2
	drawer.draw_texture(Art.coin_tex, Vector2(6, y))
	_text(Vector2(16, y + 7), "%d" % Game.coins)
	if Game.keys > 0:
		drawer.draw_texture(Art.key_tex, Vector2(36, y))
		_text(Vector2(46, y + 7), "%d" % Game.keys)
	_slot(Vector2(281, 15), "B", null)
	_slot(Vector2(305, 20), "A", Art.sword_texture if Game.has_sword else null)
	if msg_t > 0.0:
		var a := minf(1.0, msg_t * 2.0)
		drawer.draw_string_outline(font, Vector2(0, 112), msg, HORIZONTAL_ALIGNMENT_CENTER, 320, 8, 3, Color(0, 0, 0, a))
		drawer.draw_string(font, Vector2(0, 112), msg, HORIZONTAL_ALIGNMENT_CENTER, 320, 8, Color(1, 0.95, 0.6, a))
	var world = Game.main.world if Game.main else null
	if world and world.boss and is_instance_valid(world.boss) and world.boss.state != "sleep" and world.boss.state != "dead":
		var b: Boss = world.boss
		drawer.draw_rect(Rect2(99, 6, 122, 8), Color(0, 0, 0, 0.7))
		drawer.draw_rect(Rect2(100, 7, 120.0 * maxf(b.hp, 0) / Boss.MAX_HP, 6), Color(0.85, 0.15, 0.3))
		drawer.draw_string_outline(font, Vector2(0, 23), "КОРОЛЬ СЛИЗНЕЙ", HORIZONTAL_ALIGNMENT_CENTER, 320, 7, 2, Color.BLACK)
		drawer.draw_string(font, Vector2(0, 23), "КОРОЛЬ СЛИЗНЕЙ", HORIZONTAL_ALIGNMENT_CENTER, 320, 7, Color(1, 0.8, 0.9))
