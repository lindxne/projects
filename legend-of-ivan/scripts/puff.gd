extends Sprite2D

var t := 0.0

func _ready() -> void:
	texture = Art.puff_frames[0]

func _process(delta: float) -> void:
	t += delta
	var f := int(t * 14.0)
	if f >= Art.puff_frames.size():
		queue_free()
		return
	texture = Art.puff_frames[f]
