// WG2: reads the fingerprints the native and the WebAssembly cook printed (tools/land_bytes.sh) and says plainly
// whether every machine and every number of threads made the same land. Exit 1 if not.
//   node tools/land_bytes.js native.txt wasm.txt <pinned fingerprint of 129 cells, seed 1>
'use strict';
const fs = require('fs');
const [nativeFile, wasmFile, pinned] = process.argv.slice(2);
const read = (f) => fs.readFileSync(f, 'utf8').trim().split('\n').map((l) => {
  const [cells, seed, threads, fp, ms] = l.trim().split(/\s+/);
  return { cells: +cells, seed: +seed, threads: +threads, fp, ms: +ms };
});
const runs = { native: read(nativeFile), wasm: read(wasmFile) };
const byLand = new Map();
for (const [machine, list] of Object.entries(runs))
  for (const r of list) {
    const k = `${r.cells}² seed ${r.seed}`;
    if (!byLand.has(k)) byLand.set(k, []);
    byLand.get(k).push({ machine, ...r });
  }
let bad = 0;
console.log('land            native 1 thread   native 8         wasm 1           wasm 8           same?');
for (const [k, list] of byLand) {
  const cell = (m, t) => { const r = list.find((x) => x.machine === m && x.threads === t); return r ? `${r.fp.slice(0, 8)} ${String(Math.round(r.ms)).padStart(5)}ms` : 'missing'; };
  const same = list.every((r) => r.fp === list[0].fp) && list.length === 4;
  if (!same) bad++;
  console.log(`${k.padEnd(15)} ${cell('native', 1).padEnd(17)}${cell('native', 8).padEnd(17)}${cell('wasm', 1).padEnd(17)}${cell('wasm', 8).padEnd(17)}${same ? 'yes' : 'NO'}`);
}
const p = byLand.get('129² seed 1');
if (pinned && p && p[0].fp !== pinned) { bad++; console.log(`129² seed 1 is ${p[0].fp}, tests/land_test.cpp pins ${pinned}`); }
console.log(bad ? `${bad} lands differ` : 'every land the same to the byte, on both machines, with 1 and 8 threads');
process.exit(bad ? 1 : 0);
