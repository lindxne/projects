export const bounds = { width: 1008, height: 660 }
export const spawn = { x: 520, y: 325 }

export const roads = [
  { width: 28, points: [[-20,604],[100,553],[217,486],[309,429],[433,367],[535,313],[620,241],[686,176],[744,116]] },
  { width: 28, points: [[-22,71],[191,78],[353,86],[518,99],[648,107],[744,116],[1028,146]] },
  { width: 16, points: [[-20,290],[111,286],[231,275],[325,290],[421,317],[535,313]] },
  { width: 15, points: [[518,99],[502,151],[497,206],[522,251],[593,266]] },
  { width: 17, points: [[821,192],[737,264],[651,341],[553,431],[470,567],[464,680]] },
  { width: 14, points: [[717,341],[671,393],[637,450],[581,532],[527,580],[495,679]] },
  { width: 13, points: [[209,490],[186,521],[149,563],[142,600],[102,621]] },
  { width: 12, points: [[636,229],[675,233],[703,217],[739,198]] },
  { width: 11, points: [[745,262],[801,274],[863,273]] }
]

export const ponds = [
  { x: 800, y: 335, rx: 42, ry: 24 }, { x: 866, y: 304, rx: 32, ry: 17 },
  { x: 304, y: 548, rx: 49, ry: 28 }, { x: 256, y: 133, rx: 26, ry: 16 }
]

export const woods = [
  { x: 100, y: 600, rx: 156, ry: 90 }, { x: 245, y: 659, rx: 162, ry: 63 },
  { x: 942, y: 325, rx: 99, ry: 203 }, { x: 645, y: 13, rx: 392, ry: 56 },
  { x: 398, y: 224, rx: 100, ry: 47 }, { x: 790, y: 633, rx: 210, ry: 42 }
]

export const houses = [
  [285,81,1],[369,71,0],[424,121,2],[470,92,0],[554,143,2],[640,144,1],[791,121,0],[846,177,2],
  [94,128,1],[145,120,2],[183,177,0],[202,252,1],[266,228,0],[99,253,2],[152,338,0],
  [270,327,1],[317,326,2],[374,354,0],[438,344,1],[478,315,0],[544,262,2],[591,212,0],[659,199,1],
  [345,391,1],[396,424,0],[455,402,0],[581,351,1],[625,322,2],[666,286,0],[703,238,2],[771,233,1],
  [637,397,0],[606,452,2],[561,478,0],[513,455,1],[476,493,2],[714,415,1],[681,478,0],[642,536,1],
  [244,437,0],[176,460,1],[102,491,2],[58,517,1],[350,504,0],[392,540,2],[422,579,1],[558,611,2],
  [882,200,1],[907,238,0],[807,437,0],[859,451,1],[809,518,2],[751,548,0]
]

export const points = [
  { id: 'keeper', sprite: 'keeper', x: 514, y: 306, name: 'Старик · Сельсовет', micOffer: 1, lines: ['Иван, как раз тебя ждал. На опушке что-то шевелится.', 'Возьми микрофон. Нет, петь не надо. Держи крепче и бей, когда слизень подберётся.', 'Иди по Центральной на юго-запад, потом сверни на тропу к лесу.'] },
  { id: 'scout', sprite: 'scout', x: 682, y: 218, name: 'Алёна · Улица Мира', lines: ['Видишь, как Центральная поднимается к улице Мира? По ней и держись, если потеряешься.', 'А если свернёшь к востоку — будешь у прудов. Вода сегодня прямо золотая.'] },
  { id: 'fisher', sprite: 'keeper', x: 768, y: 363, name: 'Микола · Пруды', lines: ['С утра — ни поклёвки. С тех пор, как на юго-западной поляне объявился тот зелёный громила.'] },
  { id: 'central', x: 549, y: 309, name: 'Улица Центральная', lines: ['↗ Улица Мира  ·  ↙ Лесная тропа'] },
  { id: 'mira', x: 741, y: 134, name: 'Улица Мира', lines: ['← Советская  ·  → Минская'] },
  { id: 'forest', x: 198, y: 530, name: 'Тропа к опушке', lines: ['↓ Лесная поляна  ·  ↑ Хатежино'] },
  { id: 'pond', x: 757, y: 321, name: 'Восточные пруды', lines: ['Тихие воды за огородами Хатежино.'] }
]

export const clearing = { x: 104, y: 620, radius: 58 }

export function roadDistance(x, y, { points }) {
  let distance = Infinity
  for (let i = 1; i < points.length; i++) {
    const [ax, ay] = points[i - 1], [bx, by] = points[i]
    const dx = bx - ax, dy = by - ay
    const t = Math.max(0, Math.min(1, ((x - ax) * dx + (y - ay) * dy) / (dx * dx + dy * dy)))
    distance = Math.min(distance, Math.hypot(x - ax - dx * t, y - ay - dy * t))
  }
  return distance
}

export function containsPond(x, y, pond, margin = 0) {
  const { rx, ry } = pond
  return ((x - pond.x) / (rx + margin)) ** 2 + ((y - pond.y) / (ry + margin)) ** 2 <= 1
}

export function nearestPoint(x, y, targets = points, limit = 25) {
  let nearest = null
  for (const point of targets) {
    const distance = Math.hypot(point.x - x, point.y - y)
    if (distance < limit) {
      limit = distance
      nearest = point
    }
  }
  return nearest
}

export function inStrikeRange(player, target, facing, reach = 34) {
  const dx = target.x - player.x, dy = target.y - player.y
  const side = { left: [-1, 0], right: [1, 0], up: [0, -1], down: [0, 1] }[facing]
  return Math.hypot(dx, dy) <= reach && dx * side[0] + dy * side[1] >= -4
}
