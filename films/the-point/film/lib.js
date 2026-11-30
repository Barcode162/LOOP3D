'use strict';
// The film's drawing kit: one canvas, one palette, one type family, one way to fade.
const W = 1920, H = 1080, CX = W / 2, CY = H / 2;
const cv = document.getElementById('c');
const ctx = cv.getContext('2d');

const COL = {
  ink: [242, 238, 230], warm: [255, 179, 94], warmHi: [255, 226, 182],
  cool: [108, 196, 255], coolHi: [206, 238, 255], heat: [255, 122, 88], white: [255, 255, 255],
};
let GA = 1;                                   // the alpha of the group being drawn (scene fades)
const rgba = (c, a = 1) => `rgba(${c[0] | 0},${c[1] | 0},${c[2] | 0},${Math.max(0, Math.min(1, a * GA))})`;
const mix = (a, b, k) => [a[0] + (b[0] - a[0]) * k, a[1] + (b[1] - a[1]) * k, a[2] + (b[2] - a[2]) * k];
const clamp = (x, a = 0, b = 1) => Math.max(a, Math.min(b, x));
const lerp = (a, b, k) => a + (b - a) * k;
const smooth = x => { x = clamp(x); return x * x * (3 - 2 * x); };
const ease = x => { x = clamp(x); return x < .5 ? 4 * x * x * x : 1 - Math.pow(-2 * x + 2, 3) / 2; };
const eout = x => { x = clamp(x); return 1 - Math.pow(1 - x, 3); };
const ein = x => { x = clamp(x); return x * x * x; };
const win = (t, a, b, fi = .7, fo = .7) => Math.min(smooth((t - a) / fi), smooth((b - t) / fo));
const after = (t, a, d = .8) => eout((t - a) / d);
const ramp = (t, a, b) => clamp((t - a) / (b - a));
let _seed = 1;
const seed = s => { _seed = s; };
const rnd = () => (_seed = (_seed * 16807) % 2147483647) / 2147483647;
const SUP = { '-': '⁻', 0: '⁰', 1: '¹', 2: '²', 3: '³', 4: '⁴', 5: '⁵', 6: '⁶', 7: '⁷', 8: '⁸', 9: '⁹' };
const pow10 = n => '10' + String(n).split('').map(c => SUP[c]).join('');
// a value that eases from one keyframe to the next: keys = [[time, value], ...]
function keys(t, ks, fn = ease) {
  if (t <= ks[0][0]) return ks[0][1];
  for (let i = 1; i < ks.length; i++) if (t < ks[i][0]) {
    const [t0, v0] = ks[i - 1], [t1, v1] = ks[i];
    return lerp(v0, v1, fn((t - t0) / (t1 - t0)));
  }
  return ks[ks.length - 1][1];
}

// ---- the timeline: when every line and word is spoken ----
let T = null;
const ERR = [];
const S = k => T.lines[k] ? T.lines[k].s : (ERR.push('line ' + k), 0);
const E = k => T.lines[k] ? T.lines[k].e : (ERR.push('line ' + k), 0);
const norm = w => w.toLowerCase().replace(/[^\w']/g, '');
function Wt(k, word, n = 1) {
  const L = T.lines[k];
  if (!L) { ERR.push('line ' + k); return 0; }
  let c = 0;
  for (const [w, t] of L.w) if (w === word && ++c === n) return t;
  ERR.push(`word ${k}:${word}:${n}`);
  return L.s;
}
// the words of `text` (part of line k) with the time each is spoken
function spoken(k, text) {
  const L = T.lines[k], ws = L.w, out = [], want = text.split(' ').map(norm);
  let j = 0;
  // start where the first words of `text` are spoken in a row, not at the first lone match
  for (let q = 0; q < ws.length; q++) {
    let ok = true;
    for (let m = 0; m < Math.min(3, want.length); m++) if (!ws[q + m] || ws[q + m][0] !== want[m]) { ok = false; break; }
    if (ok) { j = q; break; }
  }
  for (const raw of text.split(' ')) {
    const n = norm(raw);
    let found = -1;
    for (let q = j; q < Math.min(ws.length, j + 6); q++) if (ws[q][0] === n) { found = q; break; }
    if (found < 0) for (let q = j; q < ws.length; q++) if (ws[q][0] === n) { found = q; break; }
    let t;
    if (found >= 0) { t = ws[found][1]; j = found + 1; } else { t = out.length ? out[out.length - 1].t + .25 : L.s; ERR.push(`spoken ${k}:${raw}`); }
    out.push({ w: raw, t });
  }
  return out;
}

// ---- type ----
const FAM = { disp: '"Inter Display"', body: '"Inter"' };
function setFont(o) {
  ctx.font = `${o.italic ? 'italic ' : ''}${o.weight || 300} ${o.size || 48}px ${FAM[o.fam || 'disp']}`;
  ctx.letterSpacing = (o.ls || 0) + 'px';
}
function tw(s, o = {}) { setFont(o); return ctx.measureText(s).width - (o.ls || 0); }
function txt(s, x, y, o = {}) {
  const a = o.a === undefined ? 1 : o.a;
  if (a * GA <= .003) return;
  setFont(o);
  ctx.textAlign = o.align || 'center';
  ctx.textBaseline = o.base || 'middle';
  ctx.fillStyle = rgba(o.color || COL.ink, a);
  const dx = (o.align || 'center') === 'center' ? (o.ls || 0) / 2 : 0;
  ctx.fillText(s, x + dx, y + (o.dy || 0));
}
const LABEL = { size: 17, weight: 500, fam: 'body', ls: 5 };
function label(s, x, y, a = 1, o = {}) { txt(s.toUpperCase(), x, y, { ...LABEL, color: COL.ink, ...o, a: a * (o.dim === undefined ? .62 : o.dim) }); }
// a sentence that fades in word by word, as it is spoken. parts from spoken(); o.hi = {word: color}
function wordsLine(parts, x, y, o = {}) {
  const a0 = o.a === undefined ? 1 : o.a;
  const sp = tw(' ', o);
  const widths = parts.map(p => tw(p.w, o));
  const total = widths.reduce((s, v) => s + v, 0) + sp * (parts.length - 1);
  let cx = (o.align === 'left') ? x : x - total / 2;
  parts.forEach((p, i) => {
    const k = after(o.t, p.t - .05, .45);
    const col = (o.hi && o.hi[norm(p.w)]) || o.color || COL.ink;
    txt(p.w, cx, y, { ...o, align: 'left', color: col, a: a0 * k, dy: (1 - k) * 8 });
    cx += widths[i] + sp;
  });
  return total;
}
// wrap spoken words into lines no wider than maxW, centred on x, first baseline y
function wordsBlock(parts, x, y, maxW, lh, o = {}) {
  const sp = tw(' ', o), rows = [[]];
  let w = 0;
  for (const p of parts) {
    const pw = tw(p.w, o);
    if (w + pw > maxW && rows[rows.length - 1].length) { rows.push([]); w = 0; }
    rows[rows.length - 1].push(p); w += pw + sp;
  }
  rows.forEach((r, i) => wordsLine(r, x, y + i * lh, o));
  return rows.length;
}
// a whole phrase that rises in at time t0
function rise(s, x, y, t, t0, o = {}) {
  const k = after(t, t0, o.d || .9);
  txt(s, x, y, { ...o, a: (o.a === undefined ? 1 : o.a) * k, dy: (o.dy || 0) + (1 - k) * 10 });
}

// ---- light ----
const GLOWS = {};
function glowSprite(c) {
  const key = c.join();
  if (GLOWS[key]) return GLOWS[key];
  const s = document.createElement('canvas'); s.width = s.height = 256;
  const g = s.getContext('2d'), gr = g.createRadialGradient(128, 128, 0, 128, 128, 128);
  gr.addColorStop(0, `rgba(${c},1)`); gr.addColorStop(.1, `rgba(${c},.55)`); gr.addColorStop(.3, `rgba(${c},.18)`);
  gr.addColorStop(.6, `rgba(${c},.05)`); gr.addColorStop(1, `rgba(${c},0)`);
  g.fillStyle = gr; g.fillRect(0, 0, 256, 256);
  return (GLOWS[key] = s);
}
function glow(x, y, r, c, a = 1) {
  if (a * GA <= .003 || r < .5) return;
  ctx.save(); ctx.globalCompositeOperation = 'lighter'; ctx.globalAlpha = clamp(a * GA);
  ctx.drawImage(glowSprite(c), x - r, y - r, 2 * r, 2 * r); ctx.restore();
}
function disc(x, y, r, c, a = 1) {
  if (a * GA <= .003) return;
  ctx.fillStyle = rgba(c, a); ctx.beginPath(); ctx.arc(x, y, Math.max(r, .3), 0, 6.2832); ctx.fill();
}
// the point: the film's one symbol
function point(x, y, r, c = COL.warm, a = 1, g = 8) {
  glow(x, y, r * g, c, .8 * a);
  glow(x, y, r * 2.6, mix(c, COL.white, .5), .5 * a);
  disc(x, y, r, mix(c, COL.white, .55), a);
}
function ring(x, y, r, c, a = 1, w = 1.5, dash) {
  if (a * GA <= .003 || r <= 0) return;
  ctx.strokeStyle = rgba(c, a); ctx.lineWidth = w;
  if (dash) ctx.setLineDash(dash);
  ctx.beginPath(); ctx.arc(x, y, r, 0, 6.2832); ctx.stroke();
  if (dash) ctx.setLineDash([]);
}
function seg(x1, y1, x2, y2, c, a = 1, w = 1.5, dash) {
  if (a * GA <= .003) return;
  ctx.strokeStyle = rgba(c, a); ctx.lineWidth = w; ctx.lineCap = 'round';
  if (dash) ctx.setLineDash(dash);
  ctx.beginPath(); ctx.moveTo(x1, y1); ctx.lineTo(x2, y2); ctx.stroke();
  if (dash) ctx.setLineDash([]);
}
// a line that draws itself from (x1,y1) to (x2,y2) as k goes 0..1
function draw(x1, y1, x2, y2, k, c, a = 1, w = 1.5) { if (k > 0) seg(x1, y1, lerp(x1, x2, k), lerp(y1, y2, k), c, a, w); }

// ---- the sky ----
const STARS = [];
seed(11);
for (let i = 0; i < 1500; i++) STARS.push({ x: rnd() * W, y: rnd() * H, b: Math.pow(rnd(), 2.6), p: rnd() * 6.28, f: .4 + rnd() * 1.3, z: .3 + rnd() * .7 });
// zoom > 1 spreads the stars out from the centre; streak draws them as lines (motion)
function sky(t, a, o = {}) {
  if (a <= .003) return;
  const zoom = o.zoom || 1, streak = o.streak || 0, dx = o.dx || 0;
  const g0 = GA; GA = 1;
  for (const s of STARS) {
    let x = s.x - CX + dx * s.z + t * 2.2 * s.z, y = s.y - CY;
    x = ((x + W * .5) % W + W) % W - W * .5;
    const zx = x * Math.pow(zoom, s.z), zy = y * Math.pow(zoom, s.z);
    const px = CX + zx, py = CY + zy;
    if (px < -20 || px > W + 20 || py < -20 || py > H + 20) continue;
    const tw = .72 + .28 * Math.sin(t * s.f + s.p);
    const al = a * (.16 + .84 * s.b) * tw;
    const r = .55 + s.b * 1.25;
    if (streak > 0) {
      const len = streak * s.z * Math.hypot(zx, zy) / 600;
      ctx.strokeStyle = rgba(COL.coolHi, al * .8); ctx.lineWidth = r;
      ctx.beginPath(); ctx.moveTo(px, py); ctx.lineTo(px - zx / (Math.hypot(zx, zy) + 1) * len, py - zy / (Math.hypot(zx, zy) + 1) * len); ctx.stroke();
    } else disc(px, py, r, s.b > .7 ? COL.coolHi : COL.ink, al);
    if (s.b > .82) glow(px, py, 9 * s.b, COL.coolHi, al * .45);
  }
  GA = g0;
}

// ---- the lens: vignette and grain, the same on every frame ----
const VIG = (() => {
  const c = document.createElement('canvas'); c.width = W; c.height = H;
  const g = c.getContext('2d'), gr = g.createRadialGradient(CX, CY, H * .3, CX, CY, H * 1.02);
  gr.addColorStop(0, 'rgba(0,0,0,0)'); gr.addColorStop(1, 'rgba(0,0,0,0.62)');
  g.fillStyle = gr; g.fillRect(0, 0, W, H); return c;
})();
const GRAIN = (() => {
  const c = document.createElement('canvas'); c.width = c.height = 256;
  const g = c.getContext('2d'), im = g.createImageData(256, 256);
  seed(5);
  for (let i = 0; i < im.data.length; i += 4) { const v = rnd() * 255; im.data[i] = im.data[i + 1] = im.data[i + 2] = v; im.data[i + 3] = 255; }
  g.putImageData(im, 0, 0); return c;
})();
function lens() {
  ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over';
  ctx.drawImage(VIG, 0, 0);
  ctx.globalCompositeOperation = 'lighter'; ctx.globalAlpha = .022;
  for (let y = 0; y < H; y += 256) for (let x = 0; x < W; x += 256) ctx.drawImage(GRAIN, x, y);
  ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over';
}
