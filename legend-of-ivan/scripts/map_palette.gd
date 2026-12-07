class_name MapPalette
extends RefCounted
## Map image palette: each pixel of maps/*.png is one 16x16 tile.

enum { GRASS, ROAD, PATH, BUILDING, WATER, TREE, FIELD, SAND, BRIDGE, FENCE, DOOR, FLOWERS, RAIL, ROCK, DFLOOR, DWALL, LOCKED, CAVE, EXIT }

enum { M_SPAWN = 1, M_SLIME, M_GOBLIN, M_ARCHER, M_BOSS, M_HEART, M_COIN, M_KEY, M_NPC, M_OLDMAN }

enum { V_GRASS, V_GRASS2, V_FLOWERS, V_ROAD, V_PATH, V_WALL, V_ROOF, V_WATER, V_WATER_EDGE, V_TREE, V_FIELD, V_SAND, V_BRIDGE, V_FENCE, V_DOOR, V_DFLOOR, V_DWALL, V_DWALL_TOP, V_LOCKED, V_CAVE, V_EXIT, V_RAIL, V_ROCK, V_COUNT }

const MARKER_BASE := 100

const COLORS := {
	0x4CA03C: GRASS,
	0x5A5A5A: ROAD,
	0xC8B48C: PATH,
	0xB43C32: BUILDING,
	0x285AC8: WATER,
	0x145A1E: TREE,
	0xBEAA3C: FIELD,
	0xE6D296: SAND,
	0x8C5A28: BRIDGE,
	0x644628: FENCE,
	0x3C1E0A: DOOR,
	0xE678C8: FLOWERS,
	0x786E64: RAIL,
	0x8C8278: ROCK,
	0x463C50: DFLOOR,
	0x1E1928: DWALL,
	0xC8A000: LOCKED,
	0x000000: CAVE,
	0xFFFF80: EXIT,
	0xFFFFFF: MARKER_BASE + M_SPAWN,
	0xFF0000: MARKER_BASE + M_SLIME,
	0xFF00FF: MARKER_BASE + M_GOBLIN,
	0xFF8000: MARKER_BASE + M_ARCHER,
	0x800080: MARKER_BASE + M_BOSS,
	0xFFA0A0: MARKER_BASE + M_HEART,
	0xFFFF00: MARKER_BASE + M_COIN,
	0x00FFFF: MARKER_BASE + M_KEY,
	0x0000FF: MARKER_BASE + M_NPC,
	0x0080FF: MARKER_BASE + M_OLDMAN,
}

const SOLID := [BUILDING, WATER, TREE, FENCE, DOOR, ROCK, DWALL, LOCKED]

static func lookup(rgb: int) -> int:
	if COLORS.has(rgb):
		return COLORS[rgb]
	var r := (rgb >> 16) & 255
	var g := (rgb >> 8) & 255
	var b := rgb & 255
	var best := GRASS
	var best_d := 1 << 30
	for key in COLORS:
		var k: int = key
		var kind: int = COLORS[key]
		if kind >= MARKER_BASE or kind == CAVE or kind == EXIT or kind == LOCKED:
			continue
		var dr := r - ((k >> 16) & 255)
		var dg := g - ((k >> 8) & 255)
		var db := b - (k & 255)
		var d := dr * dr + dg * dg + db * db
		if d < best_d:
			best_d = d
			best = COLORS[key]
	return best

static func is_solid(kind: int) -> bool:
	return kind in SOLID
