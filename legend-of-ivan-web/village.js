export const bounds = { width: 1008, height: 660 }
export const spawn = { x: 520, y: 325 }

export const roads = [
  { width: 28, points: [[-20,482],[218,482],[218,325],[698,325],[698,106]] },
  { width: 26, points: [[-22,106],[1028,106]] },
  { width: 16, points: [[-20,244],[314,244],[314,325]] },
  { width: 15, points: [[532,106],[532,224],[698,224]] },
  { width: 17, points: [[584,325],[584,550],[411,550],[411,680]] },
  { width: 14, points: [[698,410],[698,515],[584,515]] },
  { width: 13, points: [[157,482],[157,620],[104,620]] },
  { width: 12, points: [[698,270],[918,270]] },
  { width: 12, points: [[698,410],[905,410]] }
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
  [93,87,1,'gable'],[178,72,3,'hip'],[284,88,2,'shed'],[380,83,4,'gable'],[476,84,0,'hip'],[594,85,1,'gable'],[766,83,0,'gable'],[855,83,2,'hip'],
  [81,211,2,'gable'],[160,201,0,'hip'],[244,226,1,'gable'],[339,188,3,'hip'],[451,188,4,'gable'],[598,194,2,'hip'],[768,200,4,'gable'],[847,226,1,'hip'],
  [74,316,4,'gable'],[158,338,1,'hip'],[243,289,0,'gable'],[370,302,2,'hip'],[463,304,1,'council'],[565,303,3,'gable'],[641,305,0,'shop'],
  [269,420,4,'gable'],[347,409,0,'gable'],[442,414,2,'hip'],[522,431,3,'gable'],[639,416,1,'hip'],
  [74,448,2,'shed'],[158,442,0,'gable'],[274,522,1,'hip'],[369,500,4,'gable'],[471,511,0,'gable'],[757,493,3,'gable'],[842,497,0,'hip'],[906,474,2,'gable'],
  [478,624,1,'gable'],[554,611,2,'shed'],[669,608,4,'gable'],[770,594,2,'hip'],[868,582,3,'gable']
]

export const yards = [
  [365,284,'fence'],[402,361,'garden'],[448,360,'bench'],[485,354,'bench'],[526,374,'well'],
  [559,275,'fence'],[607,281,'shed'],[635,369,'garden'],[655,444,'fence'],[742,461,'bench'],
  [280,392,'garden'],[332,460,'shed'],[511,478,'fence'],[171,303,'well'],[801,470,'garden'],[853,540,'fence'],
  [416,284,'tree'],[551,373,'tree'],[617,349,'tree'],[384,451,'tree'],[729,465,'tree']
]

export const points = [
  { id: 'keeper', sprite: 'keeper', x: 514, y: 306, name: 'Старик · Сельсовет', micOffer: 1, lines: ['Иван, как раз тебя ждал. На опушке что-то шевелится.', 'Возьми микрофон. Нет, петь не надо. Держи крепче и бей, когда слизень подберётся.', 'Иди по Центральной на запад, на повороте сверни к югу и ищи табличку «Тропа к опушке».'] },
  { id: 'scout', sprite: 'scout', x: 682, y: 218, name: 'Алёна · Улица Мира', lines: ['На углу у магазина повернёшь на север — Центральная выведет тебя к улице Мира.', 'А если свернёшь к востоку — будешь у прудов. Вода сегодня прямо золотая.'] },
  { id: 'fisher', sprite: 'keeper', x: 768, y: 363, name: 'Микола · Пруды', lines: ['С утра — ни поклёвки. С тех пор, как на юго-западной поляне объявился тот зелёный громила.'] },
  { id: 'central', x: 549, y: 309, name: 'Улица Центральная', lines: ['← К опушке  ·  → Магазин и поворот на Мира'] },
  { id: 'mira', x: 716, y: 121, name: 'Улица Мира', lines: ['← Советская  ·  → Минская'] },
  { id: 'forest', x: 174, y: 493, name: 'Тропа к опушке', lines: ['↓ Лесная поляна  ·  → Центральная'] },
  { id: 'shop', x: 658, y: 307, name: 'Магазин «У соседа»', lines: ['Сегодня закрыто. За калиткой оставили яблоки для соседей.'] },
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
