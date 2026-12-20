import Phaser from 'phaser'
import { makeVillage } from './art.js'
import { bounds, clearing, containsPond, inStrikeRange, nearestPoint, points, ponds, spawn } from './village.js'
import './style.css'

const $ = id => document.getElementById(id)
const touch = matchMedia('(any-pointer: coarse)')
const asset = name => import.meta.env.BASE_URL + 'art/' + name + '.png'
const facingAngles = { right: 0, down: Math.PI / 2, left: Math.PI, up: -Math.PI / 2 }
const facingFrames = { down: 0, up: 1, left: 2, right: 3 }
const joystick = { x: 0, y: 0, pointer: null }
const stick = $('stick')
function moveStick(event) {
  const r = stick.getBoundingClientRect()
  const x = event.clientX - r.x - r.width / 2
  const y = event.clientY - r.y - r.height / 2
  const scale = Math.max(22, Math.hypot(x, y))
  joystick.x = x / scale
  joystick.y = y / scale
  stick.firstElementChild.style.transform = `translate(${joystick.x * 17}px,${joystick.y * 17}px)`
}
stick.addEventListener('pointerdown', event => {
  if (joystick.pointer !== null) return
  joystick.pointer = event.pointerId
  stick.setPointerCapture(event.pointerId)
  moveStick(event)
})
stick.addEventListener('pointermove', event => {
  if (joystick.pointer === event.pointerId) moveStick(event)
})
for (const type of ['pointerup', 'pointercancel', 'lostpointercapture']) {
  stick.addEventListener(type, event => {
    if (joystick.pointer !== event.pointerId) return
    Object.assign(joystick, { x: 0, y: 0, pointer: null })
    stick.firstElementChild.style.transform = ''
  })
}
const updateAdvanceHint = () => { $('advance').textContent = touch.matches ? '···  дальше' : 'E · дальше' }
touch.addEventListener('change', updateAdvanceHint)
updateAdvanceHint()

class Village extends Phaser.Scene {
  preload() {
    for (const name of ['hero', 'keeper', 'scout']) this.load.spritesheet(name, asset(name), { frameWidth: 16, frameHeight: 16 })
    for (const name of ['tiles', 'grass']) this.load.image(name, asset(name))
  }

  create() {
    const tiles = this.textures.get('tiles')
    tiles.add('tree', 0, 64, 144, 32, 34)
    tiles.add('canopy', 0, 0, 144, 64, 48)
    this.world = makeVillage(this)
    this.hero = this.add.sprite(spawn.x, spawn.y, 'hero').setOrigin(.5, .85).setScale(1.3)
    this.shadow = this.add.ellipse(spawn.x, spawn.y, 15, 6, 0x243c2b, .62)
    this.facing = 'down'
    for (const [direction, col] of Object.entries(facingFrames)) {
      this.anims.create({ key: direction, frames: [0, 1, 2, 3].map(row => ({ key: 'hero', frame: row * 4 + col })), frameRate: 9, repeat: -1 })
    }

    for (const point of points) {
      const { x, y } = point
      this.add.ellipse(x, y, 15, 5, 0x2e432f, .62).setDepth(y - 1)
      if (point.sprite) {
        const npc = this.add.image(x, y, point.sprite, 0).setOrigin(.5, .85).setScale(1.3).setDepth(y)
        if (point.id === 'fisher') npc.setTint(0xe4cca1)
        this.world.solids.push({ x: x - 5, y: y - 7, w: 10, h: 9 })
      } else {
        const sign = this.add.graphics().setDepth(y)
        sign.fillStyle(0x4f4330).fillRect(x - 1, y - 11, 3, 13).fillRect(x - 7, y - 14, 14, 8)
        sign.fillStyle(0xd7af69).fillRect(x - 6, y - 13, 12, 6)
        sign.fillStyle(0x916840).fillRect(x - 3, y - 11, 6, 1).fillRect(x - 2, y - 9, 4, 1)
      }
    }

    this.camera = this.cameras.main.setBounds(0, 0, bounds.width, bounds.height)
    this.camera.startFollow(this.hero, true, .12, .12)
    this.keys = this.input.keyboard.addKeys({
      w: 'W', a: 'A', s: 'S', d: 'D', up: 'UP', down: 'DOWN', left: 'LEFT', right: 'RIGHT',
      talk: 'E', enter: 'ENTER', attack: 'J', space: 'SPACE', escape: 'ESC'
    })
    $('interact').onclick = () => this.interact()
    $('attack').onclick = () => this.attack()
    this.slash = this.add.graphics().setDepth(bounds.height + 2)
    this.swingEnds = 0
    this.dialog = null
    this.gotMic = false
    this.defeated = false
    this.cooldown = 0
    this.slime = { x: clearing.x - 8, y: clearing.y - 7, hp: 3, hit: -1000 }
    this.slimeInk = this.add.graphics()
  }

  interact() {
    if (this.dialog) {
      this.dialog.index++
      if (this.dialog.index >= this.dialog.point.lines.length) {
        this.closeDialog()
        return
      }
    } else {
      const point = nearestPoint(this.hero.x, this.hero.y)
      if (!point) return
      this.dialog = { point, index: 0 }
    }
    if (this.dialog.index === this.dialog.point.micOffer && !this.gotMic) {
      this.gotMic = true
      $('goal').textContent = 'С микрофоном — на юго-запад, к опушке'
    }
    $('speaker').textContent = this.dialog.point.name
    $('line').textContent = this.dialog.point.lines[this.dialog.index]
    $('dialog').hidden = false
  }

  closeDialog() {
    this.dialog = null
    $('dialog').hidden = true
  }

  attack() {
    const now = this.time.now
    if (!this.gotMic || this.dialog || now < this.cooldown) return
    this.cooldown = now + 290
    this.swingEnds = now + 165
    this.swingFacing = this.facing
    if (!this.defeated && inStrikeRange(this.hero, this.slime, this.swingFacing)) {
      this.slime.hit = now
      this.slime.hp--
      if (this.slime.hp === 0) {
        this.defeated = true
        $('goal').textContent = 'Король Слизней повержен!'
      }
    }
  }

  blocked(x, y) {
    return x < 9 || y < 9 || x > bounds.width - 9 || y > bounds.height - 8
      || ponds.some(pond => containsPond(x, y, pond, 4))
      || this.world.solids.some(s => x + 4 > s.x && x - 4 < s.x + s.w && y + 2 > s.y && y - 3 < s.y + s.h)
  }

  updateSlime(t, dt) {
    const s = this.slime, g = this.slimeInk
    g.clear()
    if (this.defeated) return
    const dx = this.hero.x - s.x, dy = this.hero.y - s.y
    const distance = Math.hypot(dx, dy)
    if (this.gotMic && distance > 18 && distance < 68 && t - s.hit > 260) {
      const x = s.x + dx / distance * dt * 26, y = s.y + dy / distance * dt * 26
      if (Math.hypot(x - clearing.x, y - clearing.y) < 53 && !this.blocked(x, y)) Object.assign(s, { x, y })
    }
    const bob = Math.round(Math.sin(t / 165) * 2)
    g.setDepth(s.y)
    g.fillStyle(0x354b29, .6).fillEllipse(s.x, s.y, 27, 10)
    g.fillStyle(0x364b37).fillEllipse(s.x, s.y - 7 + bob, 28, 21)
    g.fillStyle(t - s.hit < 150 ? 0xf9dc87 : 0x7daa58).fillEllipse(s.x, s.y - 8 + bob, 25, 18)
    g.fillStyle(0xadd16d).fillEllipse(s.x - 5, s.y - 12 + bob, 9, 4)
    g.fillStyle(0x304739).fillRect(s.x - 6, s.y - 8 + bob, 2, 3).fillRect(s.x + 4, s.y - 8 + bob, 2, 3)
    g.fillStyle(0xe7bc62).fillRect(s.x - 5, s.y - 20 + bob, 11, 4).fillRect(s.x - 5, s.y - 23 + bob, 2, 3).fillRect(s.x, s.y - 24 + bob, 2, 4).fillRect(s.x + 4, s.y - 23 + bob, 2, 3)
    if (distance < 54 && this.gotMic) {
      g.fillStyle(0x313b2d).fillRect(s.x - 10, s.y - 32, 20, 3)
      g.fillStyle(0xeab768).fillRect(s.x - 10, s.y - 32, s.hp / 3 * 20, 2)
    }
  }

  update(t, delta) {
    const { JustDown } = Phaser.Input.Keyboard
    const k = this.keys, hero = this.hero
    const dt = Math.min(delta, 40) / 1000
    const talk = JustDown(k.talk), enter = JustDown(k.enter)
    const strike = JustDown(k.attack), space = JustDown(k.space)
    if (talk || enter) this.interact()
    if (JustDown(k.escape)) this.closeDialog()

    let x = Number(k.d.isDown || k.right.isDown) - Number(k.a.isDown || k.left.isDown) + joystick.x
    let y = Number(k.s.isDown || k.down.isDown) - Number(k.w.isDown || k.up.isDown) + joystick.y
    if (this.dialog || Math.hypot(x, y) < .15) x = y = 0
    if (x || y) {
      const magnitude = Math.max(1, Math.hypot(x, y))
      const nx = hero.x + x / magnitude * dt * 112, ny = hero.y + y / magnitude * dt * 112
      if (!this.blocked(nx, hero.y)) hero.x = nx
      if (!this.blocked(hero.x, ny)) hero.y = ny
      this.facing = Math.abs(x) >= Math.abs(y) ? (x > 0 ? 'right' : 'left') : (y > 0 ? 'down' : 'up')
      hero.play(this.facing, true)
    } else {
      hero.anims.stop()
      hero.setFrame(facingFrames[this.facing])
    }
    if (strike || space) this.attack()
    hero.setDepth(hero.y)
    this.shadow.setPosition(hero.x, hero.y + 1).setDepth(hero.y - 1)

    const near = nearestPoint(hero.x, hero.y)
    $('prompt').hidden = !near || !!this.dialog
    if (near) $('prompt').textContent = (touch.matches ? '···  ' : 'E · ') + near.name

    for (const grass of this.world.grass) grass.rotation = Math.sin(t / 630 + grass.x / 29) * .14
    for (const mote of this.world.motes) {
      const u = t / 1800 + mote.phase
      mote.sprite.setPosition(Math.round(mote.x + Math.sin(u) * 14), Math.round(mote.y + Math.cos(u * .7) * 9))
      mote.sprite.alpha = (.5 + Math.sin(u * 1.8) * .5) * .75
    }
    this.updateSlime(t, dt)
    this.slash.clear()
    if (t < this.swingEnds) {
      const a = facingAngles[this.swingFacing]
      this.slash.lineStyle(3, 0xffe7a7, (this.swingEnds - t) / 165).beginPath()
      this.slash.arc(hero.x, hero.y - 5, 21, a - .85, a + .85).strokePath()
      this.slash.fillStyle(0xf2d28d).fillCircle(hero.x + Math.cos(a) * 14, hero.y - 5 + Math.sin(a) * 14, 3)
    }
  }
}

new Phaser.Game({
  type: Phaser.AUTO,
  width: 480,
  height: 270,
  parent: 'game',
  pixelArt: true,
  roundPixels: true,
  backgroundColor: '#648249',
  scale: { mode: Phaser.Scale.FIT, autoCenter: Phaser.Scale.CENTER_BOTH },
  scene: Village
})
