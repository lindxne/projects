// Village props for the Khatezhino overworld, built with pxl (github.com/uilianks/pxl):
//   node <pxl>/bin/pxl.js build tools/props/props.px.js
// Light from the top-left, hue-shifted ramps and selective outlines.
shades("1234", "#4c9a3e")   // apple leaves
shades("5678", "#86c24c")   // birch leaves
shades("efgh", "#8c5c36")   // bark, planks
shades("ABCD", "#e6e2d6")   // birch bark, whitewash
shades("mnop", "#d6ae44")   // hay
shades("qstu", "#8e8c98")   // stone, concrete
shades("RSTU", "#c8323c")   // red roof, apples
pal({ z: "#1e1420", K: "#2a2028", W: "#fffaf0" })

sprite("apple_tree", { w: 30, h: 38, selout: "z" },
  rect(13, 24, 4, 13, "g"), vline(13, 24, 13, "h"), vline(16, 24, 13, "f"),
  line(15, 27, 10, 22, "f", 2), line(15, 28, 20, 22, "f", 2),
  ellipse(15, 13, 13, 11, "3"), ellipse(8, 19, 6, 4, "3"), ellipse(22, 19, 6, 4, "3"),
  shade((x, y) => Math.hypot(x - 10, (y - 6) * 1.2) > 11),
  shade((x, y) => Math.hypot(x - 10, (y - 6) * 1.2) > 16),
  (c) => { const r = c.rng(3); for (let i = 0; i < 14; i++) { const x = 4 + Math.floor(r() * 22), y = 4 + Math.floor(r() * 18); if (c.is(x, y, "3")) c.hline(x, y, 2, "4"); else if (c.is(x, y, "2")) c.hline(x, y, 2, "1") } },
  ellipse(10, 6, 4, 2, "4"),
  px(8, 12, "T"), px(19, 9, "T"), px(23, 15, "S"), px(12, 17, "T"), px(17, 20, "S"), px(5, 16, "S"), px(14, 6, "U"))

sprite("birch", { w: 22, h: 46, selout: "z" },
  rect(10, 18, 3, 27, "C"), vline(10, 18, 27, "D"), vline(12, 18, 27, "B"),
  (c) => { for (let y = 21; y < 44; y += 5) c.hline(10 + (y % 2), y, 2, "K") },
  ellipse(11, 12, 9, 11, "7"), ellipse(5, 20, 4, 3, "7"), ellipse(17, 19, 4, 3, "7"),
  shade((x, y) => Math.hypot(x - 7, y - 5) > 9),
  shade((x, y) => Math.hypot(x - 7, y - 5) > 14),
  (c) => { const r = c.rng(5); for (let i = 0; i < 12; i++) { const x = 3 + Math.floor(r() * 16), y = 3 + Math.floor(r() * 18); if (c.is(x, y, "7")) c.hline(x, y, 2, "8"); else if (c.is(x, y, "6")) c.hline(x, y, 2, "5") } })

sprite("haystack", { w: 22, h: 18, selout: "z" },
  ellipse(11, 9, 10, 8, "o"), rect(1, 9, 21, 8, "o"),
  shade((x, y) => Math.hypot(x - 7, y - 3) > 10),
  shade((x, y) => Math.hypot(x - 7, y - 3) > 15),
  (c) => { const r = c.rng(2); for (let i = 0; i < 16; i++) { const x = 2 + Math.floor(r() * 18), y = 2 + Math.floor(r() * 13); if (c.is(x, y, "op")) c.vline(x, y, 2, "p"); else if (c.is(x, y, "n")) c.vline(x, y, 2, "m") } },
  ellipse(7, 4, 3, 1, "p"))

sprite("bench", { w: 18, h: 11, selout: "z" },
  rect(1, 1, 16, 3, "g"), hline(1, 1, 16, "h"), hline(1, 3, 16, "f"),
  rect(1, 6, 16, 2, "g"), hline(1, 7, 16, "f"),
  rect(2, 4, 2, 6, "e"), rect(14, 4, 2, 6, "e"))

sprite("well", { w: 18, h: 27, selout: "z" },
  vline(3, 8, 10, "f"), vline(14, 8, 10, "f"), hline(3, 12, 12, "e"), rect(8, 12, 2, 4, "q"),
  poly([0, 9, 9, 1, 18, 9], "T"), poly([9, 1, 18, 9, 9, 9], "S"), hline(0, 8, 18, "R"),
  rect(1, 17, 16, 9, "s"), hline(1, 17, 16, "u"), hline(1, 25, 16, "q"),
  (c) => { for (let y = 20; y < 26; y += 3) { c.hline(1, y, 16, "q"); for (let x = 1 + (y % 2) * 3; x < 17; x += 6) c.px(x, y + 1, "q"), c.px(x, y + 2, "q") } })

sprite("stork_nest", { w: 20, h: 46, selout: "z" },
  rect(9, 14, 3, 31, "s"), vline(9, 14, 31, "t"), vline(11, 14, 31, "q"),
  ellipse(10, 13, 9, 3, "f"), noise(1, 10, 19, 7, "e", 0.3, 3, "f"), noise(1, 10, 19, 7, "h", 0.18, 4, "f"),
  ellipse(9, 8, 4, 3, "W"), hline(5, 10, 8, "K"), vline(12, 2, 5, "W"), rect(12, 1, 2, 2, "W"),
  line(14, 2, 17, 3, "S"), px(13, 1, "K"))

sheet("props", ["apple_tree", "birch", "haystack", "bench", "well", "stork_nest"], { pad: 1 })
