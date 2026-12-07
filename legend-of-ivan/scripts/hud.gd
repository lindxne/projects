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

func _draw_hud() -> void:
	var font := ThemeDB.fallback_font
	var hearts := Game.max_hp / 2
	drawer.draw_rect(Rect2(2, 2, maxi(hearts * 9 + 5, 66), 25), Color(0, 0, 0, 0.45))
	for i in hearts:
		var v := Game.hp - i * 2
		var tex: Texture2D = Art.heart_full if v >= 2 else (Art.heart_half if v == 1 else Art.heart_empty)
		drawer.draw_texture(tex, Vector2(5 + i * 9, 4))
	drawer.draw_texture(Art.coin_tex, Vector2(5, 15))
	drawer.draw_string_outline(font, Vector2(15, 22), "%d" % Game.coins, HORIZONTAL_ALIGNMENT_LEFT, -1, 8, 2, Color.BLACK)
	drawer.draw_string(font, Vector2(15, 22), "%d" % Game.coins, HORIZONTAL_ALIGNMENT_LEFT, -1, 8, Color.WHITE)
	drawer.draw_texture(Art.key_tex, Vector2(36, 14))
	drawer.draw_string_outline(font, Vector2(46, 22), "%d" % Game.keys, HORIZONTAL_ALIGNMENT_LEFT, -1, 8, 2, Color.BLACK)
	drawer.draw_string(font, Vector2(46, 22), "%d" % Game.keys, HORIZONTAL_ALIGNMENT_LEFT, -1, 8, Color.WHITE)
	if Game.has_sword:
		drawer.draw_set_transform(Vector2(60, 20), PI / 4.0, Vector2(0.7, 0.7))
		drawer.draw_texture(Art.sword_texture, Vector2(-2.5, -7))
		drawer.draw_set_transform(Vector2.ZERO, 0.0, Vector2.ONE)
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
