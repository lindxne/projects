class_name UI
extends RefCounted
## Builders for menu screens.

static func make_theme() -> Theme:
	var th := Theme.new()
	th.default_font_size = 8
	var normal := StyleBoxFlat.new()
	normal.bg_color = Color(0.1, 0.12, 0.2)
	normal.border_color = Color(0.55, 0.5, 0.3)
	normal.set_border_width_all(1)
	normal.set_content_margin_all(3)
	var focus := normal.duplicate() as StyleBoxFlat
	focus.bg_color = Color(0.32, 0.26, 0.08)
	focus.border_color = Color(1.0, 0.85, 0.3)
	th.set_stylebox("normal", "Button", normal)
	th.set_stylebox("hover", "Button", focus)
	th.set_stylebox("pressed", "Button", focus)
	th.set_stylebox("focus", "Button", focus)
	th.set_color("font_color", "Button", Color.WHITE)
	th.set_color("font_hover_color", "Button", Color(1, 0.9, 0.4))
	th.set_color("font_focus_color", "Button", Color(1, 0.9, 0.4))
	th.set_color("font_pressed_color", "Button", Color(1, 0.9, 0.4))
	return th

static func label(text: String, size: int, color := Color.WHITE) -> Label:
	var l := Label.new()
	l.text = text
	l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", color)
	l.add_theme_constant_override("outline_size", maxi(2, size / 5))
	l.add_theme_color_override("font_outline_color", Color(0, 0, 0))
	return l

static func screen(bg: Color, items: Array, buttons: Array) -> Control:
	var root := Control.new()
	root.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.theme = make_theme()
	var rect := ColorRect.new()
	rect.color = bg
	rect.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.add_child(rect)
	var center := CenterContainer.new()
	center.set_anchors_preset(Control.PRESET_FULL_RECT)
	root.add_child(center)
	var box := VBoxContainer.new()
	box.add_theme_constant_override("separation", 4)
	box.alignment = BoxContainer.ALIGNMENT_CENTER
	center.add_child(box)
	for it in items:
		box.add_child(it)
	var first: Button = null
	for b in buttons:
		var btn := Button.new()
		btn.text = b[0]
		btn.custom_minimum_size = Vector2(120, 16)
		btn.size_flags_horizontal = Control.SIZE_SHRINK_CENTER
		btn.pressed.connect(func():
			Sfx.play("select")
			b[1].call())
		btn.focus_entered.connect(func(): Sfx.play("text"))
		box.add_child(btn)
		if first == null:
			first = btn
	if first:
		first.call_deferred("grab_focus")
	return root

static func hero_image(scale: int) -> TextureRect:
	var tr := TextureRect.new()
	tr.texture = Art.player_frames["down"][0]
	tr.expand_mode = TextureRect.EXPAND_IGNORE_SIZE
	tr.stretch_mode = TextureRect.STRETCH_KEEP_ASPECT_CENTERED
	tr.custom_minimum_size = Vector2(16 * scale, 16 * scale)
	tr.texture_filter = CanvasItem.TEXTURE_FILTER_NEAREST
	return tr

static func spacer(hgt: int) -> Control:
	var c := Control.new()
	c.custom_minimum_size = Vector2(0, hgt)
	return c
