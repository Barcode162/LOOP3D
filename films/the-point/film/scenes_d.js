'use strict';
// X the point, XI what we believe, the epilogue.

// ================= X · THE POINT =================
const SPHERE = [];
for (let i = 0; i < 420; i++) { const y = 1 - (i / 419) * 2, r = Math.sqrt(1 - y * y), th = i * 2.39996; SPHERE.push([Math.cos(th) * r, y, Math.sin(th) * r]); }
SCENES.point = (t, sc) => {
  const tl = Wt('x1', 'line'), tsh = Wt('x1', 'shape'), twd = Wt('x1', 'world');
  const geo = 1 - after(t, S('x2') - .2, 1.2);
  point(CX, CY, 5, COL.warm, after(t, S('x1') - .4, 1.2) * (1 - after(t, S('x6') - .3, 1.0)), 9);
  label('NO SIZE AT ALL', CX, CY + 60, win(t, Wt('x1', 'size') - .4, tl, .6, .6), { dim: .6 });
  // a line, a shape, a world: all made of points
  const kl = after(t, tl - .3, 1.2) * geo;
  for (let i = -40; i <= 40; i++) disc(CX + i * 13 * eout(kl), CY - i * 2.2 * eout(kl), 1.6, COL.ink, kl * .7 * smooth(1 - Math.abs(i) / 40 + .2));
  const ks = after(t, tsh - .3, 1.2) * geo;
  if (ks > 0) {
    const V = [0, 1, 2].map(k => [CX + Math.cos(-Math.PI / 2 + k * 2.094) * 230, CY + 40 + Math.sin(-Math.PI / 2 + k * 2.094) * 230]);
    for (let e = 0; e < 3; e++) for (let i = 0; i < 30; i++) { const a = V[e], b = V[(e + 1) % 3], u = i / 30; disc(lerp(a[0], b[0], u), lerp(a[1], b[1], u), 1.7, COL.warmHi, ks * .75 * smooth(ks * 30 - i * .5)); }
  }
  const kw = after(t, twd - .3, 1.4) * geo;
  if (kw > 0) {
    const ry = t * .25;
    for (const [x, y, z] of SPHERE) {
      const xr = x * Math.cos(ry) + z * Math.sin(ry), zr = -x * Math.sin(ry) + z * Math.cos(ry);
      disc(CX + xr * 330 * eout(kw), CY + y * 330 * eout(kw), 1.3 + zr * .5, mix(COL.cool, COL.warm, (zr + 1) / 2), kw * (.25 + .4 * (zr + 1) / 2));
    }
  }
  [['a line', tl, CX + 560, CY - 120], ['a shape', tsh, CX + 300, CY + 250], ['a world', twd, CX - 400, CY - 330]].forEach(([s, t0, x, y]) => rise(s, x, y, t, t0 - .2, { size: 30, weight: 300, a: geo * .8 }));
  // where things meet
  const km = after(t, S('x2') - .2, 1.6) * (1 - after(t, S('x3') + 1.2, 1.2));
  for (let i = 0; i < 26; i++) {
    const an = i / 26 * Math.PI, L = 1300 * eout(clamp(km * 1.6 - i / 40));
    seg(CX - Math.cos(an) * L, CY - Math.sin(an) * L, CX + Math.cos(an) * L, CY + Math.sin(an) * L, i % 2 ? COL.warm : COL.cool, .13 * km, 1);
  }
  wordsLine(spoken('x2', 'A point is where things meet.'), CX, CY + 300, { t, size: 50, weight: 200, hi: { meet: COL.warm }, a: 1 - after(t, S('x3') - .3, .8) });
  // everything we've drawn comes home to the point
  const t3 = S('x3'), cv3 = ramp(t, t3 - .2, E('x3') + 1.1);
  if (cv3 > 0 && cv3 < 1) {
    const k = ease(cv3), fa = Math.sin(cv3 * Math.PI) * .7, s = 1 - k;
    // the ruler of scales
    seg(CX - 900 * s - 500 * s, CY + 380 * s, CX + 900 * s - 500 * s, CY + 380 * s, COL.ink, fa * .5, 1.4);
    for (let i = 0; i <= 12; i++) { const x = CX - 500 * s + (i / 12 - .5) * 1800 * s; seg(x, CY + 380 * s - 8, x, CY + 380 * s + 8, COL.ink, fa * .4, 1); }
    // the cosmic year
    ring(CX + 420 * s, CY - 300 * s, 300 * s + .5, COL.warm, fa * .6, 1.6);
    // the rings of a life
    for (let j = 1; j <= 4; j++) ring(CX - 600 * s, CY - 250 * s, j * 70 * s + .5, COL.warm, fa * .35, 1.2);
    // the ladder of power
    seg(CX + 700 * s, CY + 380 * s, CX + 700 * s, CY - 380 * s, COL.ink, fa * .45, 1.2);
    for (let j = 0; j < 8; j++) seg(CX + 700 * s, CY + (380 - j * 108) * s, CX + 760 * s, CY + (380 - j * 108) * s, COL.cool, fa * .45, 1.2);
    // the constellation of what we've done
    for (let j = 0; j < 9; j++) point(CX + (-760 + j * 190) * s, CY + (420 - j * 30) * s, 3, COL.warm, fa, 5);
  }
  const flare = ramp(t, E('x3') + .6, E('x3') + 3.2);
  if (flare > 0 && flare < 1) { glow(CX, CY, 600 * eout(flare), COL.warmHi, (1 - flare) * .6); ring(CX, CY, 900 * eout(flare), COL.warmHi, (1 - flare) * .35, 1.6); }
  wordsLine(spoken('x3', 'So here is the point of it all.'), CX, 200, { t, size: 52, weight: 200, hi: { point: COL.warm }, a: 1 - after(t, S('x4') + .2, 1.0) });
  // rules in, reasons out
  const kL = Math.min(after(t, Wt('x4', 'rules') - .4, 1.6), 1 - after(t, S('x6') - .4, 1.2));
  if (kL > 0) {
    const kr = after(t, Wt('x4', 'reasons') - .4, 1.6);
    for (let i = 0; i < 11; i++) {
      const y0 = CY + (i - 5) * 46;
      const xa = 160, xb = CX - 260;
      seg(xa, y0, lerp(xa, xb, eout(kL)), y0, COL.cool, .5 * kL, 1.4);
      draw(xb, y0, CX, CY, clamp(kL * 2 - 1), COL.cool, .5, 1.4);
      const an = (i - 5) * .085;
      draw(CX, CY, CX + Math.cos(an) * 900, CY + Math.sin(an) * 900, kr, COL.warm, .5 * kL, 1.4);
    }
    glow(CX, CY, 160, COL.warm, .4 * kr * kL);
    label('THE RULES', 200, CY - 290, kL, { color: COL.cool, dim: .95, align: 'left' });
    label('REASONS', W - 200, CY - 290, kr * kL, { color: COL.warm, dim: .95, align: 'right' });
    label('A MIND THAT CARES', CX, CY + 80, after(t, Wt('x4', 'cares') - .3, 1) * kL, { dim: .9 });
    // given or made: the same door
    const kg = after(t, Wt('x5', 'given') - .3, 1), kmd = after(t, Wt('x5', 'made') - .3, 1);
    const flow = ramp(t, Wt('x5', 'arrive') - .2, Wt('x5', 'arrive') + 1.4);
    label('GIVEN TO US', CX - 360, 190, kg * kL, { dim: .85 });
    label('MADE BY US', CX + 360, 190, kmd * kL, { dim: .85 });
    seg(CX - 360, 215, CX - 14, CY - 14, COL.ink, .22 * kg * kL, 1.2, [3, 7]);
    seg(CX + 360, 215, CX + 14, CY - 14, COL.ink, .22 * kmd * kL, 1.2, [3, 7]);
    if (flow > 0 && flow < 1) { const e = ease(flow); glow(lerp(CX - 360, CX, e), lerp(215, CY, e), 30, COL.warmHi, Math.sin(flow * Math.PI)); glow(lerp(CX + 360, CX, e), lerp(215, CY, e), 30, COL.warmHi, Math.sin(flow * Math.PI)); }
    label('THROUGH SOMEONE WHO CARES', CX, CY + 120, after(t, Wt('x5', 'someone') - .3, 1) * kL, { color: COL.warm, dim: .95 });
  }
  // the chain of whys
  const kc = after(t, S('x6') - .2, 1.0);
  if (kc > 0) {
    const tx7 = Wt('x7', 'reached');
    const rows = [
      [Wt('x6', 'why', 1), 'Why do you work?', Wt('x6', 'provide', 1), 'To provide.', 780],
      [Wt('x6', 'why', 2), 'Why provide?', Wt('x6', 'keep', 1), 'To keep someone safe.', 630],
      [Wt('x6', 'why', 3), 'Why keep them safe?', Wt('x6', 'because'), 'Because you love them.', 480],
    ];
    const fadeRows = 1 - after(t, S('x7') - .2, 1.4);
    rows.forEach(([tq, q, ta, a, y], i) => {
      rise(q, CX - 40, y, t, tq - .2, { size: 40, weight: 300, align: 'right', a: .6 * fadeRows });
      const last = i === 2;
      const ka = after(t, ta - .25, .9);
      const into = last ? ease(ramp(t, tx7 - .6, tx7 + 1.2)) : 0;
      const ax = lerp(CX + 40, CX, into), ay = lerp(y, 300, into);
      if (!last) txt(a, ax, ay, { size: 40, weight: 300, align: 'left', a: ka * fadeRows, dy: (1 - ka) * 8 });
      else {
        txt(a, ax + (1 - into) * tw(a, { size: 46, weight: 300 }) / 2, ay, { size: 46 * (1 - into * .7), weight: 300, color: COL.warm, a: ka * (1 - into), dy: (1 - ka) * 8 });
      }
      if (i) seg(CX, rows[i - 1][4] - 40, CX, y + 40, COL.ink, .12 * after(t, tq - .2, .8) * fadeRows, 1);
    });
    const kp = after(t, S('x6') + 1, 1.4), hit = ramp(t, tx7 + .3, tx7 + 3);
    point(CX, 300, 5 + 3 * Math.sin(hit * Math.PI), COL.warm, kp, 9 + 8 * Math.sin(hit * Math.PI));
    if (hit > 0 && hit < 1) ring(CX, 300, 500 * eout(hit), COL.warmHi, (1 - hit) * .35, 1.4);
  }
};

// ================= XI · WHAT WE BELIEVE =================
SCENES.believe = (t, sc) => {
  label('WHAT WE CAN AGREE ON', CX, 170, after(t, S('b0') - .2, 1.2), { color: COL.warm, dim: .9 });
  const items = [
    ['b1', 'one', 'The universe tells us how. Only minds ask why.', ['why']],
    ['b2', 'two', 'Every why depends on the zoom level, and all of them are true.', ['zoom']],
    ['b3', 'three', 'Meaning lives in the middle, where we are.', ['middle']],
    ['b4', 'four', 'Countless small moments add up to one whole life.', ['life']],
    ['b5', 'five', 'The point is wherever you are, deciding what to care about.', ['point', 'care']],
  ];
  const tAll = E('b5') + .4;
  items.forEach(([k, w, s, hi], i) => {
    const t0 = Wt(k, w) - .25, nxt = i < 4 ? Wt(items[i + 1][0], items[i + 1][1]) - .25 : 1e9;
    const k0 = after(t, t0, 1.0);
    if (k0 <= 0) return;
    const focus = Math.max(1 - .45 * after(t, nxt, .8), after(t, tAll, 1.5));
    const y = 300 + i * 118;
    txt(String(i + 1), 430, y, { size: 46, weight: 200, color: COL.warm, a: k0 * focus, align: 'right' });
    const parts = s.split(' ').map(x => ({ w: x, t: t0 }));
    const H = {}; hi.forEach(h => { H[h] = COL.warm; });
    wordsLine(parts, 480, y, { t, size: 38, weight: 300, align: 'left', a: focus, hi: H });
  });
};

// ================= EPILOGUE =================
SCENES.end = (t, sc) => {
  const tSt = Wt('e4', 'stars'), tIn = Wt('e4', 'in'), tY = S('e5'), t6 = S('e6');
  const rush = ramp(t, tSt - .3, tSt + 1.9);
  sky(t, GA * (.3 + .6 * after(t, t6 - 1, 3)), { zoom: 1 + 1.4 * ease(rush), streak: 150 * Math.sin(Math.PI * rush) });
  // you and me, one last time
  const merge = ease((t - S('e3') + .2) / 3.2);
  const pre = after(t, S('e1') - .4, 1.4) * (1 - after(t, t6 - 1.2, 1.6));
  const yx = lerp(CX - 300, CX, merge), mx = lerp(CX + 300, CX, merge);
  point(yx, CY, 6, COL.warm, pre, 9);
  point(mx, CY, 6 * (1 - merge * .4), COL.cool, pre * (1 - merge), 9);
  label('YOU', yx, CY + 56, pre * (1 - merge)); label('ME', mx, CY + 56, pre * (1 - merge));
  seg(yx + 16, CY, mx - 16, CY, COL.ink, .14 * pre * (1 - merge), 1);
  const ps = (t0, from, to, c) => { const p = ramp(t, t0, t0 + 1.5); if (p > 0 && p < 1) { const x = lerp(from, to, ease(p)); glow(x, CY, 40, c, .7 * Math.sin(p * Math.PI)); disc(x, CY, 2.4, COL.white, Math.sin(p * Math.PI)); } };
  ps(Wt('e1', 'remember') - .3, mx - 16, yx + 16, COL.cool);
  const give = win(t, Wt('e2', 'give') - .5, S('e3') + .5, .8, .8);
  if (give > 0) {
    seed(77);
    for (let i = 0; i < 50; i++) {
      const ph = rnd(), p = ((t - Wt('e2', 'give')) * (.25 + rnd() * .1) + ph) % 1;
      if (p < 0) continue;
      txt(LETTERS[(i * 7) % LETTERS.length], lerp(mx, yx, p), CY + Math.sin(p * Math.PI) * (60 + rnd() * 90), { size: 15, weight: 400, fam: 'body', color: mix(COL.cool, COL.warm, p), a: give * Math.sin(p * Math.PI) * .8 });
    }
  }
  // zoom in on a face, out to the stars: the same point in the middle
  const kin = win(t, tIn - .3, tSt + .4, .5, .8);
  for (let j = 0; j < 9; j++) { const ph = (t * .5) % 1, r = 900 * Math.pow(.6, j + ph); ring(CX, CY, r, COL.warm, kin * .35 * smooth(r / 30), 1.2); }
  const kL = win(t, Wt('e4', 'rules') - .4, tY + .2, .8, .6);
  if (kL > 0) for (let i = 0; i < 9; i++) {
    const y0 = CY + (i - 4) * 50, an = (i - 4) * .09;
    seg(200, y0, CX - 220, y0, COL.cool, .35 * kL, 1.2); seg(CX - 220, y0, CX, CY, COL.cool, .35 * kL, 1.2);
    draw(CX, CY, CX + Math.cos(an) * 900, CY + Math.sin(an) * 900, after(t, Wt('e4', 'reasons') - .3, 1.2), COL.warm, .45 * kL, 1.2);
  }
  // You.
  const fy = ramp(t, tY - .15, tY + 3.4);
  if (fy > 0 && fy < 1) { glow(CX, CY, 700 * eout(fy), COL.warmHi, (1 - fy) * .7); ring(CX, CY, 1100 * eout(fy), COL.warmHi, (1 - fy) * .4, 2); }
  const kyou = win(t, tY - .1, t6 + .2, .3, 1.4);
  txt('You.', CX, CY + 120, { size: 64, weight: 200, color: COL.warmHi, a: kyou });
  // the last picture: Earth from space, mostly dark; a warm sun at the right; a new star
  const ke = after(t, t6 - 1.4, 3.2);
  if (ke > 0) {
    const pan = ease(ramp(t, t6 - 1.4, T.duration)) * 160;
    const sx = 1640 - pan * .4, sy = 330;
    glow(sx, sy, 900, COL.warm, .22 * ke); glow(sx, sy, 300, COL.warmHi, .55 * ke); glow(sx, sy, 70, COL.white, .9 * ke);
    seg(sx - 520, sy, sx + 520, sy, COL.warmHi, .16 * ke, 1.6);
    const ex = 520 - pan, ey = 1330, er = 860;
    const g = ctx.createRadialGradient(ex + 380, ey - 520, 40, ex, ey, er);
    g.addColorStop(0, rgba([30, 70, 120], ke)); g.addColorStop(.35, rgba([10, 26, 52], ke)); g.addColorStop(1, rgba([3, 6, 12], ke));
    ctx.fillStyle = g; ctx.beginPath(); ctx.arc(ex, ey, er, 0, 6.283); ctx.fill();
    ctx.save(); ctx.beginPath(); ctx.arc(ex, ey, er + 3, -1.75, -.25); ctx.strokeStyle = rgba([150, 205, 255], .7 * ke); ctx.lineWidth = 3; ctx.stroke(); ctx.restore();
    ctx.save(); ctx.beginPath(); ctx.arc(ex, ey, er + 9, -1.45, -.45); ctx.strokeStyle = rgba([120, 180, 255], .18 * ke); ctx.lineWidth = 14; ctx.stroke(); ctx.restore();
    // one more begins to see
    const tn = Wt('e6', 'person');
    const born = ramp(t, tn - .4, tn + 3.4);
    if (born > 0) {
      const fl = born < 1 ? .55 + .45 * Math.sin(born * 40) * (1 - born) + .45 * born : 1;
      const nx = 1240 - pan * .6, ny = 210;
      point(nx, ny, 3.2 * clamp(born * 2), COL.warmHi, clamp(born * 3) * fl, 10);
      if (born < 1) ring(nx, ny, 260 * eout(born), COL.warmHi, (1 - born) * .3, 1.2);
    }
    const tt = E('e6') + 1.4;
    const kt = after(t, tt, 2.2) * (1 - after(t, T.duration - 3.2, 2.6));
    txt('THE POINT OF IT ALL', CX, CY - 40, { size: 40, weight: 300, ls: 26, a: kt * .95, dy: (1 - kt) * 6 });
    point(CX, CY + 22, 3.2, COL.warm, kt, 8);
    const kc = after(t, tt + 4.5, 2) * (1 - after(t, T.duration - 3.2, 2.6));
    const C = [
      'Written and animated by Claude, for J Production',
      'Voice: Kokoro 82M, “am_michael” (Apache 2.0) · Type: Inter (SIL Open Font License) · Music: made for this film',
      'Sources: NASA / JPL · IEA, Energy and AI (2025) · Our World in Data · WHO · Harvard Study of Adult Development · TOP500',
    ];
    C.forEach((s, i) => txt(s, CX, CY + 150 + i * 34, { size: i ? 16 : 19, weight: i ? 400 : 500, fam: 'body', a: kc * (i ? .45 : .7) }));
  }
  // the very end: to black
  const fb = after(t, T.duration - 1.6, 1.4);
  if (fb > 0) { ctx.fillStyle = `rgba(3,5,10,${fb})`; ctx.fillRect(0, 0, W, H); }
};
