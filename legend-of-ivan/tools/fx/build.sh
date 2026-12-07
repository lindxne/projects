#!/usr/bin/env bash
# Renders the effect sprite sheets in fx/ from pixelfx (https://github.com/patch-gg/pixelfx, MIT).
# Usage: PIXELFX=/path/to/pixelfx tools/fx/build.sh
set -euo pipefail
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
PIXELFX="${PIXELFX:?set PIXELFX to a pixelfx checkout}"
TMP="$(mktemp -d)"
render() { # name id fps opts
  (cd "$PIXELFX" && node tools/render.mjs "$2" --sheet --no-actor --bg none --fps "$3" --opts "$4" --out "$TMP/$1" >/dev/null)
  local base; base="$(basename "$2")"
  cp "$TMP/$1/$2/$base.png" "$ROOT/fx/$1.png"
  cp "$TMP/$1/$2/$base.json" "$ROOT/fx/$1.json"
}
render hit_spark impacts/hit-spark 30 '{"height": 9}'
render hurt_spark impacts/hit-spark 30 '{"height": 9, "palette": ["#14040a","#6a101c","#a01824","#d42a30","#ff5a50","#ff9a8a","#ffffff"]}'
render poof spawn/poof 20 '{}'
render boss_boom explosions/plasma-explosion 30 '{"palette": ["#1c0c28","#4c2070","#8040b4","#b47ce0","#e0c0ff","#fff0ff","#ffffff"]}'
render coin_burst pickups/collect-burst 30 '{"palette": ["#3e300c","#7a5c14","#b8901e","#e8c23a","#fff09a","#fffbe0","#fffbe0","#ffffff"]}'
render heart_burst pickups/collect-burst 30 '{"palette": ["#40101a","#7c1c22","#b8302a","#e85a3c","#ff9a72","#ffd8c4","#ffe8e0","#ffffff"]}'
render butterfly critters/butterfly 15 '{"palette": ["#2a1408","#5a2c0c","#a8501a","#e88a24","#ffc040","#ffe89a","#ffffff"]}'
render bird critters/bird 15 '{}'
for n in butterfly bird; do python3 "$ROOT/tools/fx/half.py" "$ROOT/fx/$n"; done
rm -rf "$TMP"
