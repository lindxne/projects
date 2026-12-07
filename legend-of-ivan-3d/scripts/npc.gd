class_name Npc
extends Node3D
## Житель Хатежино. Стоит на месте, поворачивается к Ивану, говорит по E.

var world: World
var info := {}
var is_oldman := false
var rig: Node3D
var label: Label3D
var _talks := 0


func setup(w: World, d: Dictionary, oldman: bool) -> void:
	world = w
	info = d
	is_oldman = oldman
	position = Vector3(d.x, 0, d.z)


func _ready() -> void:
	rig = Chars.oldman() if is_oldman else Chars.villager(int(info.get("look", 0)), info.get("name", ""))
	add_child(rig)
	add_child(Chars.blob_shadow(0.55))
	world.npcs.append(self)
	world.level.set_solid(int(position.x), int(position.z), true)
	label = Label3D.new()
	label.text = display_name()
	label.billboard = BaseMaterial3D.BILLBOARD_ENABLED
	label.font_size = 56
	label.outline_size = 14
	label.pixel_size = 0.006
	label.position.y = 2.15
	label.no_depth_test = true
	label.visible = false
	add_child(label)


func _exit_tree() -> void:
	world.npcs.erase(self)


func display_name() -> String:
	return "Старик" if is_oldman else info.get("name", "Житель")


func _process(dt: float) -> void:
	var p: Player = world.player
	if p == null:
		return
	var to := p.position - position
	var near := to.length() < 6.0
	label.visible = near
	if near:
		rig.rotation.y = lerp_angle(rig.rotation.y, atan2(to.x, to.z), 1.0 - exp(-dt * 6.0))
	var tm := Time.get_ticks_msec() * 0.003 + position.x
	rig.position.y = absf(sin(tm)) * 0.03
	rig.get_node("arm_l").rotation.z = 0.12 + 0.05 * sin(tm)
	rig.get_node("arm_r").rotation.z = -0.12 - 0.05 * sin(tm)
	if is_oldman and not Game.has_mic:
		rig.get_node("arm_r").rotation.x = -1.2 + 0.2 * sin(tm * 3.0)


func talk() -> void:
	if is_oldman:
		if not Game.has_mic:
			Game.ui.dialog(display_name(), info.lines, _give_mic)
		else:
			Game.ui.dialog(display_name(), info.after)
		return
	# реплики по очереди: сначала первая, потом вторая
	var lines: Array = info.lines
	Game.ui.dialog(display_name(), [lines[_talks % lines.size()]])
	_talks += 1


func _give_mic() -> void:
	Game.has_mic = true
	Game.changed.emit()
	Sfx.play("item")
	world.player.hold_up_item()
	Game.message.emit("Получен микрофон!")
	Game.save_game()
