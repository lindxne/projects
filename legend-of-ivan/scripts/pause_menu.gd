extends CanvasLayer

var root: Control

func _ready() -> void:
	layer = 25
	process_mode = Node.PROCESS_MODE_ALWAYS
	visible = false

func toggle() -> void:
	if visible:
		close()
	else:
		open()

func open() -> void:
	if root:
		root.queue_free()
	root = UI.screen(Color(0, 0, 0, 0.6), [UI.label("ПАУЗА", 16, Color(1, 0.85, 0.3)), UI.spacer(4)], [
		["Продолжить", close],
		["Главное меню", func():
			close()
			Game.main.show_title()],
		["Выход", func(): get_tree().quit()],
	])
	add_child(root)
	visible = true
	get_tree().paused = true

func close() -> void:
	visible = false
	if root:
		root.queue_free()
		root = null
	get_tree().paused = false
	Game.block_input(250)
