class_name NPC
extends Entity

var speaker := "Житель"
var lines: Array = []
var is_old_man := false
var texture: Texture2D
var t := 0.0

func _ready() -> void:
	box = Vector2(12, 8)
	add_shadow(12)
	sprite = Sprite2D.new()
	sprite.texture = texture
	sprite.position = Vector2(0, -7)
	add_child(sprite)
	t = randf() * 2.0

func _process(delta: float) -> void:
	t += delta
	sprite.position.y = -7.0 - (1.0 if int(t * 1.5) % 2 == 0 else 0.0)
	var pl: Player = world.player
	if pl:
		sprite.flip_h = pl.position.x < position.x
