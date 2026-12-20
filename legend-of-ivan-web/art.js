import { bounds, clearing, containsPond, houses, points, ponds, roadDistance, roads, spawn, woods, yards } from './village.js'

function random(seed) {
  return () => {
    seed = (Math.imul(seed, 1664525) + 1013904223) >>> 0
    return seed / 4294967296
  }
}

const palettes = [
  [0x793c37, 0xa94f3d, 0xc86d4d, 0xe1895b],
  [0x324f66, 0x466c7d, 0x608a92, 0x87a7a6],
  [0x624935, 0x93613e, 0xbb875a, 0xd9a673],
  [0x374d37, 0x597048, 0x77905c, 0xa0ae6e],
  [0x51434c, 0x72576a, 0x946f80, 0xb69297]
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

function polygon(g, color, points) {
  g.fillStyle(color).beginPath().moveTo(...points[0])
  for (const point of points.slice(1)) g.lineTo(...point)
  g.closePath().fillPath()
}

function drawHouse(g, seed, x, y, type, shape) {
  const rng = random(seed)
  const council = shape === 'council', shop = shape === 'shop', shed = shape === 'shed'
  const w = council ? 74 : shop ? 63 : shed ? 25 : 28 + 6 * (seed % 4)
  const h = council ? 55 : shop ? 34 : shed ? 24 : 34 + 5 * (seed % 3)
  const wall = council ? 0xd7cbb0 : shop ? 0xe0c58b : [0xc2a67c,0xb4b38a,0xb99470,0xcdb08c,0xbaaa9d][type]
  const [edge, side, front, highlight] = palettes[type]
  const left = x - w / 2, right = x + w / 2, top = y - h
  ellipse(g, 0x203a27, x + 5, y - 1, w + 16, 13, .46)
  rect(g, 0x423c31, left, y - 19, w, 19)
  rect(g, wall, left + 2, y - 18, w - 4, 16)
  rect(g, 0xa58861, left + 2, y - 14, w - 4, 2)
  rect(g, 0x776147, left + 1, y - 3, w - 2, 3)
  for (const dx of shed ? [] : [-w / 3, w / 3]) {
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
  if (shape === 'gable') {
    const peak = top - 6
    polygon(g, 0x383b32, [[x,peak],[left - 4,y - 15],[right + 4,y - 15]])
    polygon(g, highlight, [[x,peak + 3],[left,y - 17],[x,y - 17]])
    polygon(g, side, [[x,peak + 3],[right,y - 17],[x,y - 17]])
    polygon(g, wall, [[x,top + 10],[x - 13,y - 17],[x + 13,y - 17]])
    rect(g, edge, x - 3, y - 24, 6, 5)
    rect(g, 0xe6c68b, x - 2, y - 23, 4, 3)
  } else if (shape === 'hip' || council) {
    const end = y - 16, inset = Math.floor(w / 4)
    polygon(g, edge, [[left - 2,top + 1],[left + inset,top + 7],[left - 2,end]])
    polygon(g, side, [[right + 2,top + 1],[right - inset,top + 7],[right + 2,end]])
    rect(g, highlight, left + inset, top + 6, w - inset * 2, 2)
  }
  if (seed % 2 === 0 || council) {
    rect(g, 0x554638, right - 11, top - 4, 7, 12)
    rect(g, 0xb88b68, right - 11, top - 5, 8, 2)
    rect(g, 0x93664e, right - 10, top - 2, 4, 8)
  }
  if (council) {
    polygon(g, 0x354f62, [[x,top - 3],[x - 22,top + 20],[x + 22,top + 20]])
    polygon(g, wall, [[x,top + 3],[x - 16,top + 19],[x + 16,top + 19]])
    rect(g, 0x493b39, x - 3, top + 12, 6, 5)
    rect(g, 0x6b6455, x - 13, y - 15, 26, 15)
    rect(g, 0xe2d4ad, x - 12, y - 14, 3, 13)
    rect(g, 0xe2d4ad, x + 9, y - 14, 3, 13)
    rect(g, 0xbdb498, x - 14, y, 28, 3)
  }
  if (shop) {
    rect(g, 0x83493c, left - 1, y - 20, w + 2, 4)
    for (let i = 0; i < 13; i++) rect(g, i % 2 ? 0xd7ac69 : 0xb65d49, left - 1 + i * 5, y - 16, 5, 6 + i % 2)
    rect(g, 0x503f35, x - 12, top + 3, 24, 7)
    rect(g, 0xf0c67a, x - 9, top + 5, 18, 2)
    rect(g, 0x936741, right - 2, y - 5, 9, 6)
    rect(g, 0xb95c48, right, y - 6, 3, 2)
    rect(g, 0xe1a462, right + 3, y - 6, 3, 2)
  }
  return { x: left - 1, y: y - h + 5, w: w + 2, h: h - 6 }
}

function drawYard(scene, ground, x, y, kind, i) {
  if (kind === 'garden') {
    rect(ground, 0x867044, x - 18, y - 10, 36, 20)
    for (let row = -7; row <= 7; row += 7) {
      rect(ground, 0xa58751, x - 17, y + row, 34, 3)
      for (let col = -14; col <= 14; col += 5) {
        rect(ground, 0x53683b, x + col, y + row - 1, 3, 4)
        rect(ground, row === 0 ? 0xad9e55 : 0xd29a63, x + col + 1, y + row, 1, 2)
      }
    }
    return null
  }
  if (kind === 'tree') {
    ellipse(ground, 0x274328, x + 3, y - 1, 25, 9, .48)
    scene.add.image(x, y + 2, 'tiles', 'tree').setOrigin(.5, 1).setDepth(y).setTint(0xb4c493)
    return { x: x - 7, y: y - 10, w: 14, h: 11 }
  }
  const g = scene.add.graphics().setDepth(y)
  if (kind === 'shed') return drawHouse(g, i, x, y, 2, 'shed')
  if (kind === 'fence') {
    rect(g, 0x716548, x - 21, y - 7, 42, 5)
    for (let j = -20; j <= 20; j += 5) {
      rect(g, 0x745339, x + j, y - 9, 4, 11)
      rect(g, 0xd9bd88, x + j, y - 8, 3, 8)
      rect(g, 0xf0d4a0, x + j + 1, y - 9, 1, 2)
    }
    return { x: x - 21, y: y - 5, w: 42, h: 7 }
  }
  if (kind === 'bench') {
    rect(g, 0x4b4733, x - 9, y - 6, 18, 6)
    rect(g, 0xb48653, x - 9, y - 6, 18, 2)
    rect(g, 0xd2a16a, x - 9, y - 2, 18, 2)
    for (const dx of [-7, 6]) rect(g, 0x655137, x + dx, y, 2, 3)
    return { x: x - 9, y: y - 3, w: 18, h: 5 }
  }
  ellipse(g, 0x615b49, x, y - 3, 19, 11)
  ellipse(g, 0xb7aa89, x, y - 7, 19, 10)
  ellipse(g, 0x4c6660, x, y - 7, 13, 6)
  for (const dx of [-8, 7]) rect(g, 0x795c41, x + dx, y - 17, 2, 14)
  polygon(g, 0x9c5f49, [[x,y - 24],[x - 11,y - 15],[x + 11,y - 15]])
  return { x: x - 9, y: y - 8, w: 18, h: 10 }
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

  houses.forEach(([x, y, type, shape], i) => {
    const g = scene.add.graphics().setDepth(y)
    solids.push(drawHouse(g, i, x, y, type, shape))
  })
  yards.forEach(([x, y, kind], i) => {
    const solid = drawYard(scene, dapple, x, y, kind, i)
    if (solid) solids.push(solid)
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
