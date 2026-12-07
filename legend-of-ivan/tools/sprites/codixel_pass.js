// Codixel pass over one raw sprite cell: rim light on the lit edges, then a selective outline (lit / shade).
// node codixel_pass.js in.png out.png '{"ramps": [[[r,g,b],...],...], "lit": [r,g,b], "shade": [r,g,b]}'
const P = require("../codixel/pixel.js");
const [, , inp, out, specJson] = process.argv;
const spec = JSON.parse(specJson);
let buf = P.load(inp);
const w = buf.w, h = buf.h;
for (const ramp of spec.ramps) buf = P.rimLight(buf, ramp);
buf = P.selout(buf, spec.lit, spec.shade);
P.save(P.crop(buf, 1, 1, w, h), out);
