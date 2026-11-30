'use strict';
// The conductor: which scene is on screen at time t, its fade, the chapter cards, the sky between.
const SCENES = {};
const SKY = { open: 0, zoom: .26, rules: 0, spark: .55, views: .32, space: 0, time: .32, life: .28, have: .26, done: .5, inf: .32, point: .4, believe: .3, end: 0 };
let SCN = [], CHAPTERS = [], DEBUG = false;
const HOLD = { believe: 2.4 };   // seconds a scene stays after its last word (only where no chapter card follows)

function setTimeline(tl) {
  T = tl;
  const by = {};
  for (const [k, L] of Object.entries(T.lines)) (by[L.scene] = by[L.scene] || []).push(k);
  SCN = T.scenes.map(s => ({ id: s.id, title: s.title, keys: by[s.id] }));
  SCN.forEach((sc, i) => {
    sc.first = S(sc.keys[0]);
    sc.last = E(sc.keys[sc.keys.length - 1]);
    sc.newChapter = i > 0 && sc.title !== SCN[i - 1].title;
    sc.t0 = i ? SCN[i - 1].last + .9 : 0;
    sc.in = i === 0 ? 0 : sc.newChapter ? sc.first - .45 : SCN[i - 1].last + .5;
    sc.out = i < SCN.length - 1 ? sc.last + .25 + (HOLD[sc.id] || 0) : T.duration - 1.2;
    sc.t1 = sc.out + (i < SCN.length - 1 ? 1.0 : 1.2);
    sc.env = t => i === 0 ? smooth((sc.t1 - t) / 1.0) : win(t, sc.in, sc.t1, .9, 1.0);
  });
  CHAPTERS = [];
  for (const sc of SCN) {
    const c = CHAPTERS[CHAPTERS.length - 1];
    if (c && c.title === sc.title) c.to = sc.t1;
    else CHAPTERS.push({ title: sc.title, cardFrom: sc.t0, cardTo: sc.first + .35, from: sc.first + .6, to: sc.t1, card: sc.newChapter });
  }
}

function chapters(t) {
  for (const c of CHAPTERS) {
    if (!c.title.includes('·')) continue;
    const [num, name] = c.title.split(' · ');
    if (c.card) {
      const k = win(t, c.cardFrom, c.cardTo, .7, .6);
      if (k > 0) {
        txt(num, CX, CY - 52, { size: 22, weight: 500, fam: 'body', ls: 8, color: COL.warm, a: k * .9 });
        txt(name, CX, CY + 6, { size: 60, weight: 200, ls: 16, a: k, dy: (1 - k) * 6 });
        seg(CX - 40 * k, CY + 62, CX + 40 * k, CY + 62, COL.ink, .35 * k, 1.2);
      }
    }
    const tag = win(t, c.from, c.to - .6, 1.2, .8);
    if (tag > 0) {
      txt(num, 72, 66, { size: 15, weight: 600, fam: 'body', ls: 4, color: COL.warm, a: .55 * tag, align: 'left' });
      txt(name, 72 + tw(num, { size: 15, weight: 600, fam: 'body', ls: 4 }) + 16, 66, { size: 15, weight: 500, fam: 'body', ls: 4, a: .4 * tag, align: 'left' });
    }
  }
}

function renderAt(t) {
  GA = 1;
  ctx.setTransform(1, 0, 0, 1, 0, 0);
  ctx.globalAlpha = 1; ctx.globalCompositeOperation = 'source-over';
  ctx.fillStyle = '#03050a'; ctx.fillRect(0, 0, W, H);
  let num = 0, den = 0;
  for (const sc of SCN) { const e = sc.env(t); if (e > 0) { num += e * SKY[sc.id]; den += e; } }
  const lvl = den >= 1 ? num / den : num + (1 - den) * .3;
  sky(t, lvl);
  for (const sc of SCN) {
    if (!SCENES[sc.id] || t < sc.in - .05 || t > sc.t1 + .05) continue;
    const e = sc.env(t);
    if (e <= .002) continue;
    GA = e; ctx.save();
    SCENES[sc.id](t, sc);
    ctx.restore();
  }
  GA = 1; ctx.setTransform(1, 0, 0, 1, 0, 0);
  chapters(t);
  lens();
  if (DEBUG) {
    let cur = '';
    for (const [k, L] of Object.entries(T.lines)) if (t >= L.s - .1 && t <= L.e + .3) cur = k + '  ' + L.text.slice(0, 90);
    txt(`${t.toFixed(2)}s  ${cur}`, 20, H - 24, { size: 18, fam: 'body', weight: 500, color: [255, 80, 80], align: 'left' });
  }
}
window.setTimeline = setTimeline;
window.renderAt = renderAt;
window.ERR = ERR;
window.setDebug = d => { DEBUG = d; };
