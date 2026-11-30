'use strict';
// IV where we are (the powers of ten), V when we are (the cosmic year), VI a life.

// ================= IV · WHERE WE ARE =================
const MW = [];
seed(101);
for (let i = 0; i < 3600; i++) {
  const arm = i % 4, r = Math.pow(rnd(), .75);
  MW.push({ r: r + (rnd() - .5) * .05, th: arm * Math.PI / 2 + r * 4.4 + (rnd() - .5) * .6 * (1.1 - r), b: rnd() });
}
for (let i = 0; i < 900; i++) MW.push({ r: Math.pow(rnd(), 2) * .2, th: rnd() * 6.283, b: rnd() });
const WEB = [];
seed(202);
const WN = [];
for (let i = 0; i < 70; i++) WN.push([rnd() * 2 - 1, rnd() * 2 - 1]);
while (WEB.length < 5200) {
  if (rnd() < .3) { const n = WN[(rnd() * WN.length) | 0]; WEB.push([n[0] + (rnd() - .5) * .07, n[1] + (rnd() - .5) * .07, rnd()]); continue; }
  const a = WN[(rnd() * WN.length) | 0], b = WN[(rnd() * WN.length) | 0];
  if (Math.hypot(a[0] - b[0], a[1] - b[1]) > .5) continue;
  const f = rnd(); WEB.push([lerp(a[0], b[0], f) + (rnd() - .5) * .025, lerp(a[1], b[1], f) + (rnd() - .5) * .025, rnd()]);
}
const NUC = [[0, 0, 0], [.42, .1, 1], [-.38, .2, 0], [.1, -.44, 1], [-.12, .45, 1], [.3, .42, 0], [-.45, -.25, 1], [.36, -.36, 0], [-.1, -.1, 1], [0, .2, 0], [.2, -.1, 1], [-.25, -.45, 0]];
// how visible an object of `px` pixels is: fades in from tiny, out when it overflows the screen
const vis = px => smooth((Math.log10(px) - .8) / .7) * (1 - smooth((Math.log10(px) - 3.35) / .45));
const OBJ = [
  { size: 1.7, name: 'You', note: 'ABOUT 1.7 METERS' },
  { size: 1.2742e7, name: 'Earth', note: '12,742 KILOMETERS ACROSS' },
  { size: 9e12, name: 'The Sun and its planets', note: '9 BILLION KILOMETERS ACROSS' },
  { size: 9.46e20, name: 'Our galaxy, the Milky Way', note: '100,000 LIGHT-YEARS ACROSS' },
  { size: 8.8e26, name: 'Everything we can see', note: '93 BILLION LIGHT-YEARS ACROSS' },
  { size: 2.5e-5, name: 'A cell', note: 'ABOUT 0.025 MILLIMETERS' },
  { size: 2e-9, name: 'A molecule: DNA', note: '2 NANOMETERS WIDE' },
  { size: 1e-10, name: 'An atom', note: 'A TENTH OF A NANOMETER' },
  { size: 5e-15, name: 'Its nucleus', note: '20,000 TIMES SMALLER THAN THE ATOM' },
  { size: 1.6e-34, name: 'The Planck length', note: 'THE SMALLEST LENGTH PHYSICS CAN DESCRIBE · 1.6 × 10⁻³⁵ m' },
];
function spaceZ(t) {
  return keys(t, [
    [S('s2') - 1, .67], [Wt('s3', 'zoom') - .1, .67], [Wt('s3', 'earth') + .25, 7.55], [Wt('s3', 'keep') - .05, 7.55],
    [Wt('s3', 'planets') + .35, 13.05], [Wt('s3', 'then') - .05, 13.05], [Wt('s3', 'galaxy') + .55, 21.05],
    [Wt('s3', 'finally') - .1, 21.05], [Wt('s3', 'edge') + .7, 26.98], [Wt('s4', 'in') - .35, 26.98],
    [Wt('s4', 'cell') + .3, -4.3], [Wt('s4', 'molecule') - .1, -4.3], [Wt('s4', 'molecule') + .5, -7.95],
    [Wt('s4', 'atom') - .1, -7.95], [Wt('s4', 'atom') + .5, -9.6], [Wt('s4', 'nucleus') - .1, -9.6],
    [Wt('s4', 'nucleus') + .55, -13.8], [Wt('s4', 'smallest') - .3, -13.8], [Wt('s4', 'smallest') + 1.1, -34.25],
  ]);
}
function ruler(t, x0, x1, y, a, z, o = {}) {
  const X = v => x0 + (v + 35) / 62 * (x1 - x0);
  const dimL = o.dim ? o.dim(X) : () => 1;
  seg(x0, y, x1, y, COL.ink, .3 * a, 1.2);
  for (let v = -35; v <= 27; v++) {
    const big = v % 5 === 0, d = dimL(X(v));
    seg(X(v), y - (big ? 9 : 4), X(v), y + (big ? 9 : 4), COL.ink, (big ? .35 : .16) * a * d, 1);
    if (big && v < 27) txt(pow10(v), X(v), y + 28, { size: 13, weight: 500, fam: 'body', a: .38 * a * d });
  }
  return X;
}
SCENES.space = (t, sc) => {
  const z = spaceZ(t), ppm = 1000 / Math.pow(10, z);
  const over = after(t, S('s5') - .6, 1.4);          // the overview takes over from the zoom
  const view = 1 - over;
  sky(t, GA * .9 * view * smooth((z - 8) / 4) * (1 - smooth((z - 22) / 3)), { zoom: 1 + Math.max(0, z - 8) * .02 });
  if (view > 0) {
    // the zoom view, always centred on you
    const v = OBJ.map(o => vis(o.size * ppm) * view);
    // you: a bracket of your height
    if (v[0] > 0) {
      const h = 1.7 * ppm;
      seg(CX + 70, CY - h / 2, CX + 70, CY + h / 2, COL.warm, .5 * v[0], 1.4);
      seg(CX + 62, CY - h / 2, CX + 78, CY - h / 2, COL.warm, .5 * v[0], 1.4); seg(CX + 62, CY + h / 2, CX + 78, CY + h / 2, COL.warm, .5 * v[0], 1.4);
      seg(CX - 400, CY + .85 * ppm, CX + 400, CY + .85 * ppm, COL.ink, .14 * v[0], 1);
    }
    // Earth, with you standing on top
    const er = 6.371e6 * ppm;
    if (er < 3e5 && v[1] > 0) earthIcon(CX, CY + er, er, v[1]);
    // the Sun's family
    if (v[2] > 0) {
      const sx = CX - 1.496e11 * ppm, AU = [.387, .723, 1, 1.524, 5.2, 9.58, 19.2, 30.1], AN = [2.1, 4.0, 0, 3.3, 1.0, 5.3, 2.6, 4.4], SZ = [1.6, 2.2, 2.4, 1.9, 4, 3.6, 2.8, 2.8];
      AU.forEach((r, i) => {
        ring(sx, CY, r * 1.496e11 * ppm, COL.ink, .2 * v[2], 1);
        const px = sx + Math.cos(AN[i]) * r * 1.496e11 * ppm, py = CY + Math.sin(AN[i]) * r * 1.496e11 * ppm;
        if (i !== 2) disc(px, py, SZ[i], COL.ink, .7 * v[2]);
      });
      glow(sx, CY, 60, COL.warmHi, .8 * v[2]); disc(sx, CY, 5, COL.white, v[2]);
    }
    // the galaxy, with us out in one arm
    if (v[3] > 0) {
      const R = 4.73e20 * ppm, ph = -2.5, sq = .58;
      const gx = CX - Math.cos(ph) * .55 * R, gy = CY - Math.sin(ph) * .55 * R * sq;
      const rot = t * .004;
      glow(gx, gy, R * .55, COL.warmHi, .35 * v[3]);
      for (const s of MW) {
        const x = gx + Math.cos(s.th + rot) * s.r * R, y = gy + Math.sin(s.th + rot) * s.r * R * sq;
        if (x < 0 || x > W || y < 0 || y > H) continue;
        disc(x, y, .7 + s.b * .9, s.r < .22 ? COL.warmHi : mix(COL.coolHi, COL.ink, s.b), v[3] * (.25 + .5 * s.b));
      }
    }
    // the cosmic web, out to the edge of what we can see
    if (v[4] > 0) {
      const R = 4.4e26 * ppm;
      glow(CX, CY, R * 1.25, COL.heat, .12 * v[4]);
      ring(CX, CY, R, COL.heat, .35 * v[4], 2);
      for (const p of WEB) {
        const x = CX + p[0] * R, y = CY + p[1] * R;
        if (p[0] * p[0] + p[1] * p[1] > 1 || x < 0 || x > W || y < 0 || y > H) continue;
        disc(x, y, .9, mix(COL.coolHi, COL.warmHi, p[2]), v[4] * (.25 + .45 * p[2]));
      }
    }
    // inward: cell, DNA, atom, nucleus, the foam
    if (v[5] > 0) cellIcon(CX, CY, 2.5e-5 * ppm / 2, v[5], mix(COL.warm, COL.ink, .3), t);
    if (v[6] > 0) {
      const amp = 1e-9 * ppm, per = 3.4e-9 * ppm;
      for (let x = 0; x < W; x += 6) {
        const p = (x - CX) / per * 6.283 + t * .6;
        const y1 = CY + Math.sin(p) * amp, y2 = CY + Math.sin(p + 2.4) * amp;
        disc(x, y1, 2.2, COL.cool, v[6] * .9); disc(x, y2, 2.2, COL.warm, v[6] * .9);
        if (x % 24 === 0) seg(x, y1, x, y2, COL.ink, v[6] * .25, 1.2);
      }
    }
    if (v[7] > 0) {
      const r = .5e-10 * ppm;
      glow(CX, CY, r * 1.6, COL.cool, .45 * v[7]);
      for (let i = 0; i < 3; i++) { ctx.save(); ctx.translate(CX, CY); ctx.rotate(i * 1.05 + t * .2); ctx.strokeStyle = rgba(COL.coolHi, .25 * v[7]); ctx.lineWidth = 1.2; ctx.beginPath(); ctx.ellipse(0, 0, r, r * .35, 0, 0, 6.283); ctx.stroke(); ctx.restore(); }
      point(CX, CY, 3, COL.warm, v[7], 4);
    }
    if (v[8] > 0) {
      const r = 2.5e-15 * ppm;
      for (const [nx, ny, p] of NUC) {
        const c = p ? COL.warm : COL.cool, x = CX + nx * r, y = CY + ny * r, rr = r * .36;
        const g = ctx.createRadialGradient(x - rr * .35, y - rr * .35, rr * .1, x, y, rr);
        g.addColorStop(0, rgba(mix(c, COL.white, .5), v[8])); g.addColorStop(1, rgba(mix(c, [0, 0, 0], .55), v[8]));
        ctx.fillStyle = g; ctx.beginPath(); ctx.arc(x, y, rr, 0, 6.283); ctx.fill();
      }
    }
    if (v[9] > 0) {
      seed(5);
      for (let i = 0; i < 80; i++) { const x = rnd() * W + Math.sin(t * .7 + i) * 30, y = rnd() * H + Math.cos(t * .6 + i) * 30, r = 30 + rnd() * 90, f = .8 + rnd() * 1.6, p = rnd() * 6.3; glow(x, y, r * (.8 + .2 * Math.sin(t * f + p)), rnd() < .5 ? COL.cool : COL.warm, v[9] * .2 * (.5 + .5 * Math.sin(t * f * 1.3 + p))); }
    }
    // you are here
    point(CX, CY, 4.5, COL.warm, view, 7);
    // the caption of whatever fills the screen
    OBJ.forEach((o, i) => {
      const k = v[i] * (i === 0 ? 1 - after(t, Wt('s3', 'zoom'), 1) : 1);
      if (k <= .01) return;
      txt(o.name, 120, 880, { size: 44, weight: 200, align: 'left', a: k });
      label(o.note, 122, 930, k, { align: 'left' });
    });
  }
  // the ruler of all scales
  const ry = lerp(1000, CY + 120, ease(over)), rx0 = lerp(560, 160, ease(over)), rx1 = lerp(1560, 1760, ease(over));
  const rA = after(t, S('s2') - .3, 1.2);
  const tMid = Wt('s6', 'middle'), tEgg = Wt('s7', 'egg'), tBegan = Wt('s8', 'began');
  const dimSides = after(t, tBegan - 1.2, 2.2);
  const X = ruler(t, rx0, rx1, ry, rA, z, { dim: X => x => 1 - .7 * dimSides * smooth((Math.abs(x - X(-3.93)) - 120) / 380) });
  if (view > 0) {
    const mx = X(clamp(Math.log10(1.92 * Math.pow(10, z)), -35, 27));
    ctx.fillStyle = rgba(COL.warm, rA * view);
    ctx.beginPath(); ctx.moveTo(mx, ry - 14); ctx.lineTo(mx - 6, ry - 24); ctx.lineTo(mx + 6, ry - 24); ctx.fill();
    txt('≈ ' + pow10(Math.round(Math.log10(1.92 * Math.pow(10, z)))) + ' m', mx, ry - 44, { size: 18, weight: 500, fam: 'body', color: COL.warm, a: rA * view * .9 });
  }
  if (over > 0) {
    const icons = [[-34.8, 'Planck length'], [-14.3, 'nucleus'], [-10, 'atom'], [-8.7, 'DNA'], [.23, 'you'], [7.1, 'Earth'], [12.95, 'planets'], [20.98, 'galaxy'], [26.94, 'all we can see']];
    icons.forEach(([v, n], i) => {
      const d = 1 - .7 * dimSides * smooth((Math.abs(X(v) - X(-3.93)) - 120) / 380);
      const up = i % 2 === 0, y = ry + (up ? -60 : 66);
      point(X(v), ry, 3, n === 'you' ? COL.warm : COL.ink, over * d * .9, 4);
      seg(X(v), ry + (up ? -12 : 12), X(v), y + (up ? 14 : -14), COL.ink, .14 * over * d, 1);
      txt(n, X(v), y, { size: 20, weight: 400, fam: 'body', a: over * d * .8 });
    });
    const t62 = Wt('s5', 'sixtytwo');
    const k62 = after(t, t62 - .3, 1.2);
    seg(X(-34.8), ry - 150, X(26.94), ry - 150, COL.ink, .3 * k62 * (1 - after(t, tMid - .5, 1)), 1.2);
    seg(X(-34.8), ry - 158, X(-34.8), ry - 142, COL.ink, .3 * k62 * (1 - after(t, tMid - .5, 1)), 1.2);
    seg(X(26.94), ry - 158, X(26.94), ry - 142, COL.ink, .3 * k62 * (1 - after(t, tMid - .5, 1)), 1.2);
    txt('62 powers of ten', CX, ry - 196, { size: 46, weight: 200, a: k62 * (1 - after(t, tMid - .5, 1)) });
    label('THE SMALLEST', X(-34.8), ry - 120, k62 * (1 - after(t, tMid - .5, 1)), { align: 'left' });
    label('THE LARGEST', X(26.94), ry - 120, k62 * (1 - after(t, tMid - .5, 1)), { align: 'right' });
    // the middle, and the cell we began as
    const km = after(t, tMid - .3, 1.2), xm = X(-3.93);
    if (km > 0) {
      seg(xm, ry - 10, xm, ry - 10 - 190 * km, COL.warm, .55 * km, 1.4);
      label('THE MIDDLE', xm, ry + 120, km, { color: COL.warm, dim: .95 });
      txt('about 0.1 mm', xm, ry + 152, { size: 22, weight: 400, fam: 'body', color: COL.warm, a: km * .8 });
    }
    const ke = after(t, tEgg - .4, 1.6);
    if (ke > 0) {
      const ey = ry - 270, er = 52 * (.85 + .15 * ke);
      glow(xm, ey, er * 3, COL.warm, .35 * ke);
      ring(xm, ey, er, COL.warmHi, .75 * ke, 1.8);
      disc(xm, ey, er, COL.warm, .08 * ke);
      seed(61);
      for (let i = 0; i < 46; i++) { const an = rnd() * 6.283, d = er + 8 + rnd() * 16; disc(xm + Math.cos(an + t * .03) * d, ey + Math.sin(an + t * .03) * d, 1.6 + rnd() * 1.6, COL.warmHi, .5 * ke); }
      disc(xm + er * .2, ey - er * .1, er * .22, COL.warmHi, .25 * ke);
      label('A HUMAN EGG CELL', xm + er + 60, ey - 14, ke, { align: 'left', color: COL.warm, dim: .95 });
      txt('the cell every one of us began as', xm + er + 60, ey + 18, { size: 24, weight: 300, align: 'left', a: ke * .85 });
    }
    wordsLine(spoken('s8', 'We began in the middle of it.'), CX, 190, { t, size: 54, weight: 200, hi: { middle: COL.warm } });
  }
};

// ================= V · WHEN WE ARE =================
SCENES.time = (t, sc) => {
  const tBB = Wt('t2', 'big'), tSun = Wt('t3', 'sun'), tLife = Wt('t3', 'life'), tDino = Wt('t3', 'dinosaurs');
  const tHum = Wt('t4', 'humans'), tWrit = Wt('t4', 'written'), tOne = Wt('t5', 'life');
  const stack = ease((t - tHum + .4) / 1.6);
  const R = lerp(300, 150, stack), rx = lerp(CX, 300, stack), ry = lerp(CY + 10, CY + 10, stack);
  const kR = after(t, S('t2') - .2, 2.2);
  const ang = f => -Math.PI / 2 + f * Math.PI * 2;
  // the year
  ctx.strokeStyle = rgba(COL.ink, .3 * kR); ctx.lineWidth = 1.4;
  ctx.beginPath(); ctx.arc(rx, ry, R, ang(0), ang(kR)); ctx.stroke();
  'JFMAMJJASOND'.split('').forEach((m, i) => {
    const a0 = ang(i / 12), am = ang((i + .5) / 12);
    seg(rx + Math.cos(a0) * (R - 8), ry + Math.sin(a0) * (R - 8), rx + Math.cos(a0) * (R + 8), ry + Math.sin(a0) * (R + 8), COL.ink, .3 * kR, 1);
    txt(m, rx + Math.cos(am) * (R + 30), ry + Math.sin(am) * (R + 30), { size: lerp(18, 13, stack), weight: 500, fam: 'body', a: .45 * kR * smooth(kR * 12 - i) });
  });
  const f = keys(t, [[tBB, 0], [tSun - .3, 0], [tSun + .5, .6667], [tLife - .2, .6667], [tLife + .5, .7247], [tDino - .3, .7247], [tDino + .7, .9834], [tHum - .2, .9834], [tHum + .6, 1]]);
  if (t > tBB - .2) {
    ctx.strokeStyle = rgba(COL.warm, .55); ctx.lineWidth = 2.4;
    ctx.beginPath(); ctx.arc(rx, ry, R, ang(0), ang(Math.max(f, .0001))); ctx.stroke();
    point(rx + Math.cos(ang(f)) * R, ry + Math.sin(ang(f)) * R, 4, COL.warm, after(t, tBB - .2, .5), 6);
  }
  const fl = ramp(t, tBB - .1, tBB + 2.2);
  if (fl > 0 && fl < 1) { glow(rx, ry - R, 260 * eout(fl), COL.white, (1 - fl) * .8); ring(rx, ry - R, 200 * eout(fl), COL.coolHi, (1 - fl) * .5, 1.5); }
  const ev = [[0, tBB, 'BIG BANG', 'JAN 1'], [.6667, tSun, 'THE SUN', 'SEP 1'], [.7247, tLife, 'LIFE', 'SEP 21'], [.9834, tDino, 'DINOSAURS', 'DEC 25']];
  ev.forEach(([fr, t0, n, d], i) => {
    const k = after(t, t0 + (i ? .3 : 0), .8) * (1 - stack * .6);
    const a = ang(fr), px = rx + Math.cos(a) * R, py = ry + Math.sin(a) * R;
    point(px, py, 3.4, i ? COL.ink : COL.white, k, 5);
    const lx = rx + Math.cos(a) * (R + 92) + (i === 0 ? 24 : 0), ly = ry + Math.sin(a) * (R + 92) + (i === 3 ? -26 : 0);
    const al = i === 0 ? 'left' : Math.cos(a) > .1 ? 'left' : 'right';
    label(n, lx, ly - 10, k * (1 - stack), { align: al, dim: .85 });
    txt(d, lx, ly + 16, { size: 18, weight: 400, fam: 'body', align: al, a: .5 * k * (1 - stack) });
  });
  // the last hour, the last minute, the last second
  if (stack > 0) {
    const x0 = 640, x1 = 1760;
    const bars = [
      { y: 300, title: 'DECEMBER 31 · THE LAST HOUR', ends: ['11 PM', 'MIDNIGHT'], t0: tHum },
      { y: 560, title: 'THE LAST MINUTE', ends: ['11:59 PM', 'MIDNIGHT'], t0: tWrit - .6 },
      { y: 820, title: 'THE LAST SECOND', ends: ['', 'MIDNIGHT'], t0: tOne - .6 },
    ];
    const dim = 1 - .75 * after(t, S('t6') + .3, 1.5);
    bars.forEach((b, i) => {
      const k = after(t, b.t0, 1.0);
      if (k <= 0) return;
      seg(x0, b.y, lerp(x0, x1, ease(k)), b.y, COL.ink, .35 * k * dim, 1.4);
      for (let j = 0; j <= 12; j++) seg(lerp(x0, x1, j / 12), b.y - 5, lerp(x0, x1, j / 12), b.y + 5, COL.ink, .2 * k * dim, 1);
      label(b.title, x0, b.y - 42, k * dim, { align: 'left' });
      txt(b.ends[0], x0, b.y + 28, { size: 15, weight: 500, fam: 'body', align: 'left', a: .4 * k * dim });
      txt(b.ends[1], x1, b.y + 28, { size: 15, weight: 500, fam: 'body', align: 'right', a: .4 * k * dim });
      if (i < 2) {   // the callout down to the next bar
        const kn = after(t, bars[i + 1].t0, 1.0);
        const fx = i === 0 ? lerp(x0, x1, 59 / 60) : lerp(x0, x1, 59 / 60);
        seg(fx, b.y + 8, x0, bars[i + 1].y - 60, COL.ink, .12 * kn * dim, 1, [3, 6]);
        seg(x1, b.y + 8, x1, bars[i + 1].y - 60, COL.ink, .12 * kn * dim, 1, [3, 6]);
      }
    });
    // ring to the last hour
    seg(rx + Math.cos(ang(.999)) * R, ry + Math.sin(ang(.999)) * R, x0, 300, COL.ink, .1 * stack, 1, [3, 6]);
    // humans at 11:48 PM
    const kh = after(t, tHum + .6, 1.0);
    const hx = lerp(x0, x1, 48.6 / 60);
    point(hx, 300, 4, COL.warm, kh * dim, 6);
    seg(hx, 300, x1, 300, COL.warm, .6 * kh * dim, 2.4);
    label('HUMANS APPEAR · 11:48 PM', hx, 340, kh * dim, { color: COL.warm, dim: .9 });
    // all of written history: the last 12 seconds
    const kw = after(t, tWrit + .2, 1.0);
    seg(lerp(x0, x1, 48 / 60), 560, x1, 560, COL.warmHi, .75 * kw * dim, 4);
    label('ALL OF WRITTEN HISTORY · THE LAST 12 SECONDS', lerp(x0, x1, 48 / 60), 600, kw * dim, { align: 'center', color: COL.warmHi, dim: .9 });
    // one life: a sixth of a second
    const kl = after(t, tOne + .2, 1.0), hold = 1 + .8 * win(t, Wt('t6', 'hold') - .2, sc.last + 2, .6, 1);
    const lx = lerp(x0, x1, 5 / 6);
    seg(lx, 820, x1, 820, COL.warm, .9 * kl, 5);
    glow(lerp(lx, x1, .5), 820, 120 * hold, COL.warm, .3 * kl * hold);
    label('ONE HUMAN LIFE · ABOUT A SIXTH OF A SECOND', lerp(lx, x1, .5) - 120, 862, kl, { color: COL.warm, dim: .95 });
  }
};

// ================= VI · A LIFE =================
const STAGES = [
  { k: 'l2', w: 'newborn', age: 0, r: 46, name: 'NEWBORN' },
  { k: 'l3', w: 'child', age: 3, r: 112, name: 'SMALL CHILD · 1 TO 5' },
  { k: 'l4', w: 'kid', age: 9, r: 180, name: 'KID · 6 TO 12' },
  { k: 'l5', w: 'teenager', age: 16, r: 250, name: 'TEEN · 13 TO 19' },
  { k: 'l6', w: 'adult', age: 30, r: 320, name: 'ADULT' },
  { k: 'l7', w: 'zoom', age: 38, r: 320, name: 'PARENT' },
  { k: 'l8', w: 'grandparent', age: 66, r: 320, name: 'GRANDPARENT' },
  { k: 'l9', w: 'oldest', age: 92, r: 320, name: 'THE OLDEST · 90 AND UP' },
];
const PEOPLE = [];
seed(303);
for (let i = 0; i < 34; i++) { const an = rnd() * 6.283, d = 90 + Math.pow(rnd(), .7) * 300; PEOPLE.push([Math.cos(an) * d, Math.sin(an) * d * .72, rnd()]); }
SCENES.life = (t, sc) => {
  const cx = CX, cy = CY - 10;
  const st = STAGES.map(s => Wt(s.k, s.w) - .3);
  const cur = st.reduce((c, v, i) => (t >= v ? i : c), -1);
  const chart = after(t, S('l11') - .3, 1.6);           // the life's shape replaces the rings
  const ringsA = 1 - chart;
  const tPeople = Wt('l9', 'oldest');
  const fade9 = 1 - after(t, tPeople, 1.6);
  // the life-line along the bottom
  const lx0 = 360, lx1 = 1560, ly = 975, AX = a => lerp(lx0, lx1, a / 100);
  const kl = after(t, S('l1') + .5, 1.4);
  seg(lx0, ly, lx1, ly, COL.ink, .28 * kl, 1.2);
  for (let a = 0; a <= 100; a += 10) { seg(AX(a), ly - 5, AX(a), ly + 5, COL.ink, .22 * kl, 1); txt(String(a), AX(a), ly + 24, { size: 14, weight: 500, fam: 'body', a: .35 * kl }); }
  label('AGE', lx0 - 30, ly, kl, { align: 'right', size: 13 });
  const age = keys(t, STAGES.map((s, i) => [st[i] + .6, s.age]).concat([[S('l11'), 92]]));
  point(AX(age), ly, 4.5, COL.warm, kl * (cur >= 0 ? 1 : .0) * (1 - chart), 6);
  // the rings of a widening world
  if (ringsA > 0) {
    point(cx, cy, 6, COL.warm, after(t, S('l1') + .3, 1.2) * ringsA, 9);
    STAGES.forEach((s, i) => {
      if (i > 4) return;
      const k = after(t, st[i], 1.4);
      if (k <= 0) return;
      const now = i === Math.min(cur, 4) && cur <= 4;
      ring(cx, cy, s.r * eout(k), now ? COL.warm : COL.ink, (now ? .7 : .16) * k * ringsA * fade9, now ? 2 : 1.2);
      if (now) glow(cx, cy, s.r * 1.3, COL.warm, .07 * ringsA);
    });
    // a face, the first thing in focus
    const kf = after(t, Wt('l2', 'face') - .3, 1.2) * (1 - after(t, st[1], 1.2));
    if (kf > 0) { ring(cx, cy - 46, 13, COL.warmHi, .8 * kf, 1.6); disc(cx - 4.5, cy - 48, 1.6, COL.warmHi, kf); disc(cx + 4.5, cy - 48, 1.6, COL.warmHi, kf); label('20 TO 30 CM', cx + 70, cy, kf, { align: 'left' }); }
    // a million connections a second
    const kc = win(t, Wt('l3', 'connections') - .8, st[2], .8, .8);
    if (kc > 0) {
      seed(17);
      for (let i = 0; i < 60; i++) {
        const a1 = rnd() * 6.28, d1 = rnd() * 100, a2 = a1 + (rnd() - .5) * 1.2, d2 = rnd() * 100;
        const p = ((t * .7 + rnd()) % 1);
        seg(cx + Math.cos(a1) * d1, cy + Math.sin(a1) * d1, cx + Math.cos(a2) * d2, cy + Math.sin(a2) * d2, COL.warmHi, kc * .35 * Math.sin(p * Math.PI), 1);
      }
      label('MORE THAN 1,000,000 NEW CONNECTIONS EVERY SECOND', cx, cy + 150, kc, { color: COL.warmHi, dim: .85 });
    }
    // a street, a school, a best friend
    [['street', 'a street', -2.4], ['school', 'a school', -.75], ['friend', 'a best friend', .9]].forEach(([w, s, an]) => {
      const k = after(t, Wt('l4', w) - .2, .8) * (1 - after(t, st[3], 1.2));
      txt(s, cx + Math.cos(an) * 180, cy + Math.sin(an) * 180, { size: 26, weight: 300, color: COL.warmHi, a: k });
    });
    // a teenager zooms inward and outward at once
    const kt = win(t, Wt('l5', 'inward') - .2, st[4], .5, .8);
    if (kt > 0) for (let j = 0; j < 4; j++) {
      const p = ((t * .35 + j / 4) % 1);
      ring(cx, cy, 250 + p * 90, COL.warm, kt * (1 - p) * .35, 1.2);
      ring(cx, cy, 250 * (1 - p * .8), COL.warm, kt * (1 - p) * .3, 1.2);
    }
    // a parent, a grandparent: the zoom jumps to the next generations
    const kp = after(t, st[5] + .6, 1.4) * fade9, kg = after(t, st[6] + .6, 1.4) * fade9;
    const c1 = [cx + 230, cy + 120], c2 = [cx + 380, cy + 230];
    if (kp > 0) { draw(cx + 8, cy + 6, c1[0] - 6, c1[1] - 4, kp, COL.warm, .35, 1.2); point(c1[0], c1[1], 4.5, COL.warm, kp, 8); ring(c1[0], c1[1], 46 * eout(kp), COL.warm, .5 * kp * (1 - kg * .5), 1.4); }
    if (kg > 0) { draw(c1[0] + 6, c1[1] + 4, c2[0] - 5, c2[1] - 4, kg, COL.warm, .35, 1.2); point(c2[0], c2[1], 3.5, COL.warm, kg, 8); ring(c2[0], c2[1], 36 * eout(kg), COL.warm, .5 * kg, 1.4); }
    // the oldest: it was the people
    const kpp = after(t, tPeople + .3, 2.2) * ringsA;
    PEOPLE.forEach(([x, y, b], i) => {
      const k = kpp * smooth(kpp * 3 - b * 2);
      if (k <= 0) return;
      seg(cx, cy, cx + x, cy + y, COL.warm, .07 * k, 1);
      point(cx + x, cy + y, 2.6 + b * 1.4, COL.warm, k * .9, 6);
    });
  }
  // the words at the top: who's speaking, and their why
  const topY = 212;
  STAGES.forEach((s, i) => {
    const t0 = st[i], t1 = i < STAGES.length - 1 ? st[i + 1] : Wt('l10', 'harvard') - .4;
    const k = win(t, t0, t1, .6, .5);
    label(s.name, CX, 140, k, { color: COL.warm, dim: .9 });
  });
  const Q = [
    ['l2', 'The first zoom level of every human life is a face.', 'l3'],
    ['l3', 'Am I safe? Am I loved?', 'l4'],
    ['l4', 'how does it work, and can I do it?', 'l5'],
    ['l5', 'Who am I? Where do I belong? Do I matter?', 'l6'],
    ['l6', 'What can I build? What am I for?', 'l7'],
    ['l7', 'will they be okay?', 'l8'],
    ['l8', 'what will last after me?', 'l9'],
    ['l9', 'In the end, it was the people.', 'l10'],
  ];
  Q.forEach(([k, s, nxt]) => {
    const out = 1 - after(t, Wt(nxt, STAGES.find(x => x.k === nxt) ? STAGES.find(x => x.k === nxt).w : 'harvard') - .5, .6);
    const p = spoken(k, s);
    p[0].w = p[0].w[0].toUpperCase() + p[0].w.slice(1);
    wordsLine(p, CX, topY, { t, size: 48, weight: 200, a: out, hi: { face: COL.warm, people: COL.warm, loved: COL.warm } });
  });
  // the longest study
  const th = Wt('l10', 'harvard');
  const kh = win(t, th - .3, S('l11') - .2, .8, .8);
  label('HARVARD STUDY OF ADULT DEVELOPMENT · SINCE 1938', CX, 140, kh, { dim: .75 });
  const tm = Wt('l10', 'money'), tf = Wt('l10', 'fame'), tr = Wt('l10', 'relationships');
  const strike = (s, x, t0) => {
    const k = after(t, t0 - .2, .7), w = tw(s, { size: 46, weight: 200 });
    txt(s, x, topY, { size: 46, weight: 200, a: k * kh * .45 });
    seg(x - w / 2 - 6, topY + 2, x - w / 2 - 6 + (w + 12) * after(t, t0 + .5, .6), topY + 2, COL.ink, .6 * kh, 1.6);
  };
  strike('money', CX - 420, tm); strike('fame', CX - 180, tf);
  rise('warm relationships', CX + 250, topY, t, Wt('l10', 'warm') - .2, { size: 46, weight: 300, color: COL.warm, a: kh });
  // the shape of a life: in on a face, out to the world, back in on faces
  if (chart > 0) {
    const pts = [[0, .06], [5, .28], [12, .48], [19, .64], [32, .84], [45, .93], [60, .86], [72, .66], [84, .36], [92, .16]];
    const Y = v => lerp(ly - 40, 300, v);
    const tB = Wt('l11', 'begins'), tWd = Wt('l11', 'world'), tFc = Wt('l11', 'faces');
    const prog = keys(t, [[tB - .3, 0], [tWd + .4, .55], [Wt('l11', 'back') - .2, .55], [tFc + .6, 1]], smooth);
    const fade = 1 - after(t, sc.last + .3, .8);
    ctx.strokeStyle = rgba(COL.warm, .85 * chart * fade); ctx.lineWidth = 2.6; ctx.lineCap = 'round';
    ctx.beginPath();
    const N = 160;
    const curve = u => {   // a Catmull-Rom spline through the points: smooth, no flat spots
      const a = u * 92; let i = 0; while (i < pts.length - 2 && pts[i + 1][0] < a) i++;
      const p0 = pts[Math.max(i - 1, 0)], p1 = pts[i], p2 = pts[i + 1], p3 = pts[Math.min(i + 2, pts.length - 1)];
      const s = (a - p1[0]) / (p2[0] - p1[0]), s2 = s * s, s3 = s2 * s;
      const v = .5 * (2 * p1[1] + (-p0[1] + p2[1]) * s + (2 * p0[1] - 5 * p1[1] + 4 * p2[1] - p3[1]) * s2 + (-p0[1] + 3 * p1[1] - 3 * p2[1] + p3[1]) * s3);
      return [AX(a), Y(v)];
    };
    for (let j = 0; j <= N * prog; j++) { const [x, y] = curve(j / N); j ? ctx.lineTo(x, y) : ctx.moveTo(x, y); }
    ctx.stroke();
    const [hx, hy] = curve(prog); point(hx, hy, 4.5, COL.warm, chart * fade, 7);
    label('A FACE', AX(0), Y(.06) - 36, after(t, tB, .8) * chart * fade, { color: COL.warm });
    label('THE WHOLE WORLD', AX(45), Y(.93) - 40, after(t, tWd, .8) * chart * fade, { color: COL.warm });
    label('FACES', AX(92), Y(.16) - 36, after(t, tFc, .8) * chart * fade, { color: COL.warm });
    // every age, every why
    const ages = [[0, 'NEWBORN'], [3, 'CHILD'], [9, 'KID'], [16, 'TEEN'], [30, 'ADULT'], [38, 'PARENT'], [66, 'GRANDPARENT'], [92, 'OLDEST']];
    const te = Wt('l12', 'every'), tt = Wt('l12', 'true');
    ages.forEach(([a, n], i) => {
      const k = after(t, lerp(te, tt, i / 7) - .2, .6) * fade;
      seg(AX(a), ly - 8, AX(a), ly - 26, COL.ink, .25 * k, 1);
      txt(n, AX(a), ly - 40 - (i % 2) * 22, { size: 13, weight: 600, fam: 'body', ls: 2, a: .6 * k, color: i >= 5 ? COL.warmHi : COL.ink });
    });
    // humanity: in its teens
    const tHu = Wt('l13', 'humanity'), tTeen = Wt('l13', 'teenage');
    const hu = after(t, tHu - .2, 1.0);
    const ha = keys(t, [[tHu, 0], [tTeen + .5, 16]]);
    if (hu > 0) {
      point(AX(ha), ly, 6, COL.cool, hu, 9);
      label('HUMANITY', AX(ha), ly - 120, hu, { color: COL.cool, dim: 1 });
      rise('suddenly powerful', AX(16) + 110, ly - 214, t, Wt('l13', 'powerful') - .3, { size: 30, weight: 300, align: 'left', color: COL.coolHi });
      rise('still learning to be wise', AX(16) + 110, ly - 172, t, Wt('l13', 'wise') - .5, { size: 30, weight: 300, align: 'left', color: COL.coolHi, a: .8 });
    }
  }
};
