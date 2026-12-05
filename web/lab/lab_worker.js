// One world-cook worker for the phone lab (WG1). The page starts four of these to see whether the phone really
// runs four workers at the same time. Each loads the cook (lab_cook.js, one file with its WebAssembly inside).
if (typeof createLabCook === 'undefined') importScripts('lab_cook.js');
let M = null;
onmessage = async (e) => {
  const d = e.data;
  try {
    if (d.cmd === 'init') {
      M = await createLabCook();
      postMessage({ ready: true });
    } else if (d.cmd === 'cook') {
      const t0 = performance.now();
      const sum = M._lab_cook(d.cells, d.seed) >>> 0;
      postMessage({ done: true, ms: performance.now() - t0, sum });
    }
  } catch (err) {
    postMessage({ error: String((err && err.message) || err) });
  }
};
