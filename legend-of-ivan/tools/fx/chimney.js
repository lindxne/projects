// Chimney with a looping smoke plume, drawn with codixel's Smoke (MIT). Writes fx/chimney.png + .json
// in the same layout as the pixelfx sheets so Fx can play it.
// node tools/fx/chimney.js
const path = require("path");
const fs = require("fs");
const P = require("../codixel/pixel.js");

const W = 40, H = 48, N = 24, FPS = 8, T = N / FPS;
const BASE = H - 1, CX = 20;
const BRICK = [[110, 44, 40], [150, 66, 52], [186, 96, 70]], CAP = [[64, 40, 44], [96, 74, 78]];
const smoke = () => new P.Smoke({
  cols: [[150, 150, 162], [226, 226, 236]], alpha: [0.14, 0.3, 0.48, 0.66, 0.8, 0.92], height: 30, width: 2.2, swayAmp: 4, warp: 14, speed: 1.3, seed: 3,
});

function plume(t) {
  const b = new P.Buf(W, H);
  smoke().draw(b, CX, BASE - 9, t);
  return b;
}

function chimney(b) {
  for (let y = BASE - 8; y <= BASE; y++)
    for (let x = CX - 3; x <= CX + 3; x++) {
      const k = x === CX - 3 ? 2 : x === CX + 3 ? 0 : (y + (x >> 1)) % 3 === 0 && y % 2 ? 0 : 1;
      b.pset(x, y, BRICK[k]);
    }
  b.rect(CX - 4, BASE - 9, CX + 4, BASE - 8, CAP[1]);
  b.rect(CX - 4, BASE - 8, CX + 4, BASE - 8, CAP[0]);
  for (let y = BASE - 7; y <= BASE; y++) (b.pset(CX - 4, y, CAP[0]), b.pset(CX + 4, y, CAP[0]));
}

// seamless loop: dither-blend the plume at t + T into the plume at t, so frame N lands on frame 0
const frames = [];
for (let i = 0; i < N; i++) {
  const t = i / FPS, u = i / N, a = plume(t + T), bb = plume(t), f = new P.Buf(W, H);
  for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) f.px[y * W + x] = P.bt(x, y) < u ? bb.px[y * W + x] : a.px[y * W + x];
  chimney(f);
  frames.push(f);
}
const sheet = P.pack(frames, { cols: 6 });
// Fx draws sheets premultiplied, like the pixelfx exports
for (let i = 0; i < sheet.px.length; i++) {
  const c = sheet.px[i], al = c >>> 24, m = (v) => Math.round((v * al) / 255);
  sheet.px[i] = ((al << 24) | (m((c >>> 16) & 255) << 16) | (m((c >>> 8) & 255) << 8) | m(c & 255)) >>> 0;
}
const out = path.join(__dirname, "..", "..", "fx");
P.save(sheet, path.join(out, "chimney.png"));
const cols = 6;
fs.writeFileSync(path.join(out, "chimney.json"), JSON.stringify({
  frames: frames.map((_, i) => ({ filename: `chimney ${i}`, frame: { x: (i % cols) * W, y: Math.floor(i / cols) * H, w: W, h: H }, duration: 1000 / FPS })),
  meta: { app: "codixel", image: "chimney.png", size: { w: sheet.w, h: sheet.h },
    pixelfx: { id: "codixel/chimney", name: "Chimney", fps: FPS, loop: true, frames: N, frameSize: [W, H], pivot: [CX, BASE], columns: cols } },
}, null, 1));
console.log("chimney", sheet.w, sheet.h, sheet.frame);
