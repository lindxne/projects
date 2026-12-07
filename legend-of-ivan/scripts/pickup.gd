class_name Pickup
extends Node2D

var world: World
var kind := "coin"
var temporary := false
var life := 10.0
var save_id := ""
var t := 0.0
var sprite: Sprite2D

func _ready() -> void:
	sprite = Sprite2D.new()
	match kind:
		"coin": sprite.texture = Art.coin_tex
		"heart": sprite.texture = Art.heart_full
		"key": sprite.texture = Art.key_tex
		"container": sprite.texture = Art.container_tex
	sprite.position = Vector2(0, -4)
	add_child(sprite)
	t = randf() * 3.0

func _process(delta: float) -> void:
	t += delta
	sprite.position.y = -4.0 + sin(t * 4.0) * 1.5
	if temporary:
		life -= delta
		if life < 3.0:
			sprite.visible = int(life * 10.0) % 2 == 0
		if life <= 0.0:
			world.pickups.erase(self)
			queue_free()
			return
	var pl: Player = world.player
	if pl and not pl.dead and Rect2(position - Vector2(6, 10), Vector2(12, 12)).intersects(pl.hurt_rect()):
		collect()

func collect() -> void:
	match kind:
		"coin":
			Game.coins += 1
			Sfx.play("coin")
		"heart":
			Game.hp = mini(Game.hp + 2, Game.max_hp)
			Sfx.play("heart")
		"key":
			Game.keys += 1
			Sfx.play("item")
			Game.message("Найден КЛЮЧ!")
		"container":
			Game.max_hp += 2
			Game.hp = Game.max_hp
			Sfx.play("item")
			Game.message("Новое сердце! Жизни восстановлены.")
	world.spawn_fx("heart_burst" if kind in ["heart", "container"] else "coin_burst", position + Vector2(0, 8))
	if save_id != "":
		Game.collected[save_id] = true
	world.pickups.erase(self)
	queue_free()
