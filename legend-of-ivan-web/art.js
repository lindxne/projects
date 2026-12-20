import { bounds, clearing, containsPond, houses, points, ponds, roadDistance, roads, spawn, woods } from './village.js'

function random(seed) {
  return () => {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0
    return seed / 4294967296
  }
}

const palettes = [
  [0x793c37, 0xa94f3d, 0xc86d4d, 0xe1895b],
  [0x324f66, 0x466c7d, 0x608a92, 0x87a7a6],
  [0x624935, 0x93613e, 0xbb875a, 0xd9a673]
]

function rect(g, color, x, y, w, h, alpha = 1) {
  g.fillStyle(color, alpha).fillRect(x, y, w, h)
}

function ellipse(g, color, x, y, w, h, alpha = 1) {
  g.fillStyle(color, alpha).fillEllipse(x, y, w, h, 32)
}

function stroke(g, { points }, width, color) {
  g.lineStyle(width, color).beginPath()
  g.moveTo(...points[0])
  for (const p of points.slice(1)) g.lineTo(...p)
  g.strokePath()
  g.fillStyle(color)
  for (const p of points) g.fillCircle(...p, width / 2)
}

function drawHouse(g, seed, x, y, type, council) {
  const rng = random(seed)
  const w = council ? 54 : 30 + 4 * (seed % 4), h = council ? 42 : 29 + 3 * (seed % 4)
  const [edge, side, front, highlight] = palettes[type]
  const left = x - w / 2, right = x + w / 2, top = y - h
  ellipse(g, 0x203a27, x + 5, y - 1, w + 16, 13, .46)
  rect(g, 0x423c31, left, y - 19, w, 19)
  rect(g, 0xc2a67c, left + 2, y - 18, w - 4, 16)
  rect(g, 0xa58861, left + 2, y - 14, w - 4, 2)
  rect(g, 0x776147, left + 1, y - 3, w - 2, 3)
  for (const dx of [-w / 3, w / 3]) {
    rect(g, 0x52473d, x + dx - 4, y - 12, 8, 7)
    rect(g, 0xf0cc83, x + dx - 3, y - 11, 6, 5)
    rect(g, 0x795841, x + dx, y - 11, 1, 5)
  }
  rect(g, 0x544338, x - 4, y - 12, 8, 12)
  rect(g, 0x77523b, x - 3, y - 10, 6, 9)
  rect(g, 0xdbac67, x + 1, y - 6, 1, 1)
  rect(g, 0x383b32, left - 3, top, w + 6, h - 14)
  rect(g, side, left - 2, top + 2, w + 4, 7)
  rect(g, front, left - 2, top + 9, w + 4, h - 24)
  rect(g, highlight, left, top + 8, w, 2)
  rect(g, edge, left - 2, y - 17, w + 4, 3)
  for (let ry = top + 4; ry < y - 18; ry += 4) {
    rect(g, edge, left, ry + 2, w, 1, .5)
    for (let rx = left + 2 + (ry % 3); rx < right - 2; rx += 5 + Math.floor(rng() * 5)) {
      rect(g, edge, rx, ry, 1, 2, .7)
      if (rng() < .46) rect(g, highlight, rx + 1, ry, 3, 1, .47)
    }
  }
  if (seed % 2 === 0 || council) {
    rect(g, 0x554638, right - 11, top - 4, 7, 12)
    rect(g, 0xb88b68, right - 11, top - 5, 8, 2)
    rect(g, 0x93664e, right - 10, top - 2, 4, 8)
  }
  if (council) {
    rect(g, 0x44392f, x - 10, top + 12, 20, 7)
    rect(g, 0xe7be7a, x - 8, top + 14, 16, 3)
  }
  return { x: left - 1, y: y - h + 5, w: w + 2, h: h - 6 }
}

export function makeVillage(scene) {
  const rng = random(402)
  const { width, height } = bounds
  const solids = []
  const dapple = scene.add.graphics().setDepth(-10)
  rect(dapple, 0x648249, 0, 0, width, height)
  for (let i = 0; i < 240; i++) {
    ellipse(dapple, [0x7e9351, 0x476d46, 0x91a158][i % 3], rng() * width, rng() * height, 22 + rng() * 110, 12 + rng() * 50, .28)
  }
  for (const { x, y, rx, ry } of woods) ellipse(dapple, 0x3b6041, x, y, rx * 2, ry * 2, .52)
  ellipse(dapple, 0x9b9960, clearing.x, clearing.y, 108, 63, .48)

  for (const [x, y, w, h] of [[92,198,82,34],[286,202,70,36],[360,465,64,31],[720,184,60,18],[744,468,35,63],[893,515,82,39]]) {
    rect(dapple, 0x677146, x, y, w, h)
    rect(dapple, 0x8f8357, x + 2, y + 2, w - 4, h - 4)
    for (let dy = 5; dy < h - 4; dy += 6) {
      rect(dapple, 0x806c46, x + 3, y + dy, w - 6, 2)
      for (let dx = 4; dx < w - 4; dx += 5) rect(dapple, rng() < .56 ? 0xaaa659 : 0x536b3d, x + dx, y + dy - 1, 2, 2)
    }
  }

  for (const road of roads) stroke(dapple, road, road.width + 7, 0x81834c)
  for (const road of roads) stroke(dapple, road, road.width + 2, 0xab9463)
  for (const road of roads) stroke(dapple, road, road.width, 0xc4aa75)

  for (const { x, y, rx, ry } of ponds) {
    ellipse(dapple, 0x59724a, x, y, rx * 2 + 19, ry * 2 + 15)
    ellipse(dapple, 0xaf9e62, x, y, rx * 2 + 9, ry * 2 + 6)
    ellipse(dapple, 0x4b877d, x, y, rx * 2, ry * 2)
    ellipse(dapple, 0x386f71, x + 1, y - 2, rx * 1.7, ry * 1.63)
    ellipse(dapple, 0x528d83, x, y + ry * .38, rx * 1.55, ry * .78)
    for (let i = 0; i < 36; i++) {
      const px = Math.round(x + (rng() - .5) * rx * 1.8), py = Math.round(y + (rng() - .5) * ry * 1.8)
      if (containsPond(px, py, { x, y, rx, ry }, -3)) rect(dapple, i % 2 ? 0x87a99a : 0x64a29a, px, py, 2 + rng() * 7, 1, .55)
    }
  }

  for (let i = 0; i < 6800; i++) {
    const x = Math.floor(rng() * width), y = Math.floor(rng() * height)
    if (ponds.some(pond => containsPond(x, y, pond, 4))) continue
    const roadside = roads.some(road => roadDistance(x, y, road) < road.width / 2)
    const color = roadside ? [0xdebf86, 0xad986a, 0xcab37c] : [0x8d9e57, 0x3f6741, 0x729252]
    rect(dapple, color[i % 3], x, y, 1 + Math.floor(rng() * 3), 1, .56)
  }
  for (let i = 0; i < 1050; i++) {
    const x = Math.floor(rng() * width), y = Math.floor(rng() * height)
    if (ponds.some(pond => containsPond(x, y, pond, 2)) || roads.some(road => roadDistance(x, y, road) < road.width / 2 + 2)) continue
    rect(dapple, 0x486a40, x, y, 1, 3)
    rect(dapple, 0x8fa05e, x - 2, y + 1, 2, 1)
    if (i % 6 === 0) rect(dapple, i % 2 ? 0xe1cd88 : 0xce9774, x, y - 1, 2, 2)
  }

  houses.forEach(([x, y, type], i) => {
    const g = scene.add.graphics().setDepth(y)
    solids.push(drawHouse(g, i, x, y, type, x === 478))
  })

  const occupied = (x, y) => Math.hypot(x - spawn.x, y - spawn.y) < 25
    || Math.hypot(x - clearing.x, y - clearing.y) < clearing.radius
    || roads.some(road => roadDistance(x, y, road) < road.width / 2 + 12)
    || ponds.some(pond => containsPond(x, y, pond, 10))
    || points.some(p => Math.hypot(x - p.x, y - p.y) < 14)
    || solids.some(s => x > s.x - 12 && x < s.x + s.w + 12 && y > s.y - 10 && y < s.y + s.h + 10)

  for (let i = 0; i < 890; i++) {
    const x = Math.floor(rng() * width), y = Math.floor(rng() * height)
    const forest = woods.some(w => containsPond(x, y, w))
    if ((!forest && rng() > .21) || occupied(x, y)) continue
    ellipse(dapple, 0x274328, x + 3, y - 1, forest ? 31 : 25, 9, .48)
    const tree = scene.add.image(x, y + 2, 'tiles', forest && rng() < .53 ? 'canopy' : 'tree')
    tree.setOrigin(.5, 1).setDepth(y).setTint([0xacc5ac, 0xd3d685, 0xb4c493, 0x9cc3ad][i % 4])
    solids.push({ x: x - 7, y: y - 10, w: 14, h: 11 })
  }

  const grass = []
  for (let i = 0; i < 180; i++) {
    const x = Math.floor(rng() * width), y = Math.floor(rng() * height)
    if (occupied(x, y)) continue
    const sprite = scene.add.image(x, y, 'grass').setOrigin(.5, .75).setDepth(y - 3)
    sprite.setScale(.63).setTint(0xb9c691)
    grass.push(sprite)
  }

  const motes = Array.from({ length: 55 }, (_, i) => ({
    x: rng() * width, y: rng() * height, phase: rng() * Math.PI * 2,
    sprite: scene.add.rectangle(0, 0, i % 4 === 0 ? 2 : 1, 1, 0xffe3a2).setDepth(height + 3)
  }))
  return { solids, grass, motes }
}
