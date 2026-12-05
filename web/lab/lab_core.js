// The phone lab's plain numbers (WG1, docs/LAB.md): medians, where a curve jumps, the heat curve's summary, the
// flat `summary` a run is kept by, and the table the page shows. No graphics here, so `node tests/lab_test.js`
// checks every line of it in a second.
(function (root) {
  'use strict';

  const median = (a) => {
    const v = a.filter((x) => Number.isFinite(x)).sort((x, y) => x - y);
    if (!v.length) return NaN;
    const m = v.length >> 1;
    return v.length % 2 ? v[m] : (v[m - 1] + v[m]) / 2;
  };

  // The headline time of a measurement: the chip's own timers when the browser has them (Safari rounds the page's
  // clock to about a millisecond), else the time from outside.
  const pick = (o) => (o && o.gpuMs !== null && o.gpuMs !== undefined ? o.gpuMs : o && o.ms);

  // two measurements compared: both from the chip's timers, or both from outside, never one of each
  const pickPair = (a, b) => (a && b && a.gpuMs != null && b.gpuMs != null ? [a.gpuMs, b.gpuMs] : [a && a.ms, b && b.ms]);

  const fmt = (n, d = 2) => (Number.isFinite(n) ? n.toFixed(d) : 'n/a');

  // Where a time-against-count curve jumps: the first count after which each extra triangle costs clearly more than
  // it did below (the tiler flushing). `counts` rise; `ms` is the time at each. Returns { at, factor } or null.
  // A jump is a step whose marginal cost (ms per triangle) is `ratio` times the median marginal cost before it.
  const sweepAt = (sw, n) => { const i = sw.counts.indexOf(n); return i < 0 ? undefined : (sw.gpuMs && sw.gpuMs[i] !== null && sw.gpuMs[i] !== undefined ? sw.gpuMs[i] : sw.ms[i]); };
  // the cost of one more million triangles: the line through the first and last counts of the sweep
  const slopeMsPerMtri = (sw) => { const t = sw.gpuMs && sw.gpuMs.every((x) => x !== null && x !== undefined) ? sw.gpuMs : sw.ms; const n = sw.counts.length - 1; return (t[n] - t[0]) / ((sw.counts[n] - sw.counts[0]) / 1e6); };

  function findJump(counts, ms, ratio = 1.6) {
    const marg = [];
    for (let i = 1; i < counts.length; i++) {
      const dc = counts[i] - counts[i - 1];
      marg.push(dc > 0 ? (ms[i] - ms[i - 1]) / dc : NaN);
    }
    for (let i = 2; i < marg.length; i++) {
      const base = median(marg.slice(0, i));
      if (base > 0 && marg[i] > base * ratio) return { at: counts[i], factor: marg[i] / base };
    }
    return null;
  }

  // The 10-minute curve: `series` is one number a second, the frame time in ms. Compares the first ten seconds with
  // the last sixty (or the last quarter of a short run) and says how much slower the phone got.
  function heatSummary(series) {
    const s = series.filter((x) => Number.isFinite(x));
    if (s.length < 8) return null;
    const head = s.slice(0, Math.min(10, s.length >> 1));
    const tail = s.slice(-Math.min(60, Math.max(4, s.length >> 2)));
    const first = median(head), last = median(tail);
    return { first, last, slowerPct: (last / first - 1) * 100, worst: Math.max(...s), seconds: s.length };
  }

  const stamp = (d) => d.toISOString().replace(/[-:]/g, '').replace(/\.\d+Z$/, 'Z');

  // The flat numbers a run is kept by in perf/lab/runs.md, read from the results the tests gave.
  function summarize(r) {
    const t = r.results || {};
    const S = {};
    const put = (k, v) => { if (v !== undefined && v !== null && !(typeof v === 'number' && !Number.isFinite(v))) S[k] = v; };
    const tri = t.triangles;
    if (tri) {
      for (const [k, key] of [['indexed', 'idx'], ['pulled', 'pull']]) {
        const sw = tri.countSweep?.[k];
        if (sw) put(`tri_${key}_900k_ms`, sweepAt(sw, 900e3));
        if (sw) put(`tri_${key}_ms_per_mtri`, slopeMsPerMtri(sw));
      }
      put('tile_flush_indexed_at', tri.countSweep?.indexed?.jump?.at);
      put('tile_flush_pulled_at', tri.countSweep?.pulled?.jump?.at);
    }
    const dis = t.discard;
    if (dis) {
      put('discard_opaque_ms', pick(dis.opaque));
      put('discard_sampled_ms', pick(dis.sampled));
      put('discard_cutout_ms', pick(dis.cutout));
      put('discard_cost_x', pick(dis.cutout) / pick(dis.opaque));
      if (dis.opaqueX8) put('discard_x8_cost_ms', pick(dis.cutoutX8) - pick(dis.opaqueX8));
    }
    const astc = t.astc;
    if (astc) {
      put('astc_supported', !!astc.supported);
      put('astc4_upload_mbps', astc.formats?.['astc-4x4-unorm']?.uploadMBps);
      put('rgba8_upload_mbps', astc.formats?.rgba8unorm?.uploadMBps);
      put('astc4_sample_gtexels', astc.formats?.['astc-4x4-unorm']?.gtexelsPerS);
      put('rgba8_sample_gtexels', astc.formats?.rgba8unorm?.gtexelsPerS);
    }
    const cmp = t.compact;
    if (cmp) {
      for (const [k, key] of [['n100k', '100k'], ['n1m', '1m']]) {
        if (!cmp[k]) continue;
        const [g, n] = pickPair(cmp[k].perGroup, cmp[k].perItem);
        put(`compact_${key}_group_ms`, g);
        put(`compact_${key}_naive_ms`, n);
      }
      put('compact_ok', cmp.ok);
    }
    const lv = t.leaves;
    if (lv) {
      put('leaves_solid_ms', pick(lv.solid));
      put('leaves_outline_ms', pick(lv.outline));
      put('leaves_card_ms', pick(lv.card));
    }
    const ld = t.load;
    if (ld) {
      put('load_survived_mb', ld.survivedMB);
      put('load_ok', ld.ok);
    }
    const ck = t.cook;
    if (ck && ck.sizes) {
      for (const c of ck.sizes || []) {
        put(`cook_${c.cells}_1_ms`, c.one?.ms);
        put(`cook_${c.cells}_4_ms`, c.four?.ms);
      }
      put('cook_parallel', ck.parallel);
    }
    const h = t.heat;
    if (h && h.summary) {
      put('heat_first_ms', h.summary.first);
      put('heat_last_ms', h.summary.last);
      put('heat_slower_pct', h.summary.slowerPct);
    }
    return S;
  }

  // The plain table: rows of [what, value, what it means]. The page and `copy results` show the same rows.
  function tableRows(r) {
    const rows = [];
    const t = r.results || {};
    const tri = t.triangles;
    if (tri && tri.countSweep) {
      for (const k of ['indexed', 'pulled']) {
        const s = tri.countSweep[k];
        if (!s) continue;
        rows.push([`Triangles, ${k}, 4 px² each`, s.counts.map((c, i) => `${(c / 1e6).toFixed(2)}M: ${fmt(sweepAt(s, c))} ms`).join(' · '), s.jump ? `the cost jumps near ${(s.jump.at / 1e6).toFixed(2)}M triangles (×${fmt(s.jump.factor, 1)} a triangle)` : 'no jump found up to the top count']);
      }
    }
    if (tri?.sizeSweep) {
      for (const k of ['indexed', 'pulled']) {
        const s = tri.sizeSweep[k];
        if (s) rows.push([`Triangles, ${k}, by size`, s.areas.map((a, i) => `${a} px²: ${fmt(s.gpuMs && s.gpuMs[i] != null ? s.gpuMs[i] : s.ms[i])} ms`).join(' · '), `${s.count / 1000}k triangles each (the chip's own timer where there is one)`]);
      }
    }
    const dis = t.discard;
    if (dis && dis.opaque) rows.push(['discard (The Woods stand-in)', `solid ${fmt(pick(dis.opaque), 3)} ms · cut-out ${fmt(pick(dis.cutout), 3)} ms · sampled, never cut ${fmt(pick(dis.sampled), 3)} ms` + (dis.opaqueX8 ? ` · eight times as thick: solid ${fmt(pick(dis.opaqueX8), 3)}, cut-out ${fmt(pick(dis.cutoutX8), 3)} ms` : ''), `${dis.cards} cards, about ${dis.layers} screens deep`]);
    const astc = t.astc;
    if (astc && !astc.error) {
      if (!astc.supported) rows.push(['ASTC', 'not offered', 'Safari does not give texture-compression-astc here']);
      for (const [name, f] of Object.entries(astc.formats || {})) if (!f.error) rows.push([`Texture ${name}`, `copy ${fmt(f.uploadMBps, 0)} MB/s · write ${fmt(f.writeMBps, 0)} MB/s · sample ${fmt(f.sampleMs)} ms`, `${fmt(f.gtexelsPerS, 1)} Gtexel/s, ${fmt(f.bitsPerTexel, 2)} bits a texel`]);
    }
    const cmp = t.compact;
    if (cmp && !cmp.error) for (const [k, v] of Object.entries(cmp)) if (v && v.perGroup) rows.push([`Compact ${k}`, `one atomic a workgroup ${fmt(pickPair(v.perGroup, v.perItem)[0], 3)} ms · one a item ${fmt(pickPair(v.perGroup, v.perItem)[1], 3)} ms`, cmp.ok ? 'counts checked: right' : 'COUNTS WRONG']);
    const lv = t.leaves;
    if (lv && lv.solid) rows.push(['Leaves', `solid leaves ${fmt(pick(lv.solid), 3)} ms (${lv.solid?.tris} tris) · clump outlines ${fmt(pick(lv.outline), 3)} ms (${lv.outline?.tris}) · cut-out cards ${fmt(pick(lv.card), 3)} ms (${lv.card?.tris})`, 'same covered area']);
    const ld = t.load;
    if (ld && ld.stages) rows.push(['GPU load', ld.stages.map((s) => `${s.mb} MB ${s.ok ? 'ok' : 'FAILED'}`).join(' · '), ld.ok ? 'the tab survived 150 MB' : (ld.note || 'did not reach 150 MB')]);
    const ck = t.cook;
    if (ck && ck.sizes) {
      for (const c of ck.sizes || []) rows.push([`World cook ${c.cells}²`, `1 worker ${fmt(c.one?.ms, 0)} ms · 4 workers ${c.four ? fmt(c.four.ms, 0) + ' ms' : 'not run'}`, c.same === false ? 'checksums differ' : '']);
      rows.push(['Threads', ck.parallel === undefined ? '' : `4 cooks at once took ×${fmt(ck.parallel, 2)} of one`, ck.parallel < 1.5 ? 'Safari runs workers in parallel' : 'workers share the cores badly']);
    }
    const h = t.heat;
    if (h?.summary) rows.push(['Heat', `first 10 s ${fmt(h.summary.first)} ms · last minute ${fmt(h.summary.last)} ms`, `${fmt(h.summary.slowerPct, 1)}% slower after ${h.summary.seconds} s`]);
    return rows;
  }

  const api = { median, pick, fmt, findJump, heatSummary, summarize, tableRows, stamp };
  if (typeof module !== 'undefined' && module.exports) module.exports = api;
  else root.LabCore = api;
})(typeof window !== 'undefined' ? window : globalThis);
