class_name Ui
extends CanvasLayer
## Весь интерфейс: HUD, диалоги, пауза, заставка, конец игры, победа и титры.

signal start_game(continue_save: bool)
signal retry
signal to_title

const CREDITS := "ЛЕГЕНДА ОБ ИВАНЕ\n\nВ главной роли\nИван\n\nКороль Слизней\nв роли самого себя\n\nЖители\nдеревня Хатежино\n\nКарта\n© участники OpenStreetMap, ODbL\n\nДвижок\nGodot Engine 4.3\n\nСпасибо за игру!"

var mode := "title"      # title / play / dialog / pause / over / win
var world: World
var _root: Control
var _hud: Control
var _hearts: Control
var _coins: Label
var _slots: Control
var _prompt: Label
var _toast: Label
var _toast_t := 0.0
var _boss_bar: ProgressBar
var _boss_box: Control
var _dlg: PanelContainer
var _dlg_name: Label
var _dlg_text: Label
var _dlg_more: Label
var _lines: Array = []
var _line := 0
var _chars := 0.0
var _after: Callable
var _pause: Control
var _title: Control
var _title_items: Array = []
var _sel := 0
var _over: Control
var _win: Control
var _credits: Label
var _fade: ColorRect
var _font: Font


func _ready() -> void:
	layer = 10
	process_mode = Node.PROCESS_MODE_ALWAYS
	Game.ui = self
	_root = Control.new()
	_root.set_anchors_preset(Control.PRESET_FULL_RECT)
	_root.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_root.theme = _make_theme()
	add_child(_root)
	_build_hud()
	_build_dialog()
	_build_pause()
	_build_title()
	_build_over()
	_build_win()
	_fade = ColorRect.new()
	_fade.color = Color(0, 0, 0, 0)
	_fade.set_anchors_preset(Control.PRESET_FULL_RECT)
	_fade.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_root.add_child(_fade)
	Game.changed.connect(_refresh)
	Game.message.connect(toast)
	_refresh()
	set_mode("title")


func _make_theme() -> Theme:
	var th := Theme.new()
	var f := SystemFont.new()
	f.font_names = PackedStringArray(["Nunito", "Trebuchet MS", "Verdana", "DejaVu Sans", "sans-serif"])
	f.font_weight = 800
	_font = f
	th.default_font = f
	th.default_font_size = 22
	return th


func _panel(col := Color(0.13, 0.2, 0.36, 0.93), radius := 20) -> StyleBoxFlat:
	var sb := StyleBoxFlat.new()
	sb.bg_color = col
	sb.set_corner_radius_all(radius)
	sb.set_border_width_all(4)
	sb.border_color = Color(1, 0.97, 0.85)
	sb.set_content_margin_all(18)
	sb.shadow_color = Color(0, 0, 0, 0.35)
	sb.shadow_size = 8
	sb.shadow_offset = Vector2(0, 4)
	return sb


func _label(text: String, size := 22, col := Color.WHITE) -> Label:
	var l := Label.new()
	l.text = text
	l.add_theme_font_size_override("font_size", size)
	l.add_theme_color_override("font_color", col)
	l.add_theme_color_override("font_outline_color", Color(0.1, 0.12, 0.2))
	l.add_theme_constant_override("outline_size", maxi(4, size / 4))
	return l


func _full(c: Control) -> Control:
	c.set_anchors_preset(Control.PRESET_FULL_RECT)
	_root.add_child(c)
	return c


# ---------- HUD ----------

func _build_hud() -> void:
	_hud = _full(Control.new())
	_hud.mouse_filter = Control.MOUSE_FILTER_IGNORE
	_hearts = Control.new()
	_hearts.position = Vector2(26, 22)
	_hearts.draw.connect(_draw_hearts)
	_hud.add_child(_hearts)
	_coins = _label("0", 28, Color(1, 0.93, 0.5))
	_coins.position = Vector2(70, 66)
	_hud.add_child(_coins)
	var coin := Control.new()
	coin.position = Vector2(44, 86)
	coin.draw.connect(func():
		coin.draw_circle(Vector2.ZERO, 16, Color(0.2, 0.15, 0.05))
		coin.draw_circle(Vector2.ZERO, 13, Color(1, 0.8, 0.2))
		coin.draw_circle(Vector2(-2, -2), 8, Color(1, 0.92, 0.5)))
	_hud.add_child(coin)
	_slots = Control.new()
	_slots.set_anchors_preset(Control.PRESET_TOP_RIGHT)
	_slots.position = Vector2(-210, 24)
	_slots.draw.connect(_draw_slots)
	_hud.add_child(_slots)
	_prompt = _label("", 22)
	_prompt.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	_prompt.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_prompt.position = Vector2(-200, -70)
	_prompt.size = Vector2(400, 30)
	_hud.add_child(_prompt)
	_toast = _label("", 30, Color(1, 0.97, 0.7))
	_toast.set_anchors_preset(Control.PRESET_CENTER_TOP)
	_toast.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_toast.position = Vector2(-400, 120)
	_toast.size = Vector2(800, 40)
	_hud.add_child(_toast)
	_boss_box = Control.new()
	_boss_box.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	_boss_box.position = Vector2(-260, -64)
	_hud.add_child(_boss_box)
	var bl := _label("Король Слизней", 22)
	bl.position = Vector2(0, -32)
	bl.size = Vector2(520, 28)
	bl.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_boss_box.add_child(bl)
	_boss_bar = ProgressBar.new()
	_boss_bar.size = Vector2(520, 22)
	_boss_bar.show_percentage = false
	_boss_bar.max_value = Boss.MAX_HP
	var bg := _panel(Color(0.1, 0.1, 0.15, 0.85), 11)
	bg.set_content_margin_all(0)
	bg.set_border_width_all(3)
	var fg := StyleBoxFlat.new()
	fg.bg_color = Color(0.4, 0.85, 0.4)
	fg.set_corner_radius_all(8)
	fg.set_border_width_all(3)
	fg.border_color = Color(0, 0, 0, 0)
	_boss_bar.add_theme_stylebox_override("background", bg)
	_boss_bar.add_theme_stylebox_override("fill", fg)
	_boss_box.add_child(_boss_bar)


func _heart_shape(c: Vector2, s: float) -> PackedVector2Array:
	var pts := PackedVector2Array()
	for i in 24:
		var a := TAU * i / 24.0
		var x := 16.0 * pow(sin(a), 3)
		var y := -(13.0 * cos(a) - 5.0 * cos(2 * a) - 2.0 * cos(3 * a) - cos(4 * a))
		pts.append(c + Vector2(x, y) * s / 16.0)
	return pts


func _draw_hearts() -> void:
	for i in Game.max_hearts / 2:
		var c := Vector2(18 + i * 42, 18)
		_hearts.draw_colored_polygon(_heart_shape(c + Vector2(0, 2), 20), Color(0.12, 0.08, 0.12))
		_hearts.draw_colored_polygon(_heart_shape(c, 15.5), Color(0.33, 0.2, 0.25))
		var fill := clampi(Game.hearts - i * 2, 0, 2)
		if fill == 2:
			_hearts.draw_colored_polygon(_heart_shape(c, 15.5), Color(1, 0.22, 0.3))
		elif fill == 1:
			var half := PackedVector2Array()
			for p in _heart_shape(c, 15.5):
				half.append(Vector2(minf(p.x, c.x), p.y))
			_hearts.draw_colored_polygon(half, Color(1, 0.22, 0.3))
		if fill > 0:
			_hearts.draw_circle(c + Vector2(-6, -6), 3.5, Color(1, 0.75, 0.78))


func _draw_slots() -> void:
	var names := ["J", "K", "E"]
	for i in 3:
		var c := Vector2(32 + i * 64, 34)
		_slots.draw_circle(c + Vector2(0, 3), 31, Color(0, 0, 0, 0.3))
		_slots.draw_circle(c, 30, Color(1, 0.97, 0.85))
		_slots.draw_circle(c, 26, Color(0.16, 0.25, 0.45))
		if Game.has_mic and i == 0:
			# микрофон
			_slots.draw_line(c + Vector2(-9, 13), c + Vector2(3, -3), Color(0.25, 0.25, 0.3), 7, true)
			_slots.draw_circle(c + Vector2(6, -7), 9, Color(0.82, 0.84, 0.9))
			_slots.draw_circle(c + Vector2(4, -9), 3, Color.WHITE)
		elif Game.has_mic and i == 1:
			# щит-крышка
			_slots.draw_circle(c, 14, Color(0.6, 0.63, 0.7))
			_slots.draw_circle(c, 10, Color(0.75, 0.78, 0.84))
			_slots.draw_circle(c, 3, Color(0.35, 0.36, 0.4))
		elif i == 2:
			_slots.draw_circle(c + Vector2(0, -4), 6, Color(1, 0.85, 0.7))
			_slots.draw_rect(Rect2(c + Vector2(-7, 2), Vector2(14, 11)), Color(1, 0.85, 0.7))
		_slots.draw_string(_font, c + Vector2(-6, 50), names[i], HORIZONTAL_ALIGNMENT_LEFT, -1, 18, Color.WHITE)


func _refresh() -> void:
	_hearts.queue_redraw()
	_slots.queue_redraw()
	_coins.text = str(Game.coins)


func toast(text: String) -> void:
	_toast.text = text
	_toast_t = 2.6


# ---------- диалог ----------

func _build_dialog() -> void:
	_dlg = PanelContainer.new()
	_dlg.add_theme_stylebox_override("panel", _panel())
	_dlg.set_anchors_preset(Control.PRESET_BOTTOM_WIDE)
	_dlg.offset_left = 150
	_dlg.offset_right = -150
	_dlg.offset_top = -190
	_dlg.offset_bottom = -28
	_root.add_child(_dlg)
	var v := VBoxContainer.new()
	_dlg.add_child(v)
	_dlg_name = _label("", 24, Color(1, 0.86, 0.4))
	v.add_child(_dlg_name)
	_dlg_text = _label("", 26)
	_dlg_text.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	_dlg_text.size_flags_vertical = Control.SIZE_EXPAND_FILL
	v.add_child(_dlg_text)
	_dlg_more = _label("▼", 20, Color(1, 0.86, 0.4))
	_dlg_more.horizontal_alignment = HORIZONTAL_ALIGNMENT_RIGHT
	v.add_child(_dlg_more)


func dialog(who: String, lines: Array, after := Callable()) -> void:
	_lines = lines
	_line = 0
	_chars = 0.0
	_after = after
	_dlg_name.text = who
	_dlg_text.text = str(lines[0])
	_dlg_text.visible_characters = 0
	set_mode("dialog")


func _dialog_next() -> void:
	var total := _dlg_text.text.length()
	if _dlg_text.visible_characters < total:
		_chars = total
		_dlg_text.visible_characters = total
		return
	_line += 1
	if _line >= _lines.size():
		set_mode("play")
		if _after.is_valid():
			_after.call()
		return
	_chars = 0.0
	_dlg_text.text = str(_lines[_line])
	_dlg_text.visible_characters = 0
	Sfx.play("select")


# ---------- пауза ----------

func _slider(parent: Control, text: String, value: float, cb: Callable) -> HSlider:
	var h := HBoxContainer.new()
	h.add_theme_constant_override("separation", 16)
	var l := _label(text, 24)
	l.custom_minimum_size.x = 130
	h.add_child(l)
	var s := HSlider.new()
	s.min_value = 0.0
	s.max_value = 1.0
	s.step = 0.05
	s.value = value
	s.custom_minimum_size = Vector2(280, 32)
	s.value_changed.connect(cb)
	h.add_child(s)
	parent.add_child(h)
	return s


func _button(parent: Control, text: String, cb: Callable) -> Button:
	var b := Button.new()
	b.text = text
	b.add_theme_font_size_override("font_size", 24)
	b.add_theme_stylebox_override("normal", _panel(Color(0.2, 0.32, 0.55), 14))
	b.add_theme_stylebox_override("hover", _panel(Color(0.3, 0.45, 0.7), 14))
	b.add_theme_stylebox_override("focus", _panel(Color(0.95, 0.6, 0.2), 14))
	b.add_theme_stylebox_override("pressed", _panel(Color(0.95, 0.6, 0.2), 14))
	b.pressed.connect(cb)
	parent.add_child(b)
	return b


func _build_pause() -> void:
	_pause = _full(ColorRect.new())
	_pause.color = Color(0.05, 0.08, 0.15, 0.55)
	var cc := CenterContainer.new()
	cc.set_anchors_preset(Control.PRESET_FULL_RECT)
	_pause.add_child(cc)
	var p := PanelContainer.new()
	p.add_theme_stylebox_override("panel", _panel())
	cc.add_child(p)
	var v := VBoxContainer.new()
	v.add_theme_constant_override("separation", 16)
	p.add_child(v)
	var t := _label("Пауза", 40, Color(1, 0.86, 0.4))
	t.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	v.add_child(t)
	var first := _slider(v, "Музыка", Game.music_volume, func(x):
		Game.music_volume = x
		Sfx.apply_volume())
	first.name = "music"
	_slider(v, "Звуки", Game.sfx_volume, func(x):
		Game.sfx_volume = x
		Sfx.apply_volume()
		Sfx.play("coin"))
	var help := _label("WASD / стрелки — ходить\nJ / Пробел — удар микрофоном (держать — круговой)\nK — щит, K в движении — перекат\nE — говорить, поднять, бросить\nF11 — полный экран", 18, Color(0.85, 0.9, 1))
	v.add_child(help)
	_button(v, "Продолжить", func(): set_mode("play")).name = "resume"
	_button(v, "Сохранить и выйти в меню", func():
		Game.save_game()
		to_title.emit())


# ---------- заставка ----------

func _build_title() -> void:
	_title = _full(Control.new())
	var shade := ColorRect.new()
	shade.color = Color(0.05, 0.1, 0.2, 0.25)
	shade.set_anchors_preset(Control.PRESET_FULL_RECT)
	_title.add_child(shade)
	var v := VBoxContainer.new()
	v.set_anchors_preset(Control.PRESET_FULL_RECT)
	v.alignment = BoxContainer.ALIGNMENT_CENTER
	v.add_theme_constant_override("separation", 8)
	_title.add_child(v)
	var small := _label("ЛЕГЕНДА ОБ", 44, Color(1, 0.97, 0.85))
	small.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	v.add_child(small)
	var big := _label("ИВАНЕ", 130, Color(1, 0.8, 0.22))
	big.add_theme_color_override("font_outline_color", Color(0.45, 0.16, 0.08))
	big.add_theme_constant_override("outline_size", 26)
	big.add_theme_color_override("font_shadow_color", Color(0.2, 0.08, 0.05, 0.8))
	big.add_theme_constant_override("shadow_offset_y", 10)
	big.add_theme_constant_override("shadow_outline_size", 26)
	big.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	v.add_child(big)
	var sub := _label("деревня Хатежино", 26, Color(0.9, 1, 0.85))
	sub.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	v.add_child(sub)
	var gap := Control.new()
	gap.custom_minimum_size.y = 50
	v.add_child(gap)
	for text in ["Продолжить", "Новая игра", "Выход"]:
		var l := _label(text, 34)
		l.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
		v.add_child(l)
		_title_items.append(l)
	var hint := _label("W/S — выбор, Enter — начать", 18, Color(0.85, 0.9, 1))
	hint.set_anchors_preset(Control.PRESET_CENTER_BOTTOM)
	hint.position = Vector2(-200, -40)
	hint.size = Vector2(400, 24)
	hint.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_title.add_child(hint)


func _title_refresh() -> void:
	_title_items[0].visible = Game.has_save()
	if not _title_items[0].visible and _sel == 0:
		_sel = 1
	for i in _title_items.size():
		var on: bool = i == _sel
		var l: Label = _title_items[i]
		l.text = ("▶ " if on else "") + ["Продолжить", "Новая игра", "Выход"][i] + (" ◀" if on else "")
		l.add_theme_color_override("font_color", Color(1, 0.86, 0.4) if on else Color.WHITE)


func _title_move(d: int) -> void:
	var n := _title_items.size()
	for i in n:
		_sel = (_sel + d + n) % n
		if _title_items[_sel].visible:
			break
	Sfx.play("text")
	_title_refresh()


func _title_pick() -> void:
	Sfx.play("select")
	match _sel:
		0:
			start_game.emit(true)
		1:
			start_game.emit(false)
		2:
			get_tree().quit()


# ---------- конец игры и победа ----------

func _build_over() -> void:
	_over = _full(ColorRect.new())
	_over.color = Color(0.25, 0.02, 0.05, 0.6)
	var v := VBoxContainer.new()
	v.set_anchors_preset(Control.PRESET_FULL_RECT)
	v.alignment = BoxContainer.ALIGNMENT_CENTER
	v.add_theme_constant_override("separation", 20)
	_over.add_child(v)
	var t := _label("Иван устал…", 80, Color(1, 0.5, 0.5))
	t.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	v.add_child(t)
	var h := _label("Enter — попробовать ещё раз", 28)
	h.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	v.add_child(h)


func _build_win() -> void:
	_win = _full(ColorRect.new())
	_win.color = Color(0.06, 0.1, 0.22, 0.82)
	_win.clip_contents = true
	var t := _label("ПОБЕДА!", 96, Color(1, 0.8, 0.22))
	t.name = "t"
	t.set_anchors_preset(Control.PRESET_TOP_WIDE)
	t.position.y = 40
	t.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_win.add_child(t)
	var s := _label("Король Слизней повержен. Хатежино спасено!", 28)
	s.set_anchors_preset(Control.PRESET_TOP_WIDE)
	s.position.y = 170
	s.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_win.add_child(s)
	var clip := Control.new()
	clip.clip_contents = true
	clip.set_anchors_preset(Control.PRESET_FULL_RECT)
	clip.offset_top = 230
	clip.offset_bottom = -60
	_win.add_child(clip)
	_credits = _label(CREDITS, 28)
	_credits.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_credits.set_anchors_preset(Control.PRESET_TOP_WIDE)
	clip.add_child(_credits)
	var h := _label("Enter — в меню", 20, Color(0.85, 0.9, 1))
	h.set_anchors_preset(Control.PRESET_BOTTOM_WIDE)
	h.position.y = -40
	h.horizontal_alignment = HORIZONTAL_ALIGNMENT_CENTER
	_win.add_child(h)


func show_win() -> void:
	_credits.position.y = 420
	_credits.text = CREDITS.replace("Спасибо за игру!", "Монет собрано: %d\n\nСпасибо за игру!" % Game.coins)
	set_mode("win")
	Sfx.play("victory")
	Sfx.play_music("title")


# ---------- общее ----------

func set_mode(m: String) -> void:
	mode = m
	_hud.visible = m in ["play", "dialog", "pause"]
	_dlg.visible = m == "dialog"
	_pause.visible = m == "pause"
	_title.visible = m == "title"
	_over.visible = m == "over"
	_win.visible = m == "win"
	get_tree().paused = m != "play"
	if m == "play":
		Game.ui_closed_frame = Engine.get_process_frames()
	if m == "pause":
		_pause.find_child("resume", true, false).grab_focus()
	if m == "title":
		_sel = 0
		_title_refresh()
	if m == "play" and get_viewport().gui_get_focus_owner():
		get_viewport().gui_get_focus_owner().release_focus()


func fade(to: float, dur := 0.4) -> void:
	var tw := create_tween()
	tw.tween_property(_fade, "color:a", to, dur)
	await tw.finished


func _process(dt: float) -> void:
	_toast_t -= dt
	_toast.modulate.a = clampf(_toast_t * 2.0, 0.0, 1.0)
	var b: Node3D = world.boss if world else null
	_boss_box.visible = b != null and is_instance_valid(b) and b.active()
	if _boss_box.visible:
		_boss_bar.value = lerpf(_boss_bar.value, b.hp, 1.0 - exp(-dt * 10.0))
	_prompt.text = world.player.prompt if mode == "play" and world and world.player else ""
	match mode:
		"dialog":
			var total := _dlg_text.text.length()
			var before := int(_chars)
			_chars = minf(total, _chars + dt * 42.0)
			_dlg_text.visible_characters = int(_chars)
			if int(_chars) != before and int(_chars) % 2 == 0:
				Sfx.play("text")
			_dlg_more.modulate.a = (0.5 + 0.5 * sin(Time.get_ticks_msec() * 0.008)) if int(_chars) >= total else 0.0
		"win":
			_credits.position.y -= dt * 34.0
			if _credits.position.y < -_credits.size.y:
				_credits.position.y = 420


func _unhandled_input(ev: InputEvent) -> void:
	var ok := ev.is_action_pressed("interact") or ev.is_action_pressed("attack")
	match mode:
		"play":
			if ev.is_action_pressed("pause"):
				set_mode("pause")
				get_viewport().set_input_as_handled()
		"pause":
			if ev.is_action_pressed("pause"):
				Game.save_settings()
				set_mode("play")
				get_viewport().set_input_as_handled()
		"dialog":
			if ok:
				_dialog_next()
				get_viewport().set_input_as_handled()
		"title":
			if ev.is_action_pressed("move_up"):
				_title_move(-1)
			elif ev.is_action_pressed("move_down"):
				_title_move(1)
			elif ok:
				_title_pick()
		"over":
			if ok:
				retry.emit()
		"win":
			if ok:
				to_title.emit()
