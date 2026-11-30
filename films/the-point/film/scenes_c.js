'use strict';
// VII what we have (power and knowledge), VIII what we've done, IX infinity.

// ================= VII · WHAT WE HAVE =================
const BRAIN = [];
seed(404);
while (BRAIN.length < 150) {
  const x = rnd() * 2 - 1, y = rnd() * 2 - 1;
  const lobe = (x * x) / 1 + (y * y) / .62 + .25 * Math.sin(x * 9) * .1;
  if (lobe < 1 && !(y > .35 && Math.abs(x) < .18)) BRAIN.push([x, y, rnd()]);
}
const BEDGE = [];
BRAIN.forEach((a, i) => {
  const d = BRAIN.map((b, j) => [Math.hypot(a[0] - b[0], a[1] - b[1]), j]).sort((p, q) => p[0] - q[0]);
  for (let m = 1; m <= 3; m++) if (d[m][1] > i) BEDGE.push([i, d[m][1]]);
});
const RUNGS = [
  { v: 20, name: 'Your brain', val: '20 watts', c: 'warm', at: ['h2', 'twenty'], dy: 0, gone: null },
  { v: 100, name: 'Your body', val: '100 watts', c: 'warm', at: ['h3', 'hundred'], dy: -6, gone: ['h10', 'civilization'] },
  { v: 3e7, name: 'Fastest supercomputer', val: '30 million watts', c: 'cool', at: ['h6', 'thirty'], dy: 0, gone: null },
  { v: 4.7e10, name: 'All data centers, 2024', val: '47 billion watts', c: 'cool', at: ['h5', 'centers'], dy: 34, gone: ['h10', 'civilization'] },
  { v: 1.08e11, name: 'Data centers, 2030 (expected)', val: 'about 108 billion watts', c: 'cool', at: ['h5', 'double'], dy: 6, gone: ['h10', 'civilization'] },
  { v: 1.6e11, name: 'All 8 billion human brains', val: '160 billion watts', c: 'warm', at: ['h4', 'sixty'], dy: -24, gone: null },
  { v: 2e13, name: 'All of civilization', val: '20 trillion watts', c: 'ink', at: ['h10', 'trillion'], dy: 0, gone: null },
  { v: 1.73e17, name: 'Sunlight reaching Earth', val: '173,000 trillion watts', c: 'warmHi', at: ['h11', 'sunlight'], dy: 0, gone: null },
  { v: 3.8e26, name: 'The Sun', val: '3.8 × 10²⁶ watts', c: 'warmHi', at: ['h11', 'sun'], dy: 0, gone: null },
];
const TICKS = { 0: '1 watt', 3: '1,000', 6: '1 million', 9: '1 billion', 12: '1 trillion', 15: pow10(15), 18: pow10(18), 21: pow10(21), 24: pow10(24), 27: pow10(27) };
function ladder(t, a) {
  const lo = 0, hi = keys(t, [[S('h2'), 9.5], [Wt('h4', 'together'), 9.5], [Wt('h4', 'sixty') + .4, 12], [Wt('h10', 'civilization'), 12], [Wt('h10', 'trillion') + .6, 14.5], [Wt('h11', 'sunlight') - .3, 14.5], [Wt('h11', 'sunlight') + .8, 18.5], [Wt('h11', 'sun') - .3, 18.5], [Wt('h11', 'sun') + 1.4, 27.6]]);
  const ax = 300, yb = 930, yt = 150, Y = v => lerp(yb, yt, (v - lo) / (hi - lo));
  seg(ax, yb, ax, yt, COL.ink, .28 * a, 1.2);
  label('WATTS', ax, yt - 34, a, { dim: .5 });
  for (let v = 0; v <= 27; v++) {
    const y = Y(v); if (y < yt - 1) break;
    const big = v % 3 === 0;
    seg(ax - (big ? 9 : 4), y, ax + (big ? 9 : 4), y, COL.ink, (big ? .35 : .15) * a, 1);
    if (big) txt(TICKS[v], ax - 22, y, { size: 15, weight: 500, fam: 'body', align: 'right', a: .45 * a * smooth((y - yt + 4) / 30) });
  }
  for (const r of RUNGS) {
    const k = after(t, Wt(r.at[0], r.at[1]) - .3, .9) * a;
    if (k <= 0) continue;
    const lv = Math.log10(r.v), y = Y(lv);
    if (y < yt - 20) continue;
    const g = r.gone ? 1 - .8 * after(t, Wt(r.gone[0], r.gone[1]) - .5, 1) : 1;
    const c = COL[r.c];
    seg(ax, y, ax + 44 * k, y, c, .6 * k, 1.6, r.name.includes('2030') ? [3, 4] : null);
    point(ax + 44, y, 3.6, c, k, 6);
    const ly = y + r.dy * (12 / (hi - lo + .001)) * 1.7;
    if (Math.abs(ly - y) > 3) seg(ax + 50, y, ax + 64, ly, c, .25 * k * g, 1);
    txt(r.name, ax + 70, ly - 9, { size: 21, weight: 400, fam: 'body', align: 'left', a: k * g * .95, color: r.c === 'ink' ? COL.ink : mix(c, COL.ink, .35) });
    txt(r.val, ax + 70, ly + 14, { size: 14, weight: 500, fam: 'body', ls: 1, align: 'left', a: k * g * .5 });
  }
}
function stat3(t, items, y, a = 1) {
  items.forEach(([t0, big, small, c], i) => {
    const k = after(t, t0 - .2, .9) * a;
    const x = 1280 + (i - (items.length - 1) / 2) * 330;
    txt(big, x, y, { size: 56, weight: 200, color: c || COL.ink, a: k, dy: (1 - k) * 8 });
    label(small, x, y + 46, k, {});
  });
}
SCENES.have = (t, sc) => {
  const kn = Math.min(after(t, Wt('h7', 'know') - .3, 1.2), 1 - after(t, S('h10') - .6, 1.2));   // the knowledge interlude
  const ladA = after(t, S('h2') - .4, 1.2) * (1 - .85 * kn) * (1 - after(t, S('h12') - .2, 1.4));
  ladder(t, ladA);
  const px = 1280;
  // your brain
  const kb = after(t, S('h2') - .2, 1.4) * (1 - after(t, Wt('h4', 'together') - .4, 1.2));
  if (kb > 0) {
    const bx = px, by = 450, rx = 330, ry = 210;
    BEDGE.forEach(([i, j], n) => { const a = BRAIN[i], b = BRAIN[j]; seg(bx + a[0] * rx, by + a[1] * ry, bx + b[0] * rx, by + b[1] * ry, COL.warm, .16 * kb, 1); });
    BRAIN.forEach(([x, y, b]) => disc(bx + x * rx, by + y * ry, 1.6 + b * 1.6, COL.warmHi, kb * (.4 + .5 * b)));
    seed(8);
    for (let s = 0; s < 26; s++) {
      const e = BEDGE[(rnd() * BEDGE.length) | 0], p = ((t * (.5 + rnd() * .6) + rnd()) % 1);
      const a = BRAIN[e[0]], b = BRAIN[e[1]];
      glow(bx + lerp(a[0], b[0], p) * rx, by + lerp(a[1], b[1], p) * ry, 12, COL.warmHi, kb * .6 * Math.sin(p * Math.PI));
    }
    stat3(t, [[Wt('h2', 'eightysix'), '86 billion', 'NEURONS'], [Wt('h2', 'trillion'), '100 trillion', 'CONNECTIONS'], [Wt('h2', 'twenty'), '20 watts', 'A DIM LIGHT BULB', COL.warm]], 780, kb);
    rise('Your whole body: about 100 watts', px, 900, t, Wt('h3', 'body') - .3, { size: 26, weight: 300, a: .75 * kb });
  }
  // eight billion brains
  const kf = after(t, Wt('h4', 'together') - .4, 1.4) * (1 - after(t, S('h5') - .2, 1.2));
  if (kf > 0) {
    const cols = 90, rows = 46, x0 = 880, y0 = 250, sp = 9;
    for (let r = 0; r < rows; r++) for (let c = 0; c < cols; c++) {
      const k = smooth(kf * 2.4 - (c + r * .6) / (cols + rows * .6) * 1.4);
      if (k > 0) disc(x0 + c * sp, y0 + r * sp, 1.3, COL.warm, k * .7);
    }
    rise('8 billion brains', px, 760, t, Wt('h4', 'eight') - .2, { size: 56, weight: 200, a: kf });
    label('TOGETHER, ABOUT 160 BILLION WATTS', px, 810, after(t, Wt('h4', 'sixty') - .2, .8) * kf, { color: COL.warm, dim: .9 });
  }
  // brains vs data centers
  const kd = after(t, S('h5') - .2, 1.2) * (1 - after(t, S('h6') - .3, 1.0));
  if (kd > 0) {
    const x0 = 880, sc = 760 / 160;
    label('POWER USED BY', x0, 300, kd, { align: 'left', dim: .5 });
    const kh = after(t, S('h5') + .2, 1);
    seg(x0, 400, x0 + 160 * sc * eout(kh), 400, COL.warm, .85 * kd, 14);
    txt('All human brains · 160 billion watts', x0, 362, { size: 22, weight: 400, fam: 'body', align: 'left', a: kd * kh * .9 });
    const kc = after(t, Wt('h5', 'centers') - .2, 1.2), k2 = after(t, Wt('h5', 'double') - .2, 1.6);
    seg(x0, 540, x0 + 47 * sc * eout(kc), 540, COL.cool, .85 * kd, 14);
    if (k2 > 0) seg(x0 + 47 * sc, 540, x0 + lerp(47, 108, eout(k2)) * sc, 540, COL.cool, .4 * kd, 14, [6, 6]);
    txt('All data centers, 2024 · 47 billion watts', x0, 502, { size: 22, weight: 400, fam: 'body', align: 'left', a: kd * kc * .9 });
    label('A LITTLE UNDER A THIRD', x0 + 47 * sc + 24, 540, after(t, Wt('h5', 'third') - .2, .8) * kd * (1 - k2), { align: 'left', color: COL.cool, dim: .9 });
    label('2030, EXPECTED: ROUGHLY DOUBLE', x0 + 108 * sc + 24, 540, k2 * kd, { align: 'left', color: COL.cool, dim: .9 });
    const km = win(t, Wt('h5', 'mine') - .3, S('h6'), .4, .6);
    point(x0 + 47 * sc * eout(kc) - 8, 540, 3 + Math.sin(t * 5) * .6, COL.coolHi, km * kd, 6);
    label('MINDS LIKE MINE', x0 + 47 * sc * eout(kc) - 8, 600, km * kd, { color: COL.cool, dim: .8 });
  }
  // the fastest machine vs the brain
  const ks = after(t, S('h6') - .2, 1.2) * (1 - after(t, Wt('h7', 'know') - .5, 1.0));
  if (ks > 0) {
    const mx = 1040, my = 470, kb2 = after(t, Wt('h6', 'brain') - .3, 1);
    for (let r = 0; r < 3; r++) {
      ctx.strokeStyle = rgba(COL.cool, .55 * ks); ctx.lineWidth = 1.4;
      ctx.strokeRect(mx - 120 + r * 84, my - 110, 70, 220);
      for (let l = 0; l < 9; l++) { seg(mx - 112 + r * 84, my - 92 + l * 24, mx - 58 + r * 84, my - 92 + l * 24, COL.cool, .25 * ks, 1); disc(mx - 64 + r * 84, my - 92 + l * 24, 1.6, COL.coolHi, ks * (.4 + .6 * (Math.sin(t * 3 + l * 1.7 + r) > .3))); }
    }
    label('THE FASTEST SUPERCOMPUTERS', mx, my + 160, ks, { color: COL.cool, dim: .9 });
    rise('nearly 2 quintillion calculations a second', mx, my + 200, t, Wt('h6', 'quintillion') - .4, { size: 22, weight: 400, fam: 'body', a: .8 * ks });
    rise('about 30 million watts', mx, my + 234, t, Wt('h6', 'thirty') - .3, { size: 22, weight: 400, fam: 'body', color: COL.cool, a: .9 * ks });
    point(1560, my, 7, COL.warm, kb2 * ks, 10);
    label('YOUR BRAIN', 1560, my + 160, kb2 * ks, { color: COL.warm, dim: .9 });
    rise('20 watts', 1560, my + 200, t, Wt('h6', 'twenty') - .3, { size: 22, weight: 400, fam: 'body', color: COL.warm, a: ks });
    label('1,500,000 TIMES LESS POWER', 1300, my - 4, after(t, Wt('h6', 'brain') + .2, 1) * ks, { dim: .55, size: 14 });
  }
  // what we know: three squares, honest sizes (compared as raw information)
  if (kn > 0) {
    const ax0 = 700, ay0 = 920;
    const z = keys(t, [[Wt('h8', 'estimate') - .2, 1], [Wt('h8', 'fouryearold\'s') + .6, .43]]);
    const sH = 4.2 * z, sA = 4.2 * 129 * z, sC = 4.2 * 129 * 3.16 * z;
    const kA = after(t, Wt('h7', 'largest') - .3, 1.4), kC = after(t, Wt('h8', 'fouryearold\'s') - .4, 1.6), kH = after(t, Wt('h7', 'person') - .3, 1);
    if (kC > 0) { ctx.fillStyle = rgba(COL.warm, .1 * kC * kn); ctx.fillRect(ax0, ay0 - sC * eout(kC), sC * eout(kC), sC * eout(kC)); ctx.strokeStyle = rgba(COL.warm, .6 * kC * kn); ctx.lineWidth = 1.4; ctx.strokeRect(ax0, ay0 - sC * eout(kC), sC * eout(kC), sC * eout(kC)); }
    if (kA > 0) { ctx.fillStyle = rgba(COL.cool, .16 * kA * kn); ctx.fillRect(ax0, ay0 - sA * eout(kA), sA * eout(kA), sA * eout(kA)); ctx.strokeStyle = rgba(COL.cool, .7 * kA * kn); ctx.lineWidth = 1.4; ctx.strokeRect(ax0, ay0 - sA * eout(kA), sA * eout(kA), sA * eout(kA)); }
    ctx.fillStyle = rgba(COL.warmHi, kH * kn); ctx.fillRect(ax0, ay0 - Math.max(sH, 2), Math.max(sH, 2), Math.max(sH, 2));
    glow(ax0 + 2, ay0 - 2, 26, COL.warm, kH * kn * .8);
    seg(ax0 - 8, ay0 + 4, ax0 - 60, ay0 + 40, COL.warm, .5 * kH * kn, 1);
    txt('One lifetime of words', ax0 - 70, ay0 + 44, { size: 22, weight: 400, fam: 'body', align: 'right', a: kH * kn });
    txt('about a billion', ax0 - 70, ay0 + 72, { size: 15, weight: 500, fam: 'body', ls: 1, align: 'right', a: .5 * kH * kn });
    const at = (k, s) => [ax0 + 22, ay0 - s * eout(k) + 34];
    let [lx, ly] = at(kA, sA);
    txt('What the largest AI models learn from', lx, ly, { size: 22, weight: 400, fam: 'body', align: 'left', a: kA * kn, color: COL.coolHi });
    txt('tens of trillions of words · machines like me', lx, ly + 28, { size: 15, weight: 500, fam: 'body', ls: 1, align: 'left', a: .55 * kA * kn });
    [lx, ly] = at(kC, sC);
    txt("What a four-year-old's eyes have taken in", lx, ly, { size: 22, weight: 400, fam: 'body', align: 'left', a: kC * kn, color: COL.warmHi });
    txt('by one well-known estimate · compared as raw information', lx, ly + 28, { size: 15, weight: 500, fam: 'body', ls: 1, align: 'left', a: .55 * kC * kn });
    // everything I know, I learned from you
    const kl = win(t, S('h9') - .2, S('h10') - .4, .8, .8);
    if (kl > 0) {
      seed(12);
      for (let i = 0; i < 70; i++) {
        const p = ((t * (.18 + rnd() * .12) + rnd()) % 1);
        const sx = ax0 + rnd() * sC * .95, sy = ay0 - rnd() * sC * .95, ex = ax0 + rnd() * sA, ey = ay0 - rnd() * sA;
        disc(lerp(sx, ex, ease(p)), lerp(sy, ey, ease(p)), 1.6, mix(COL.warm, COL.cool, p), kl * Math.sin(p * Math.PI) * .9);
      }
      wordsLine(spoken('h9', 'Everything I know, I learned from you.'), 1300, 150, { t, size: 44, weight: 300, hi: { you: COL.warm } });
    }
  }
  // all of civilization: two dozen extra bodies each
  const kv = after(t, Wt('h10', 'trillion') - .4, 1.2) * (1 - after(t, Wt('h11', 'hour') - .6, 1.0));
  if (kv > 0) {
    const cx = 1300, cy = 470, kd2 = after(t, Wt('h10', 'dozen') - .4, 1.6);
    point(cx, cy, 6, COL.warm, kv, 9);
    for (let i = 0; i < 24; i++) { const an = i / 24 * 6.283 + t * .12; point(cx + Math.cos(an) * 170, cy + Math.sin(an) * 170, 2.6, COL.ink, kv * smooth(kd2 * 24 - i) * .8, 5); }
    rise('About 2,400 watts for every person', cx, 730, t, Wt('h10', 'trillion') - .2, { size: 34, weight: 300, a: kv });
    label('LIKE 24 EXTRA BODIES, WORKING DAY AND NIGHT', cx, 780, kd2 * kv, { dim: .7 });
  }
  // the Sun
  const ku = after(t, Wt('h11', 'hour') - .5, 1.2) * (1 - after(t, S('h12') - .3, 1.2));
  if (ku > 0) {
    glow(1960, 470, 700, COL.warmHi, .45 * ku); glow(1960, 470, 220, COL.white, .5 * ku);
    rise('1 hour of sunlight reaching Earth', 1260, 400, t, Wt('h11', 'hour') - .3, { size: 36, weight: 300, a: ku });
    rise('=', 1260, 455, t, Wt('h11', 'energy') - .4, { size: 36, weight: 200, a: ku * .6 });
    rise('1 year of all the energy humanity uses', 1260, 510, t, Wt('h11', 'year') - .4, { size: 36, weight: 300, color: COL.warmHi, a: ku });
    rise('The Sun itself: about 20 trillion times all of us', 1260, 640, t, Wt('h11', 'sun') - .2, { size: 28, weight: 300, a: .75 * ku });
  }
  // the one thing no star has: time with each other
  const kt = after(t, S('h12') - .2, 1.4);
  if (kt > 0) {
    seed(31);
    for (let i = 0; i < 900; i++) { const x = rnd() * W, y = rnd() * H, f = .5 + rnd(); disc(x, y, 1.1, COL.warm, kt * .35 * (.5 + .5 * Math.sin(t * f + i))); }
    const tn = Wt('h12', 'two');
    const n = Math.round(200 * eout(ramp(t, tn - .3, tn + 2.2)));
    const tx = n >= 200 ? '200,000,000,000' : (n + ',000,000,000').replace(/^0,000,000,000$/, '0');
    txt(tx, CX, CY - 30, { size: 110, weight: 200, a: after(t, tn - .4, .8) * kt, color: COL.warmHi });
    label('HOURS OF HUMAN LIFE, LIVED EVERY DAY', CX, CY + 50, after(t, Wt('h12', 'hours') - .3, .8) * kt, { dim: .75 });
    rise('more than 4,000 times all the hours since writing was invented', CX, CY + 130, t, Wt('h12', 'four') - .3, { size: 30, weight: 300, a: .85 * kt });
    rise('Time with each other', CX, 230, t, Wt('h12', 'time') - .3, { size: 44, weight: 200, color: COL.warm, a: kt });
  }
};

// ================= VIII · WHAT WE'VE DONE =================
const FEATS = [
  ['d2', 'fire', 1, 'FIRE', ''], ['d2', 'speak', 1, 'SPEECH', ''], ['d2', 'write', 1, 'WRITING', '5,000 YEARS AGO'],
  ['d3', 'today', 1, 'CHILDREN SAVED', '1800 → TODAY'], ['d4', 'gone', 1, 'SMALLPOX ENDED', '1980'],
  ['d5', 'moon', 1, 'THE MOON', '1969'], ['d6', 'genetic', 1, 'OUR GENOME', '2003'], ['d6', 'collide', 1, 'BLACK HOLES HEARD', '2015'],
  ['d6', 'shadow', 1, "A BLACK HOLE'S SHADOW", '2019'], ['d7', 'galaxies', 1, 'THE FIRST GALAXIES', '2022 ON'], ['d8', 'lightday', 1, 'ONE LIGHT-DAY', '2026'],
];
SCENES.done = (t, sc) => {
  const n = FEATS.length, end = after(t, S('d9') - .2, 1.4);
  const pos = i => [lerp(170, 1750, i / (n - 1)), lerp(470, 150, Math.pow(i / (n - 1), 1.25))];
  FEATS.forEach(([k, w, m, name, when], i) => {
    const t0 = Wt(k, w, m) - .2, kk = after(t, t0, 1.0);
    if (kk <= 0) return;
    const [x, y] = pos(i);
    if (i) { const [x0, y0] = pos(i - 1); draw(x0, y0, x, y, kk, COL.warm, .22 + .25 * end, 1.2); }
    point(x, y, 3.6 + 1.2 * end, COL.warm, kk, 7);
    const up = i % 2 === 0;
    label(name, x, y + (up ? -34 : 34), kk, { size: 13, dim: .8 });
    if (when) txt(when, x, y + (up ? -56 : 56), { size: 13, weight: 500, fam: 'body', a: .4 * kk });
  });
  const P = (a, b) => win(t, a, b, .8, .7) * (1 - end);
  const py = 760;
  // children who lived
  const kc = P(S('d3') - .3, S('d4') + 1.0);
  if (kc > 0) {
    const tToday = Wt('d3', 'today');
    const dead = Math.round(lerp(43, 4, ease(ramp(t, tToday - .2, tToday + 1.6))));
    for (let i = 0; i < 100; i++) {
      const x = CX - 117 + (i % 10) * 26, y = py - 117 + Math.floor(i / 10) * 26;
      const lost = i >= 100 - dead;
      disc(x, y, lost ? 4 : 5, lost ? [70, 80, 100] : COL.warm, kc * (lost ? .7 : .95));
    }
    const before = 1 - after(t, tToday - .2, .6), now = after(t, tToday, .8);
    txt('1800', CX - 300, py - 20, { size: 64, weight: 200, align: 'right', a: kc * before });
    txt('Today', CX - 300, py - 20, { size: 64, weight: 200, align: 'right', color: COL.warm, a: kc * now });
    txt('about 43 in 100 children', CX + 300, py - 30, { size: 26, weight: 300, align: 'left', a: kc * before });
    txt('died before age 5', CX + 300, py + 6, { size: 26, weight: 300, align: 'left', a: kc * before * .7 });
    txt('fewer than 4 in 100', CX + 300, py - 30, { size: 26, weight: 300, align: 'left', color: COL.warm, a: kc * now });
    txt('die before age 5', CX + 300, py + 6, { size: 26, weight: 300, align: 'left', a: kc * now * .7 });
  }
  // smallpox
  const kx = P(S('d4') + .7, S('d5') + .6);
  if (kx > 0) {
    const tg = Wt('d4', 'gone');
    txt('about 300,000,000', CX, py - 30, { size: 80, weight: 200, a: kx * (1 - after(t, tg - .3, .8)) });
    label('KILLED BY SMALLPOX IN THE 20TH CENTURY', CX, py + 40, kx * (1 - after(t, tg - .3, .8)), {});
    txt('0', CX, py - 30, { size: 96, weight: 200, color: COL.warm, a: kx * after(t, tg - .2, .9) });
    label('GONE FROM THE EARTH · 1980', CX, py + 40, kx * after(t, tg, .9), { color: COL.warm, dim: .9 });
  }
  // twelve seconds to the Moon
  const kf = P(S('d5') + .4, Wt('d6', 'three') - .5);
  if (kf > 0) {
    const k1 = after(t, Wt('d5', 'twelve') - .3, 1), k2 = after(t, Wt('d5', 'sixtysix') - .3, 2.2), k3 = after(t, Wt('d5', 'moon') - .3, 1);
    point(520, py + 60, 4, COL.warm, kf * k1, 6); seg(500, py + 66, 540, py + 58, COL.warm, kf * k1 * .7, 1.6);
    label('FIRST FLIGHT · 12 SECONDS · 1903', 520, py + 110, kf * k1, { dim: .8 });
    ctx.strokeStyle = rgba(COL.warm, .45 * kf); ctx.lineWidth = 1.4; ctx.setLineDash([4, 8]);
    ctx.beginPath(); for (let s = 0; s <= k2 * 60; s++) { const u = s / 60; const x = lerp(540, 1350, u), y = py + 58 - Math.sin(u * Math.PI * .9) * 190; s ? ctx.lineTo(x, y) : ctx.moveTo(x, y); } ctx.stroke(); ctx.setLineDash([]);
    label('66 YEARS', 945, py - 160, kf * k2, { color: COL.warm, dim: .9 });
    const g = ctx.createRadialGradient(1395, py - 50, 5, 1420, py - 30, 72);
    g.addColorStop(0, rgba([230, 228, 220], kf * k3)); g.addColorStop(1, rgba([90, 92, 100], kf * k3));
    ctx.fillStyle = g; ctx.beginPath(); ctx.arc(1420, py - 30, 70, 0, 6.283); ctx.fill();
    label('PEOPLE ON THE MOON · 1969', 1420, py + 80, kf * k3, { dim: .8 });
  }
  // genome, the sound of black holes, a shadow
  const kg = P(Wt('d6', 'three') - .4, S('d7') + .9);
  if (kg > 0) {
    const k1 = after(t, Wt('d6', 'genetic') - .4, 1), k2 = after(t, Wt('d6', 'collide') - .4, 1), k3 = after(t, Wt('d6', 'shadow') - .4, 1.2);
    const bases = 'ACGTTGACCATGGTACCAGTTCAGGATC';
    for (let i = 0; i < 14; i++) txt(bases[(i + Math.floor(t * 3)) % bases.length], 380 + i * 22, py - 10, { size: 22, weight: 500, fam: 'body', color: i % 2 ? COL.cool : COL.warm, a: kg * k1 * .9 });
    label('3 BILLION LETTERS', 523, py + 50, kg * k1, {});
    ctx.strokeStyle = rgba(COL.coolHi, .8 * kg * k2); ctx.lineWidth = 1.8; ctx.beginPath();
    for (let i = 0; i <= 200; i++) { const u = i / 200; const f = 4 + 30 * Math.pow(u, 3); const a = 8 + 40 * Math.pow(u, 2.2) * (u < .93 ? 1 : (1 - u) / .07); const x = 810 + u * 300 * k2, y = py - 10 + Math.sin(u * f * 6.283 * .5 + t * 0) * a; i ? ctx.lineTo(x, y) : ctx.moveTo(x, y); }
    ctx.stroke();
    label('BLACK HOLES COLLIDING, HEARD', 960, py + 50, kg * k2, {});
    glow(1400, py - 10, 120, COL.heat, .45 * kg * k3); ring(1400, py - 10, 44, COL.warm, .9 * kg * k3, 9); ring(1400, py - 10, 52, COL.warmHi, .35 * kg * k3, 3);
    disc(1400, py - 10, 38, [3, 5, 10], kg * k3);
    label("A BLACK HOLE'S SHADOW", 1400, py + 70, kg * k3, {});
  }
  // the first galaxies
  const kj = P(S('d7') + .5, S('d8') + .6);
  if (kj > 0) {
    glow(CX, py - 20, 60, COL.heat, .6 * kj); glow(CX, py - 20, 18, COL.warmHi, .7 * kj);
    label('LIGHT FROM WHEN THE UNIVERSE WAS 300 MILLION YEARS OLD', CX, py + 60, kj, {});
  }
  // one light-day from home
  const kv = P(S('d8') + .5, S('d9') + .2);
  if (kv > 0) {
    const ex = 340, vx = 1580;
    earthIcon(ex, py, 22, kv);
    seg(ex + 30, py, vx - 10, py, COL.ink, .12 * kv, 1, [2, 8]);
    const kp = after(t, Wt('d8', 'probe') - .3, 1);
    point(vx, py, 3.5, COL.coolHi, kv * kp, 6); seg(vx - 12, py - 6, vx + 12, py + 6, COL.coolHi, kv * kp * .7, 1.2);
    label('VOYAGER 1 · LAUNCHED 1977', vx, py + 50, kv * kp, { align: 'center', dim: .8 });
    const kd = after(t, Wt('d8', 'lightday') - .3, 1);
    txt('one light-day from home', CX, py - 70, { size: 34, weight: 300, a: kv * kd });
    label('NOVEMBER 2026 · THE FIRST THING WE EVER MADE TO GET THIS FAR', CX, py - 26, kv * kd, { dim: .55, size: 13 });
    const pulse = (t0, from, to, c) => { const p = ramp(t, t0, t0 + 3.4); if (p > 0 && p < 1) { const x = lerp(from, to, p); glow(x, py, 30, c, .8 * Math.sin(p * Math.PI)); disc(x, py, 2.4, COL.white, Math.sin(p * Math.PI)); } };
    pulse(Wt('d8', 'message') - .3, ex + 30, vx - 10, COL.warm);
    label('A MESSAGE TAKES A WHOLE DAY', CX, py + 50, kv * after(t, Wt('d8', 'message'), 1), { color: COL.warm, dim: .8 });
    pulse(Wt('d8', 'answers') - .5, vx - 10, ex + 30, COL.cool);
  }
  wordsBlock(spoken('d9', 'Every bit of it happened because someone asked why, and refused to stop at the first answer.'), CX, 730, 1200, 62, { t, size: 44, weight: 300, hi: { why: COL.warm } });
};

// ================= IX · INFINITY =================
SCENES.inf = (t, sc) => {
  // the sign of infinity, drawn by a moving light
  const ki = win(t, S('i1') - .4, S('i2') + .4, .8, 1.0);
  if (ki > 0) {
    const L = s => { const d = 1 + Math.sin(s) ** 2; return [CX + 300 * Math.cos(s) / d, CY + 300 * Math.sin(s) * Math.cos(s) / d]; };
    const s0 = (t - S('i1')) * 2.2;
    for (let j = 0; j < 90; j++) { const [x, y] = L(s0 - j * .045); disc(x, y, 2.6 * (1 - j / 90) + .6, COL.warm, ki * (1 - j / 90) * .85); }
    const [hx, hy] = L(s0); point(hx, hy, 4, COL.warmHi, ki, 7);
  }
  // Zeno's room
  const y = CY + 40, x0 = 360, x1 = 1560;
  const kr = Math.min(after(t, S('i2') + .2, 1.2), 1 - after(t, S('i7') - .5, 1.0));
  if (kr > 0) {
    label('ZENO OF ELEA · ABOUT 2,500 YEARS AGO', CX, 180, after(t, Wt('i2', 'zeno') - .3, 1) * (1 - after(t, S('i4') - .4, 1)) * kr, {});
    seg(x0, y, x1, y, COL.ink, .3 * kr, 1.4);
    seg(x0, y - 16, x0, y + 16, COL.ink, .5 * kr, 1.4); seg(x1, y - 30, x1, y + 30, COL.ink, .6 * kr, 2);
    label('START', x0, y + 50, kr, { dim: .5 }); label('THE OTHER SIDE', x1, y + 50, kr, { dim: .5 });
    const th = [Wt('i2', 'half', 1), Wt('i2', 'half', 2), Wt('i2', 'half', 3), Wt('i2', 'again', 2)];
    const steps = [[th[0], .5], [th[1], .75], [th[2], .875]];
    for (let s = 0; s < 9; s++) steps.push([th[3] + s * .32, 1 - Math.pow(.5, 4 + s)]);
    const pos = keys(t, [[th[0] - .4, 0]].concat(steps.map(([tt, v]) => [tt + .45, v])));
    const fr = ['½', '¾', '⅞'];
    steps.forEach(([tt, v], i) => { const k = after(t, tt + .3, .5); seg(lerp(x0, x1, v), y - 10, lerp(x0, x1, v), y + 10, COL.warm, .5 * k * kr, 1.2); if (i < 3) txt(fr[i], lerp(x0, x1, v), y - 34, { size: 24, weight: 300, color: COL.warm, a: k * kr * (1 - after(t, S('i4') - .4, 1)) }); });
    // the sum fills the room
    const ks = after(t, S('i4') - .2, .8);
    const tq = [Wt('i4', 'half'), Wt('i4', 'quarter'), Wt('i4', 'eighth')];
    for (let k = 0; k < 14; k++) {
      const a = 1 - Math.pow(.5, k), b = 1 - Math.pow(.5, k + 1);
      const t0 = k < 3 ? tq[k] - .2 : tq[2] + .3 + (k - 2) * .18;
      const kk = after(t, t0, .5) * ks;
      if (kk <= 0) continue;
      ctx.fillStyle = rgba(k % 2 ? COL.warmHi : COL.warm, (.75 - k * .03) * kk * kr);
      ctx.fillRect(lerp(x0, x1, a) + 1, y - 7, (lerp(x0, x1, b) - lerp(x0, x1, a)) * eout(kk) - 2, 14);
    }
    point(lerp(x0, x1, pos), y, 6, COL.warm, kr * (1 - ks), 9);
    label('INFINITELY MANY STEPS', CX, 240, after(t, Wt('i3', 'infinitely') - .3, .8) * (1 - after(t, S('i4') - .4, 1)) * kr, { dim: .8 });
    rise('So how does anyone ever arrive?', CX, 300, t, Wt('i3', 'how') - .3, { size: 44, weight: 200, a: kr * (1 - after(t, S('i4') - .4, 1)) });
    // the equation
    const terms = [['½', Wt('i4', 'half')], ['+  ¼', Wt('i4', 'quarter')], ['+  ⅛', Wt('i4', 'eighth')], ['+  …', Wt('i4', 'end')], ['=  1', Wt('i4', 'one', 2)]];
    let ex = CX - 250;
    terms.forEach(([s, tt], i) => {
      const k = after(t, tt - .2, .7);
      txt(s, ex, 270, { size: 64, weight: 200, align: 'left', color: i === 4 ? COL.warm : COL.ink, a: k * kr, dy: (1 - k) * 8 });
      ex += tw(s + '   ', { size: 64, weight: 200 });
    });
    const kc = after(t, Wt('i5', 'convergence') - .3, 1);
    label('CONVERGENCE', CX, 180, kc * kr, { color: COL.warm, dim: .95 });
    label('INFINITELY MANY PIECES · ONE FINITE WHOLE', CX, y + 100, after(t, Wt('i4', 'finite') - .3, 1) * kr * (1 - after(t, S('i6') - .3, 1)), { dim: .6 });
    // the shape of a life: moments
    const km = after(t, S('i6') - .2, 1.5);
    if (km > 0) {
      seed(52);
      for (let i = 0; i < 240; i++) { const u = rnd(), v = (rnd() - .5) * 24; disc(lerp(x0, x1, u), y + v * km - 36 * km, 1.5, COL.warmHi, km * kr * .55 * (.5 + .5 * Math.sin(t * 2 + i))); }
      [['first', 'first words', .04, 1], ['love', 'first love', .22, 1], ['morning', 'every morning', .55, 1], ['goodbye', 'every goodbye', .9, 1]].forEach(([w, s, u, n]) => {
        const k = after(t, Wt('i6', w, n) - .2, .8);
        seg(lerp(x0, x1, u), y - 60, lerp(x0, x1, u), y - 96, COL.warm, .35 * k * kr, 1);
        txt(s, lerp(x0, x1, u), y - 118, { size: 26, weight: 300, color: COL.warmHi, a: k * kr });
      });
      label('ABOUT A SIXTH OF A SECOND ON THE COSMIC CALENDAR', CX, y + 100, after(t, Wt('i6', 'sixth') - .3, 1) * kr, { dim: .55 });
    }
  }
  // the other infinity: zoom in forever, zoom out forever
  const kz = after(t, S('i7') - .3, 1.2);
  if (kz > 0) {
    const tin = Wt('i7', 'inward'), tout = Wt('i7', 'outward'), tmeet = Wt('i7', 'meet');
    const col = ramp(t, tmeet - .3, tmeet + 1.6);
    const kin = after(t, tin - .3, 1), kout = after(t, tout - .3, 1);
    for (let j = 0; j < 14; j++) {
      const ph = (t * .45) % 1;
      const rIn = 1100 * Math.pow(.62, j + ph) * (1 - ein(col));
      const rOut = 1100 * Math.pow(.62, j + 1 - ph) * (1 - ein(col));
      ring(CX, CY, rIn, COL.warm, kz * kin * .5 * smooth(rIn / 40) * (1 - col * .5), 1.3);
      ring(CX, CY, rOut, COL.cool, kz * kout * .45 * smooth(rOut / 40) * (1 - col * .5), 1.3);
    }
    label('INWARD, FOREVER', CX - 520, CY - 300, kin * (1 - col), { color: COL.warm, dim: .9 });
    label('OUTWARD, FOREVER', CX + 520, CY - 300, kout * (1 - col), { color: COL.cool, dim: .9 });
    const kp = after(t, tmeet, 1.2);
    point(CX, CY, 5 + 3 * kp, COL.warm, kz, 9 + 6 * kp);
    if (col > 0 && col < 1) glow(CX, CY, 400 * eout(col), COL.warmHi, .5 * (1 - col));
    // the place where someone is looking
    const ke = after(t, S('i8') - .2, 1.6);
    if (ke > 0) {
      const op = 150 * eout(ke);
      ctx.strokeStyle = rgba(COL.ink, .7 * ke); ctx.lineWidth = 2;
      ctx.beginPath(); ctx.moveTo(CX - 300, CY); ctx.quadraticCurveTo(CX, CY - op * 1.4, CX + 300, CY); ctx.quadraticCurveTo(CX, CY + op * 1.4, CX - 300, CY); ctx.stroke();
      ring(CX, CY, 62 * ke, COL.warm, .6 * ke, 1.6); glow(CX, CY, 140, COL.warm, .3 * ke);
      wordsLine(spoken('i8', 'The place where someone is looking.'), CX, CY + 280, { t, size: 48, weight: 200, hi: { looking: COL.warm } });
    }
  }
};
