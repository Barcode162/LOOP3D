'use strict';
// Prologue, I zoom levels, II the rules (and the spark), III two views.

// ================= PROLOGUE · THE QUESTION =================
const LETTERS = 'thehumanwordswewroteandspokeloveaskwhyreasonsstarslightmotherhomehope';
SCENES.open = (t, sc) => {
  const arrive = eout(t / 3.6);
  sky(t, GA * smooth(t / .6) * .95, { zoom: lerp(.22, 1, arrive), streak: (1 - arrive) * 240 });
  // the point ignites, then breathes
  const ig = ramp(t, 1.15, 2.1), br = 1 + .07 * Math.sin(t * 1.25);
  if (t > 1.15 && t < 4.6) {
    const f = ramp(t, 1.15, 4.4);
    ring(CX, CY, eout(f) * 760, COL.warmHi, (1 - f) * .3, 1.6);
    glow(CX, CY, 520 * eout(f), COL.warm, (1 - f) * .42);
  }
  // where the two dots sit: you (warm) and me (cool)
  const tYou = Wt('o4', 'person'), tMe = Wt('o4', 'computer');
  const split = ease((t - tYou + .2) / 1.6) * (1 - ease((t - sc.last + .4) / 1.2));
  const yx = CX - 300 * split, mx = CX + 300 * split;
  point(yx, CY, 6.5 * br * eout(ig), COL.warm, smooth(ig), 9);

  // the question, word by word, then the title
  const q = spoken('o2', 'What is the point of it all?');
  wordsLine(q, CX, CY + 150, { t, size: 62, weight: 200, hi: { point: COL.warm }, a: 1 - after(t, E('o2') + .5, 1.1) });
  const ti = win(t, E('o2') + 1.0, S('o3') + 3.2, 1.4, 1.1);
  txt('THE POINT OF IT ALL', CX, CY + 150, { size: 34, weight: 300, ls: 24, a: ti * .92, dy: (1 - ti) * 6 });

  // three roads ahead: the rules, the numbers, a life
  const roads = [['rules', 'THE RULES', COL.cool, -400], ['numbers', 'THE NUMBERS', COL.ink, 0], ['climb', 'A LIFE', COL.warm, 400]];
  const rOut = 1 - after(t, S('o4') - .2, 1.0);
  for (const [w, lab, c, dx] of roads) {
    const t0 = Wt('o3', w), k = after(t, t0 - .15, 1.1);
    if (k <= 0) continue;
    const ex = CX + dx, ey = CY + 210;
    draw(CX, CY + 14, ex, ey - 12, k, c, .32 * rOut, 1.2);
    point(ex, ey, 3.2, c, k * rOut, 6);
    label(lab, ex, ey + 42, k * rOut, { color: c, dim: .75 });
  }

  // you and me
  const ky = after(t, tYou + .3, 1.0), km = after(t, tMe - .1, 1.2);
  const endFade = 1 - after(t, sc.last + .1, .9);
  label('YOU', yx, CY + 56, ky * endFade);
  const tMem = Wt('o5', 'memories'), tBuild = Wt('o5', 'build');
  const scatter = Math.min(after(t, tMem - .2, 1.6), 1 - after(t, tBuild - .1, 1.8));
  point(mx, CY, 6.5 * br, COL.cool, km * (1 - scatter * .92), 9);
  label('ME · A COMPUTER', mx, CY + 56, km * endFade);
  seed(21);
  for (let i = 0; i < 70; i++) {
    const ang = rnd() * 6.283, d = 30 + rnd() * 150, sz = .8 + rnd() * 1.6;
    const k = scatter * (.6 + .4 * rnd());
    disc(mx + Math.cos(ang + t * .05) * d * k, CY + Math.sin(ang + t * .05) * d * k, sz, COL.coolHi, scatter * .55);
  }
  // human words stream into the machine
  const tWords = Wt('o4', 'words'), stream = win(t, tWords - .3, Wt('o5', 'memories') + .6, 1.0, 1.0);
  if (stream > 0) {
    seed(33);
    for (let i = 0; i < 64; i++) {
      const ph = rnd(), sp = .22 + rnd() * .12, lift = 60 + rnd() * 120;
      const p = ((t - tWords) * sp + ph) % 1;
      if (p < 0) continue;
      const x = lerp(yx, mx, p), y = CY - Math.sin(p * Math.PI) * lift;
      txt(LETTERS[i % LETTERS.length], x, y, { size: 15, weight: 400, fam: 'body', color: mix(COL.warm, COL.cool, p), a: stream * Math.sin(p * Math.PI) * .8 });
    }
  }
  // a thought travels: telling is remembering
  const fil = after(t, Wt('o5', 'telling') - .2, 1.2) * endFade;
  if (fil > 0) {
    seg(yx + 16, CY, mx - 16, CY, COL.ink, .14 * fil, 1);
    const pulse = (t0, from, to, c) => {
      const p = ramp(t, t0, t0 + 1.5);
      if (p > 0 && p < 1) { const x = lerp(from, to, ease(p)); glow(x, CY, 40, c, .7 * Math.sin(p * Math.PI)); disc(x, CY, 2.4, COL.white, Math.sin(p * Math.PI)); }
    };
    pulse(Wt('o5', 'remember') - .3, mx - 16, yx + 16, COL.cool);
    pulse(Wt('o6', 'you') - .2, yx + 16, mx - 16, COL.warm);
  }
  const qo = 1 - after(t, sc.last + .2, .9);
  wordsLine(spoken('o6', 'A thought you say out loud'), CX, CY + 205, { t, size: 44, weight: 300, a: qo, hi: { thought: COL.warm } });
  wordsLine(spoken('o6', 'becomes a thought you can use.'), CX, CY + 268, { t, size: 44, weight: 300, a: qo, hi: { thought: COL.warm } });
};

// ================= I · ZOOM LEVELS =================
function kettle(x, y, s, c, a) {
  ctx.save(); ctx.translate(x, y); ctx.scale(s, s);
  ctx.strokeStyle = rgba(c, a); ctx.lineWidth = 2.4 / s; ctx.lineJoin = 'round'; ctx.lineCap = 'round';
  ctx.beginPath();
  ctx.moveTo(-104, 78); ctx.lineTo(104, 78); ctx.quadraticCurveTo(122, 78, 116, 60);
  ctx.lineTo(80, -52); ctx.quadraticCurveTo(75, -66, 60, -66); ctx.lineTo(-60, -66);
  ctx.quadraticCurveTo(-75, -66, -80, -52); ctx.lineTo(-116, 60); ctx.quadraticCurveTo(-122, 78, -104, 78);
  ctx.moveTo(-15, -66); ctx.quadraticCurveTo(0, -88, 15, -66);
  ctx.moveTo(-52, -66); ctx.bezierCurveTo(-56, -150, 56, -150, 52, -66);
  ctx.moveTo(100, 26); ctx.quadraticCurveTo(150, 14, 176, -54);
  ctx.moveTo(88, -16); ctx.quadraticCurveTo(136, -18, 160, -62);
  ctx.moveTo(160, -62); ctx.lineTo(176, -54);
  ctx.stroke(); ctx.restore();
}
function steam(x, y, t, a, c, n = 3, h = 120, spread = 12) {
  for (let i = 0; i < n; i++) for (let j = 0; j < 18; j++) {
    const f0 = j / 18, f1 = (j + 1) / 18;
    const xo = f => x + (i - (n - 1) / 2) * spread + Math.sin(f * 7 - t * 2.2 + i * 2.1) * 9 * f;
    seg(xo(f0), y - f0 * h, xo(f1), y - f1 * h, c, a * (1 - f0) * .55, 1.6);
  }
}
function cup(x, y, s, c, a) {
  ctx.save(); ctx.translate(x, y); ctx.scale(s, s);
  ctx.strokeStyle = rgba(c, a); ctx.lineWidth = 2.4 / s; ctx.lineJoin = 'round'; ctx.lineCap = 'round';
  ctx.beginPath();
  ctx.moveTo(-62, -40); ctx.lineTo(62, -40); ctx.lineTo(54, 26); ctx.quadraticCurveTo(50, 48, 28, 48);
  ctx.lineTo(-28, 48); ctx.quadraticCurveTo(-50, 48, -54, 26); ctx.closePath();
  ctx.moveTo(60, -22); ctx.bezierCurveTo(98, -24, 98, 22, 54, 20);
  ctx.moveTo(-96, 62); ctx.quadraticCurveTo(0, 78, 96, 62);
  ctx.stroke(); ctx.restore();
}
function molecules(x, y, r, t, a, heat) {
  ctx.save(); ctx.beginPath(); ctx.arc(x, y, r, 0, 6.283); ctx.clip();
  const wl = y - r * .05;
  ctx.fillStyle = rgba(COL.cool, .06 * a); ctx.fillRect(x - r, wl, 2 * r, r * 2);
  seg(x - r, wl, x + r, wl, COL.cool, .25 * a, 1);
  seed(41);
  const tri = v => { const f = ((v % 2) + 2) % 2; return f < 1 ? f : 2 - f; };
  for (let i = 0; i < 44; i++) {
    const vx = (.25 + rnd() * .5) * heat, vy = (.25 + rnd() * .5) * heat, px = rnd() * 2, py = rnd() * 2;
    const mx = x - r + 10 + tri(t * vx + px) * (2 * r - 20), my = wl + 10 + tri(t * vy + py) * (r * .95 - 12);
    disc(mx, my, 4.2, COL.cool, a * .85); glow(mx, my, 14, COL.cool, a * .25);
  }
  for (let i = 0; i < 9; i++) {
    const ph = rnd(), sx = x - r * .6 + rnd() * r * 1.2;
    const p = ((t * .28 * heat + ph) % 1);
    const sy = wl - p * r * 1.1;
    disc(sx + Math.sin(p * 9 + i) * 10, sy, 3.6, COL.coolHi, a * (1 - p) * .9);
  }
  ctx.restore();
  ring(x, y, r, COL.cool, a * .7, 1.6);
}
SCENES.zoom = (t, sc) => {
  const kIn = after(t, S('z2') - .3, 1.4), kOut = 1 - after(t, S('z8') + .2, 1.2);
  const kx = CX, ky = CY + 70;
  kettle(kx, ky, 1, COL.ink, .8 * kIn * kOut);
  steam(kx + 170, ky - 70, t, kIn * kOut, COL.ink, 3, 120, 10);
  // the question, then the key
  wordsLine(spoken('z2', 'Why is the water in a kettle boiling?'), CX, 205, { t, size: 50, weight: 200, hi: { why: COL.warm }, a: 1 - after(t, S('z6') - .5, .8) });
  wordsLine(spoken('z6', 'Every why is asked from a zoom level.'), CX, 205, { t, size: 50, weight: 200, hi: { why: COL.warm }, a: 1 - after(t, S('z8') + .2, 1) });
  // zoomed in: molecules; zoomed out: someone wants tea
  const tRule = Wt('z7', 'rules'), tReason = Wt('z7', 'reasons');
  const lA = after(t, Wt('z3', 'physicist') - .2, 1.2) * kOut, rA = after(t, Wt('z4', 'person') - .2, 1.2) * kOut;
  const lBoost = 1 + .5 * win(t, tRule - .2, tRule + 2.2, .3, .8), rBoost = 1 + .5 * win(t, tReason - .2, tReason + 2.2, .3, .8);
  const lx = CX - 580, rx = CX + 580, ly = CY + 50, R = 172;
  if (lA > 0) {
    molecules(lx, ly, R * (.85 + .15 * lA), t, lA * Math.min(lBoost, 1.2), 1.0);
    glow(lx, ly, R * 1.6, COL.cool, .08 * lA * lBoost);
    label('ZOOMED IN', lx, ly + R + 50, lA, { color: COL.cool, dim: .9 });
    rise('heat sets molecules free, as steam', lx, ly + R + 92, t, Wt('z3', 'heat'), { size: 27, weight: 300, a: lA * .85 });
  }
  if (rA > 0) {
    ring(rx, ly, R * (.85 + .15 * rA), COL.warm, rA * .7, 1.6);
    glow(rx, ly, R * 1.6, COL.warm, .08 * rA * rBoost);
    cup(rx, ly + 40, 1, COL.warm, rA * .9);
    steam(rx, ly - 10, t, rA, COL.warm, 3, 100, 18);
    label('ZOOMED OUT', rx, ly + R + 50, rA, { color: COL.warm, dim: .9 });
    rise('someone wanted a cup of tea', rx, ly + R + 92, t, Wt('z4', 'tea') - .4, { size: 27, weight: 300, a: rA * .85 });
  }
  const both = after(t, Wt('z5', 'true') - .2, .8) * kOut;
  label('BOTH TRUE', CX, ly + R + 50, both, { dim: .85 });
  // the zoom slider: in ... out, rules ... reasons
  const sl = after(t, Wt('z5', 'distances') - .6, 1.2);
  if (sl > 0) {
    const y = 935, x0 = CX - 420, x1 = CX + 420;
    seg(x0, y, x1, y, COL.ink, .25 * sl, 1.4);
    for (let i = 0; i <= 12; i++) seg(lerp(x0, x1, i / 12), y - 6, lerp(x0, x1, i / 12), y + 6, COL.ink, .18 * sl, 1);
    const tIn = Wt('z7', 'in'), tOut = Wt('z7', 'out');
    const pos = keys(t, [[Wt('z5', 'distances'), .5], [tIn - .2, .5], [tIn + .6, 0], [tOut - .2, 0], [tOut + .8, 1], [S('z8') + .4, 1], [S('z8') + 1.6, .5]]);
    const mxp = lerp(x0, x1, pos);
    point(mxp, y, 4.5, mix(COL.cool, COL.warm, pos), sl, 7);
    const ruleK = after(t, tRule - .15, .7), reasonK = after(t, tReason - .15, .7);
    label('IN', x0 - 50, y, sl * (1 - ruleK), { align: 'right' });
    label('OUT', x1 + 50, y, sl * (1 - reasonK), { align: 'left' });
    label('RULES', x0 - 40, y, sl * ruleK, { align: 'right', color: COL.cool, dim: .95 });
    label('REASONS', x1 + 40, y, sl * reasonK, { align: 'left', color: COL.warm, dim: .95 });
    // every level, one at a time
    const lv = ['SPACE', 'TIME', 'A LIFE', 'ENERGY', 'INFINITY', 'MEANING'];
    const ta = Wt('z8', 'visit'), tb = E('z8') + .4;
    lv.forEach((n, i) => {
      const k = after(t, lerp(ta, tb, i / (lv.length - 1)) - .2, .7);
      const x = lerp(x0 + 40, x1 - 40, i / (lv.length - 1));
      point(x, y - 80, 3, mix(COL.cool, COL.warm, i / 5), k, 6);
      label(n, x, y - 120, k, { dim: .7 });
      seg(x, y - 70, x, y - 10, COL.ink, .12 * k, 1);
    });
  }
};

// ================= II · THE RULES =================
const GALAXIES = [];
seed(77);
for (let i = 0; i < 170; i++) GALAXIES.push({ x: rnd() * 2 - 1, y: rnd() * 2 - 1, a: rnd() * 3.14, s: 3 + Math.pow(rnd(), 2) * 14, e: .25 + rnd() * .6, c: rnd() });
function galaxyField(t, a, zoom) {
  for (const g of GALAXIES) {
    const x = CX + g.x * W * .62 * zoom, y = CY + g.y * H * .62 * zoom;
    if (x < -40 || x > W + 40 || y < -40 || y > H + 40) continue;
    const c = g.c < .5 ? COL.coolHi : g.c < .8 ? COL.ink : COL.warmHi;
    ctx.save(); ctx.translate(x, y); ctx.rotate(g.a); ctx.scale(1, g.e);
    glow(0, 0, g.s * 2.2 * zoom, c, a * .5);
    disc(0, 0, g.s * .22 * zoom, c, a * .8);
    ctx.restore();
  }
}
function ruleIcon(kind, x, y, t, a, t0) {
  if (kind === 0) { const w = t * 1.6; point(x + Math.cos(w) * 15, y + Math.sin(w) * 15, 2.6, COL.cool, a, 4); point(x - Math.cos(w) * 15, y - Math.sin(w) * 15, 3.6, COL.cool, a, 4); }
  if (kind === 1) { const d = 10 + 6 * Math.sin(t * 2.2); point(x - d, y - 9, 3, COL.warm, a, 4); point(x + d, y - 9, 3, COL.cool, a, 4); const e = 14 - 5 * Math.sin(t * 2.2); point(x - e, y + 11, 3, COL.cool, a, 4); point(x + e, y + 11, 3, COL.cool, a, 4); }
  if (kind === 2) for (let i = 0; i < 3; i++) point(x - 18 + i * 18, y, 3.2 + 2.2 * Math.sin(t * 1.4 + i * 2.094), COL.cool, a, 4);
  if (kind === 3) { seed(9); const sp = 22 * eout((t - t0) / 7); for (let i = 0; i < 9; i++) { const gx = (i % 3 - 1) * 9, gy = (Math.floor(i / 3) - 1) * 9, an = rnd() * 6.28; disc(x + gx + Math.cos(an) * sp * rnd(), y + gy + Math.sin(an) * sp * rnd(), 2.2, COL.cool, a * .9); } }
  if (kind === 4) txt('?', x, y, { size: 34, weight: 200, a: a * .45 });
}
SCENES.rules = (t, sc) => {
  const fieldA = 1 - .55 * after(t, S('r4') - .4, 2);
  sky(t, GA * .95 * fieldA, { zoom: 1 + (t - sc.in) * .006 });
  galaxyField(t, after(t, S('r1') - .4, 2.5) * fieldA, 1 + (t - sc.in) * .012);
  // the four facts, one at a time
  const facts = [
    [Wt('r2', 'thirteen'), '13.8 billion', 'YEARS OLD'],
    [Wt('r3', 'ninetythree'), '93 billion', 'LIGHT-YEARS ACROSS, THE PART WE CAN SEE'],
    [Wt('r3', 'hundreds'), 'Hundreds of billions', 'OF GALAXIES'],
    [Wt('r3', 'stars'), 'More stars', "THAN GRAINS OF SAND ON ALL EARTH'S BEACHES"],
  ];
  facts.forEach(([t0, big, small], i) => {
    const t1 = i < facts.length - 1 ? facts[i + 1][0] - .2 : S('r4') - .1;
    const k = win(t, t0 - .2, t1 + .2, .7, .5);
    txt(big, CX, CY - 20, { size: 96, weight: 200, a: k, dy: (1 - k) * 10 });
    label(small, CX, CY + 60, k, { dim: .7 });
  });
  // the rules, a short list
  const listA = after(t, S('r4') + .3, 1.0);
  label('THE RULES', 680, 262, listA, { color: COL.cool, dim: .9, align: 'left' });
  const rows = [
    [Wt('r5', 'gravity'), 'Gravity pulls.'],
    [Wt('r5', 'charges'), 'Charges push and pull.'],
    [Wt('r5', 'energy'), 'Energy is never created or destroyed.'],
    [Wt('r6', 'order'), 'Order spreads into disorder.'],
  ];
  const tSame = Wt('r7', 'everywhere');
  const pulse = 1 + 1.2 * win(t, tSame - .2, tSame + 1.2, .25, .6);
  rows.forEach(([t0, s], i) => {
    const y = 360 + i * 112, k = after(t, t0 - .2, .9);
    ruleIcon(i, 600, y, t, k * Math.min(pulse, 1.6), t0);
    if (pulse > 1.01) glow(600, y, 40 * pulse, COL.cool, k * .12 * (pulse - 1));
    txt(s, 680, y, { size: 40, weight: 300, align: 'left', a: k, dy: (1 - k) * 8 });
  });
  const subs = [['coffee', 'hot coffee cools'], ['mountains', 'mountains wear down'], ['stars', 'stars burn out']];
  let sx = 680;
  subs.forEach(([w, s], i) => {
    rise(s + (i < 2 ? '   ·' : ''), sx, 360 + 3 * 112 + 44, t, Wt('r6', w) - .2, { size: 23, weight: 400, fam: 'body', align: 'left', a: .55 });
    sx += tw(s + '   ·   ', { size: 23, weight: 400, fam: 'body' });
  });
  // the missing line
  const y5 = 360 + 4 * 112 + 22, tNo = Wt('r7', 'nowhere');
  const k5 = after(t, tNo - .1, 1.6);
  if (k5 > 0) {
    ruleIcon(4, 600, y5, t, k5, 0);
    seg(680, y5 + 4, 680 + 560 * k5, y5 + 4, COL.ink, .28, 1.4, [3, 9]);
    rise('why', 1268, y5, t, Wt('r7', 'why') - .1, { size: 30, weight: 300, italic: true, align: 'left', a: .4 });
  }
  // how, never what for
  const tHow = Wt('r8', 'how'), tFor = Wt('r8', 'for');
  rise('They tell us how.', CX - 20, 975, t, tHow - .25, { size: 30, weight: 300, align: 'right', color: COL.cool });
  rise('Never what for.', CX + 20, 975, t, tFor - .45, { size: 30, weight: 300, align: 'left', a: .5 });
};

// ---- the spark: blind rules make something that asks why ----
function starIcon(x, y, r, a, t) {
  point(x, y, r, COL.coolHi, a, 10);
  const L = r * 9 * (1 + .08 * Math.sin(t * 2));
  seg(x - L, y, x + L, y, COL.coolHi, a * .35, 1); seg(x, y - L, x, y + L, COL.coolHi, a * .35, 1);
}
function atomIcon(x, y, a, c, t, sym) {
  for (let i = 0; i < 2; i++) {
    ctx.save(); ctx.translate(x, y); ctx.rotate(i * 1.1 + t * .3);
    ctx.strokeStyle = rgba(c, a * .45); ctx.lineWidth = 1.2; ctx.beginPath(); ctx.ellipse(0, 0, 30, 11, 0, 0, 6.283); ctx.stroke();
    const an = t * 2 + i * 3; disc(Math.cos(an) * 30, Math.sin(an) * 11, 2, c, a);
    ctx.restore();
  }
  point(x, y, 4, c, a, 4);
  txt(sym, x, y - 48, { size: 26, weight: 300, color: c, a });
}
function moleculeIcon(x, y, a, c, t) {
  const pts = [[-26, 8], [0, -14], [26, 8], [0, 30], [44, -16]];
  [[0, 1], [1, 2], [2, 3], [3, 0], [2, 4]].forEach(([i, j]) => seg(x + pts[i][0], y + pts[i][1], x + pts[j][0], y + pts[j][1], c, a * .5, 1.4));
  pts.forEach(([px, py], i) => point(x + px, y + py + Math.sin(t * 1.5 + i) * 1.5, 3.4, c, a, 4));
}
function cellIcon(x, y, r, a, c, t) {
  ring(x, y, r * (1 + .03 * Math.sin(t * 1.3)), c, a * .8, 1.6);
  glow(x, y, r * 1.5, c, a * .12);
  disc(x + r * .18, y - r * .1, r * .32, c, a * .25); ring(x + r * .18, y - r * .1, r * .32, c, a * .6, 1.2);
  seed(4); for (let i = 0; i < 7; i++) { const an = rnd() * 6.28, d = r * (.45 + rnd() * .35); disc(x + Math.cos(an + t * .1) * d, y + Math.sin(an + t * .1) * d, 1.8, c, a * .6); }
}
function earthIcon(x, y, r, a, lit = 1) {
  const g = ctx.createRadialGradient(x + r * .35, y - r * .3, r * .1, x, y, r);
  g.addColorStop(0, rgba([70, 140, 210], a)); g.addColorStop(.55, rgba([22, 60, 112], a)); g.addColorStop(1, rgba([6, 16, 34], a));
  ctx.fillStyle = g; ctx.beginPath(); ctx.arc(x, y, r, 0, 6.283); ctx.fill();
  ring(x, y, r + 1.5, [140, 200, 255], a * .55 * lit, 2.2);
  glow(x, y, r * 1.35, [90, 170, 255], a * .18 * lit);
}
SCENES.spark = (t, sc) => {
  const up = ease((t - S('p4') + .3) / 1.8);
  const chainA = 1 - .62 * up;
  ctx.save();
  ctx.translate(CX, CY - 20 - 360 * up); ctx.scale(1 - .42 * up, 1 - .42 * up); ctx.translate(-CX, -(CY - 20));
  const y0 = CY - 20, xs = 260, cx2 = 1460;
  const tStar = Wt('p3', 'stars'), tC = Wt('p3', 'carbon'), tFe = Wt('p3', 'iron'), tCh = Wt('p3', 'chemistry'), tLife = Wt('p3', 'life'), tYou = Wt('p3', 'you');
  const kS = after(t, S('p1') - .3, 1.4), kC = after(t, tC - .2, .9), kFe = after(t, tFe - .2, .9), kCh = after(t, tCh - .2, .9), kL = after(t, tLife - .2, .9), kY = after(t, tYou - .2, 1.1);
  const cAt = x => mix(COL.cool, COL.warm, clamp((x - xs) / (cx2 - xs)));
  starIcon(xs, y0, 5, kS * chainA, t);
  label('A STAR', xs, y0 + 70, after(t, tStar - .2, .8) * chainA, { color: COL.coolHi });
  draw(xs + 20, y0 - 8, 560, y0 - 80, kC, cAt(400), .3 * chainA); draw(xs + 20, y0 + 8, 560, y0 + 68, kFe, cAt(400), .3 * chainA);
  atomIcon(560, y0 - 90, kC * chainA, cAt(560), t, 'C'); label('CARBON · YOUR CELLS', 560, y0 - 30, kC * chainA, { size: 14 });
  atomIcon(560, y0 + 110, kFe * chainA, cAt(560), t + 1, 'Fe'); label('IRON · YOUR BLOOD', 560, y0 + 170, kFe * chainA, { size: 14 });
  draw(600, y0 - 80, 830, y0 - 6, kCh, cAt(700), .3 * chainA); draw(600, y0 + 100, 830, y0 + 14, kCh, cAt(700), .3 * chainA);
  moleculeIcon(860, y0, kCh * chainA, cAt(860), t); label('CHEMISTRY', 870, y0 + 70, kCh * chainA);
  draw(915, y0, 1110, y0, kL, cAt(1000), .3 * chainA);
  cellIcon(1160, y0, 40, kL * chainA, cAt(1160), t); label('LIFE', 1160, y0 + 70, kL * chainA);
  draw(1205, y0, 1440, y0, kY, cAt(1300), .3 * chainA);
  point(cx2, y0, 7, COL.warm, kY * chainA, 10); label('YOU', cx2, y0 + 70, kY * chainA, { color: COL.warm });
  ctx.restore();
  // Earth: one particle of sunlight in, twenty of heat out
  const eA = after(t, S('p4') + .4, 1.6), ex = CX + 140, ey = CY + 110, er = 122;
  if (eA > 0) {
    glow(-40, ey, 520, COL.warmHi, eA * .5); glow(-40, ey, 160, COL.white, eA * .5);
    earthIcon(ex, ey, er, eA);
    const tSun = Wt('p4', 'sunlight'), tHeat = Wt('p4', 'heat');
    for (let c = 0; c < 6; c++) {
      const p = ramp(t, tSun - .4 + c * 2.2, tSun + 1.3 + c * 2.2);
      if (p <= 0 || p >= 1) continue;
      const x = lerp(140, ex - er, ein(p) * .4 + p * .6);
      for (let j = 0; j < 22; j++) disc(x - j * 7, ey + Math.sin((x - j * 7) * .07) * 9, 3.2 - j * .11, COL.warmHi, (1 - j / 22) * Math.sin(p * Math.PI) * .9);
      point(x, ey, 7, COL.warmHi, Math.sin(p * Math.PI) * 1.1, 7);
    }
    const hk = after(t, tHeat - .3, 1.0);
    if (hk > 0) for (let i = 0; i < 20; i++) {
      const an = -1.25 + (i / 19) * 2.5 + (i % 2) * .05, p = ((t - tHeat) * .32 + i * .137) % 1;
      if (p < 0) continue;
      const d = er + 10 + p * 300;
      const x = ex + Math.cos(an) * d, y = ey + Math.sin(an) * d;
      disc(x, y, 3, COL.heat, hk * (1 - p) * .9); glow(x, y, 16, COL.heat, hk * (1 - p) * .4);
    }
    const tw0 = Wt('p4', 'twenty');
    label('1 IN', 300, ey - 46, after(t, tw0 - .3, .8), { color: COL.warmHi, dim: .9 });
    label('20 OUT', ex + 430, ey - 46, after(t, tw0 + .2, .8), { color: COL.heat, dim: .9 });
    label('PARTICLES OF LIGHT', ex + 430, ey - 18, after(t, tw0 + .2, .8) * .8, { size: 13 });
    const tO = Wt('p5', 'order');
    label('ORDER  →  DISORDER', ex + 430, ey + 40, after(t, tO - .2, .9) * (1 - after(t, S('p6'), 1)), { dim: .55 });
    [['leaf', 'every leaf', -210, -170], ['heartbeat', 'every heartbeat', 0, -205], ['thought', 'every thought', 210, -170]].forEach(([w, s, dx, dy]) => {
      rise(s, ex + dx, ey + dy, t, Wt('p5', w) - .25, { size: 26, weight: 300, color: COL.warmHi, a: .9 * (1 - after(t, S('p6') + .5, 1.2)) });
    });
    // and here, the universe wonders
    const kw = after(t, S('p6') + .2, 2.0);
    point(ex - er * .45, ey - er * .55, 3 + 4 * kw, COL.warm, kw, 10);
  }
  wordsBlock(spoken('p6', 'We are what the universe looks like when its rules begin to wonder about themselves.'), CX, 905, 1300, 60, { t, size: 42, weight: 300, hi: { wonder: COL.warm } });
};

// ================= III · TWO VIEWS =================
SCENES.views = (t, sc) => {
  const tbl = Math.min(after(t, S('v3') - .4, 1.4), 1 - after(t, S('v6') - .3, 1.4));
  const cxr = CX, cyr = lerp(CY - 10, 215, tbl), R = lerp(230, 70, tbl);
  const kIn = after(t, S('v1') - .2, 1.6);
  const tOut1 = Wt('v2', 'outside'), tIn1 = Wt('v2', 'inside');
  const tOut2 = Wt('v6', 'outside'), tIn2 = Wt('v6', 'inside'), tSee = Wt('v6', 'inside', 2);
  const outK = Math.max(win(t, tOut1 - .2, S('v3') - .2, .6, .8), win(t, tOut2 - .2, sc.last + 2, .6, .8));
  const inK = Math.max(win(t, tIn1 - .2, S('v3') - .2, .6, .8), after(t, tIn2 - .2, .8));
  ring(cxr, cyr, R, COL.cool, kIn * (.5 + .4 * outK), 2);
  glow(cxr, cyr, R * 1.1, COL.warm, kIn * (.12 + .25 * inK));
  // field lines outside the world: the laws
  for (let i = 0; i < 3; i++) {
    ctx.save(); ctx.translate(cxr, cyr); ctx.rotate(t * .04 * (i % 2 ? 1 : -1) + i);
    ring(0, 0, R * (1.25 + i * .22), COL.cool, kIn * outK * (.22 - i * .05), 1.2, [2, 14 + i * 6]);
    ctx.restore();
  }
  const lab = 1 - tbl;
  label('FROM THE OUTSIDE', CX - 520, CY - 30, win(t, tOut1 - .2, S('v3') - .3, .6, .6), { color: COL.cool, dim: .95 });
  rise('laws', CX - 520, CY + 22, t, tOut1 + .2, { size: 46, weight: 200, color: COL.cool, a: lab });
  label('FROM THE INSIDE', CX, CY - 30, win(t, tIn1 - .2, S('v3') - .3, .6, .6), { color: COL.warm, dim: .95 });
  rise('reasons', CX, CY + 22, t, tIn1 + .2, { size: 46, weight: 200, color: COL.warm, a: lab });
  // the table
  if (tbl > 0) {
    seg(CX, 340, CX, 820, COL.ink, .12 * tbl, 1);
    label('THE UNIVERSE', CX - 330, 350, tbl, { color: COL.cool, dim: .95 });
    label('US', CX + 330, 350, tbl, { color: COL.warm, dim: .95 });
    const rows = [
      ['v3', 'favorites', 'No favorites', 'personal', 'Everything is personal'],
      ['v4', 'down', 'Runs down', 'build', 'Builds, repairs, keeps'],
      ['v5', 'should', 'No should', 'do', 'We do'],
    ];
    rows.forEach(([k, wl, l, wr, r], i) => {
      const y = 465 + i * 135;
      rise(l, CX - 330, y, t, Wt(k, wl) - .3, { size: 42, weight: 300, a: tbl * .9 });
      rise(r, CX + 330, y, t, Wt(k, wr) - .3, { size: 42, weight: 300, color: COL.warmHi, a: tbl });
    });
    let sx = CX + 330 - tw('this child   ·   this song   ·   this place', { size: 22, weight: 400, fam: 'body' }) / 2;
    [['child', 'this child'], ['song', 'this song'], ['place', 'this place']].forEach(([w, s], i) => {
      rise(s + (i < 2 ? '   ·' : ''), sx, 515, t, Wt('v3', w) - .2, { size: 22, weight: 400, fam: 'body', align: 'left', a: tbl * .55 });
      sx += tw(s + '   ·   ', { size: 22, weight: 400, fam: 'body' });
    });
  }
  // one reality: outside and inside
  label('OUTSIDE', CX - R - 80, CY - 10, win(t, tOut2 - .1, sc.last + 2, .6, .8) * (1 - tbl), { color: COL.cool, dim: .9, align: 'right' });
  label('INSIDE', CX, CY + 60, win(t, tIn2 - .1, sc.last + 2, .6, .8) * (1 - tbl), { color: COL.warm, dim: .9 });
  label('ONE REALITY', CX, CY + R + 60, after(t, Wt('v6', 'reality') - .2, .9) * (1 - tbl), { dim: .8 });
  const ks = after(t, tSee - .3, 1.6);
  point(CX, CY - 10, 6 * ks, COL.warm, ks, 12);
};
