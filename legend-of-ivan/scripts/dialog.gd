extends CanvasLayer

var panel: PanelContainer
var name_label: Label
var text_label: Label
var lines: Array = []
var idx := 0
var speaker := ""
var callback := Callable()
var is_open := false
var typed := 0.0

func _ready() -> void:
	layer = 20
	process_mode = Node.PROCESS_MODE_ALWAYS
	panel = PanelContainer.new()
	var sb := StyleBoxFlat.new()
	sb.bg_color = Color(0.04, 0.04, 0.12, 0.93)
	sb.border_color = Color(0.95, 0.95, 0.95)
	sb.set_border_width_all(1)
	sb.set_content_margin_all(5)
	panel.add_theme_stylebox_override("panel", sb)
	panel.position = Vector2(10, 120)
	panel.custom_minimum_size = Vector2(300, 54)
	panel.size = Vector2(300, 54)
	add_child(panel)
	var v := VBoxContainer.new()
	v.add_theme_constant_override("separation", 1)
	panel.add_child(v)
	name_label = Label.new()
	name_label.add_theme_font_size_override("font_size", 7)
	name_label.add_theme_color_override("font_color", Color(1, 0.85, 0.3))
	v.add_child(name_label)
	text_label = Label.new()
	text_label.add_theme_font_size_override("font_size", 8)
	text_label.autowrap_mode = TextServer.AUTOWRAP_WORD_SMART
	text_label.custom_minimum_size = Vector2(288, 32)
	v.add_child(text_label)
	visible = false

func open(sp: String, ls: Array, cb := Callable()) -> void:
	speaker = sp
	lines = ls
	idx = 0
	callback = cb
	is_open = true
	visible = true
	get_tree().paused = true
	_show_line()

func _show_line() -> void:
	name_label.text = speaker
	text_label.text = lines[idx]
	text_label.visible_characters = 0
	typed = 0.0

func _done_typing() -> bool:
	return text_label.visible_characters < 0 or text_label.visible_characters >= text_label.text.length()

func _process(delta: float) -> void:
	if not is_open or _done_typing():
		return
	typed += delta * 45.0
	var n := int(typed)
	if n != text_label.visible_characters:
		text_label.visible_characters = n
		if n % 3 == 0:
			Sfx.play("text")

func _unhandled_input(event: InputEvent) -> void:
	if not is_open:
		return
	if event.is_action_pressed("interact") or event.is_action_pressed("attack") or event.is_action_pressed("ui_accept"):
		get_viewport().set_input_as_handled()
		if not _done_typing():
			text_label.visible_characters = -1
			return
		idx += 1
		if idx >= lines.size():
			close()
		else:
			_show_line()

func close() -> void:
	if not is_open:
		return
	is_open = false
	visible = false
	get_tree().paused = false
	Game.block_input(250)
	var cb := callback
	callback = Callable()
	if cb.is_valid():
		cb.call()
