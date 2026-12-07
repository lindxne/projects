class_name Projectile
extends Node2D

var world: World
var vel := Vector2.ZERO
var damage := 1
var life := 4.0
var kind := "arrow"
var sprite: Sprite2D

func _ready() -> void:
	sprite = Sprite2D.new()
	sprite.texture = Art.arrow_texture if kind == "arrow" else Art.fireball_texture
	if kind == "arrow":
		sprite.rotation = vel.angle()
	add_child(sprite)

func rect() -> Rect2:
	return Rect2(position - Vector2(3, 3), Vector2(6, 6))

func _process(delta: float) -> void:
	position += vel * delta
	life -= delta
	if kind == "fireball":
		sprite.rotation += delta * 10.0
	if life <= 0.0 or world.rect_solid(Rect2(position + Vector2(-2, 4), Vector2(4, 4)), true):
		destroy()
		return
	var pl: Player = world.player
	if pl and not pl.dead and rect().intersects(pl.hurt_rect()):
		pl.take_damage(damage, position - vel.normalized() * 8.0)
		destroy()

func destroy() -> void:
	world.projectiles.erase(self)
	queue_free()
