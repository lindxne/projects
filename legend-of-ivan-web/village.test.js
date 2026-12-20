import { test } from 'node:test'
import assert from 'node:assert/strict'
import { containsPond, inStrikeRange, nearestPoint, ponds, roadDistance, roads, spawn } from './village.js'

test('the starting point is on Central Street, close to the old man', () => {
  assert.ok(roadDistance(spawn.x, spawn.y, roads[0]) < roads[0].width / 2)
  assert.equal(nearestPoint(508, 308).id, 'keeper')
  assert.equal(nearestPoint(50, 50), null)
})

test('village roads follow straight grid axes, including the turn from Central to Mira', () => {
  for (const { points } of roads) {
    for (let i = 1; i < points.length; i++) {
      const [x, y] = points[i], [prevX, prevY] = points[i - 1]
      assert.notEqual(x === prevX, y === prevY)
    }
  }
  assert.equal(roadDistance(...roads[0].points.at(-1), roads[1]), 0)
})

test('pond collision covers the bank only when a margin is requested', () => {
  const pond = ponds[0]
  assert.equal(containsPond(pond.x, pond.y, pond), true)
  assert.equal(containsPond(pond.x + pond.rx + 2, pond.y, pond), false)
  assert.equal(containsPond(pond.x + pond.rx + 2, pond.y, pond, 3), true)
})

test('a microphone strike only connects in reach and in the facing direction', () => {
  const player = { x: 10, y: 10 }, target = { x: 30, y: 10 }
  assert.equal(inStrikeRange(player, target, 'right'), true)
  assert.equal(inStrikeRange(player, target, 'left'), false)
  assert.equal(inStrikeRange(player, { x: 80, y: 10 }, 'right'), false)
})
