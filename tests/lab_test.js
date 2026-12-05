// WG1: the phone lab's plain numbers (web/lab/lab_core.js) and the tool that keeps a run (tools/lab_add.py).
//   node tests/lab_test.js
const assert = require('assert');
const fs = require('fs'), os = require('os'), path = require('path'), cp = require('child_process');
const L = require('../web/lab/lab_core.js');

assert.strictEqual(L.median([3, 1, 2]), 2);
assert.strictEqual(L.median([4, 1, 2, 3]), 2.5);
assert.ok(Number.isNaN(L.median([])));
assert.strictEqual(L.fmt(NaN), 'n/a');

// a curve that is straight, then three times steeper after 900 k triangles: the jump is found there
const counts = [250e3, 500e3, 750e3, 900e3, 1.0e6, 1.25e6, 1.5e6];
const flat = counts.map((c) => c / 1e6 * 2);
assert.strictEqual(L.findJump(counts, flat), null);
const bent = counts.map((c) => (c <= 900e3 ? c / 1e6 * 2 : 1.8 + (c - 900e3) / 1e6 * 6));
const j = L.findJump(counts, bent);
assert.ok(j && j.at === 900e3 && j.factor > 2.5, JSON.stringify(j));

// the heat curve: ten seconds at 5 ms, then a phone that heats up to 7 ms
const series = Array.from({ length: 120 }, (_, i) => (i < 30 ? 5 : 7));
const h = L.heatSummary(series);
assert.strictEqual(h.first, 5);
assert.strictEqual(h.last, 7);
assert.ok(Math.abs(h.slowerPct - 40) < 0.01);
assert.strictEqual(L.heatSummary([1, 2, 3]), null);

// summary and table from a small run
const run = {
  lab: 1, id: '20261205T000000Z', device: { vendor: 'apple', architecture: 'common-3' }, userAgent: 'iPhone',
  results: {
    triangles: { countSweep: { indexed: { counts, ms: flat, msPerMtri: flat.map((m, i) => m / (counts[i] / 1e6)), jump: j } }, sizeSweep: {} },
    discard: { opaque: { ms: 2 }, sampled: { ms: 2.5 }, cutout: { ms: 5 }, cards: 100 },
    cook: { sizes: [{ cells: 513, one: { ms: 1000 }, four: { ms: 1100 }, same: true }], parallel: 1.1 },
    heat: { summary: h },
  },
};
const s = L.summarize(run);
assert.strictEqual(s.discard_cost_x, 2.5);
assert.strictEqual(s.cook_513_1_ms, 1000);
assert.strictEqual(s.cook_parallel, 1.1);
assert.strictEqual(s.tile_flush_indexed_at, 900e3);
assert.ok(Math.abs(s.heat_slower_pct - 40) < 0.01);
assert.ok(L.tableRows(run).length >= 4);
// the chip's own timers are the headline when there are any (Safari rounds the page's clock to a millisecond)
assert.strictEqual(L.pick({ ms: 1, gpuMs: 0.4 }), 0.4);
assert.strictEqual(L.pick({ ms: 1, gpuMs: null }), 1);
const withGpu = L.summarize({ results: { discard: { opaque: { ms: 1, gpuMs: 0.5 }, cutout: { ms: 1, gpuMs: 1 }, sampled: { ms: 1 }, opaqueX8: { ms: 2, gpuMs: 1 }, cutoutX8: { ms: 3, gpuMs: 3 } } } });
assert.strictEqual(withGpu.discard_cost_x, 2);
assert.strictEqual(withGpu.discard_x8_cost_ms, 2);
run.summary = s;

// lab_add.py keeps it, once, and does not take a run that is not the lab's
const tmp = fs.mkdtempSync(path.join(os.tmpdir(), 'lab-'));
const file = path.join(tmp, 'r.json');
fs.writeFileSync(file, 'Here it is:\n' + JSON.stringify(run) + '\n');
const root = path.join(__dirname, '..');
const raw = path.join(root, 'perf/lab/raw', run.id + '.json');
const runs = path.join(root, 'perf/lab/runs.md');
const had = fs.existsSync(runs) ? fs.readFileSync(runs, 'utf8') : null;
try {
  cp.execFileSync('python3', ['tools/lab_add.py', file], { cwd: root });
  run.summary.marker = 1;
  fs.writeFileSync(file, JSON.stringify(run));
  cp.execFileSync('python3', ['tools/lab_add.py', file], { cwd: root });   // kept again: replaces, never doubles
  const md = fs.readFileSync(runs, 'utf8');
  assert.strictEqual(md.split(`| ${run.id} |`).length, 2, 'one line, not two');
  assert.ok(JSON.parse(fs.readFileSync(raw, 'utf8')).lab === 1);
  fs.writeFileSync(file, '{"nothing": 1}');
  assert.notStrictEqual(cp.spawnSync('python3', ['tools/lab_add.py', file], { cwd: root }).status, 0);
} finally {
  fs.rmSync(raw, { force: true });
  if (had === null) fs.rmSync(runs, { force: true }); else fs.writeFileSync(runs, had);
  fs.rmSync(tmp, { recursive: true, force: true });
}
console.log('lab_test: ok');
