class_name Entity
extends Node2D
## Base for everything that moves on the tile grid. position = feet center.

var world: World
var box := Vector2(10, 8)
var hurt_size := Vector2(12, 14)
var knock := Vector2.ZERO
var invuln := 0.0
var sprite: Sprite2D

func add_shadow(width: float) -> void:
	var s := Sprite2D.new()
	s.texture = Art.shadow_tex
	s.scale = Vector2(width / 14.0, 1.0)
	s.position = Vector2(0, 1)
	add_child(s)

func feet_rect(at: Vector2 = position) -> Rect2:
	return Rect2(at - box * 0.5, box)

func hurt_rect() -> Rect2:
	return Rect2(position + Vector2(-hurt_size.x * 0.5, 3.0 - hurt_size.y), hurt_size)

func blocked_at(at: Vector2) -> bool:
	return world.rect_blocked(feet_rect(at), self)

func move_by(m: Vector2) -> Vector2:
	var bx := _move_axis(m.x, 0)
	var by := _move_axis(m.y, 1)
	return Vector2(1.0 if bx else 0.0, 1.0 if by else 0.0)

func _move_axis(amount: float, axis: int) -> bool:
	var remaining := amount
	while absf(remaining) > 0.0001:
		var step := clampf(remaining, -1.0, 1.0)
		var np := position
		np[axis] += step
		if blocked_at(np):
			return true
		position = np
		remaining -= step
	return false

func apply_knock(delta: float, friction: float) -> bool:
	if knock.length() > 5.0:
		move_by(knock * delta)
		knock = knock.move_toward(Vector2.ZERO, friction * delta)
		return true
	knock = Vector2.ZERO
	return false
