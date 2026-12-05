// The phone lab's page (WG1, docs/LAB.md): buttons, the plain table, the heat curve, and the world-cook test
// (which is not graphics: it starts workers). The graphics tests are in lab_gpu.js, the plain numbers in lab_core.js.
(function () {
  'use strict';
  const C = window.LabCore, G = window.LabGPU;
  const $ = (id) => document.getElementById(id);
  const params = new URLSearchParams(location.search);
  const small = params.has('small');                 // for the check on a slow test machine: 1/20 of everything
  const scale = small ? 0.05 : 1;
  const heatSeconds = Number(params.get('heat')) || (small ? 12 : 600);

  const state = { ctx: null, results: {}, errors: [], notes: [], running: false, stop: { stop: false }, hidden: false, logLines: [], when: new Date(), device: null };

  const log = (m) => {
    const line = `${((performance.now() - t0) / 1000).toFixed(1).padStart(6)} s  ${m}`;
    state.logLines.push(line);
    const el = $('log');
    el.textContent += line + '\n';
    el.scrollTop = el.scrollHeight;
  };
  const t0 = performance.now();

  // ------------------------------------------------------------ the world cook, in workers
  function makeWorker() {
    if (window.LAB_WORKER_SOURCE) return new Worker(URL.createObjectURL(new Blob([window.LAB_WORKER_SOURCE], { type: 'text/javascript' })));
    return new Worker('lab_worker.js');
  }
  const ask = (w, msg) => new Promise((res, rej) => {
    w.onmessage = (e) => (e.data.error ? rej(new Error(e.data.error)) : res(e.data));
    w.onerror = (e) => rej(new Error(e.message || 'worker error'));
    w.postMessage(msg);
  });

  async function cookTest(o) {
    const sizes = small ? [65, 129] : (o.full ? [257, 513, 1025] : [257, 513]);
    const out = {
      sizes: [], cores: navigator.hardwareConcurrency || null, isolated: !!window.crossOriginIsolated,
      sharedArrayBuffer: typeof SharedArrayBuffer !== 'undefined', workersAsked: 4,
    };
    const workers = [];
    try {
      for (let i = 0; i < 4; i++) workers.push(makeWorker());
      await Promise.all(workers.map((w) => ask(w, { cmd: 'init' })));
      log('World cook: four workers ready.');
      await ask(workers[0], { cmd: 'cook', cells: 33, seed: 9 });   // warm the first
      const ratios = [];
      for (const cells of sizes) {
        const a = performance.now();
        const one = await ask(workers[0], { cmd: 'cook', cells, seed: 1 });
        const oneMs = performance.now() - a;
        const b = performance.now();
        const four = await Promise.all(workers.map((w, i) => ask(w, { cmd: 'cook', cells, seed: i + 1 })));
        const fourMs = performance.now() - b;
        const row = { cells, one: { ms: oneMs, insideMs: one.ms }, four: { ms: fourMs, eachMs: four.map((f) => f.ms) }, same: four[0].sum === one.sum, checksum: one.sum };
        out.sizes.push(row);
        ratios.push(fourMs / oneMs);
        log(`World cook ${cells}²: one worker ${C.fmt(oneMs, 0)} ms, four at once ${C.fmt(fourMs, 0)} ms${row.same ? '' : ' (CHECKSUMS DIFFER)'}`);
        if (state.stop.stop) break;
      }
      out.parallel = C.median(ratios);
    } finally { workers.forEach((w) => w.terminate()); }
    return out;
  }

  // ------------------------------------------------------------ the test list
  const gpuTest = (id) => (o) => G.tests[id](state.ctx, log, o);
  const TESTS = [
    { id: 'triangles', name: 'Triangles a millisecond', secs: 40, quick: true, run: gpuTest('triangles') },
    { id: 'discard', name: 'What cut-out leaves cost', secs: 10, quick: true, run: gpuTest('discard') },
    { id: 'astc', name: 'Compressed textures (ASTC)', secs: 20, quick: true, run: gpuTest('astc') },
    { id: 'compact', name: 'Sorting out 100 000 items', secs: 8, quick: true, run: gpuTest('compact') },
    { id: 'leaves', name: 'Solid leaves or clumps', secs: 8, quick: true, run: gpuTest('leaves') },
    { id: 'load', name: 'A 150 MB load', secs: 10, quick: true, run: gpuTest('load') },
    { id: 'cook', name: 'The world cook, one worker and four', secs: 30, quick: true, cpu: true, run: (o) => cookTest(o) },
    { id: 'heat', name: 'The heat curve (10 minutes)', secs: heatSeconds, quick: false, run: (o) => G.tests.heat(state.ctx, log, Object.assign({ seconds: heatSeconds, signal: state.stop, onTick: drawHeat }, o)) },
  ];

  // ------------------------------------------------------------ the page
  function renderTable() {
    const rows = C.tableRows({ results: state.results });
    const body = $('rows');
    body.innerHTML = '';
    for (const [a, b, c] of rows) {
      const tr = document.createElement('tr');
      for (const [i, text] of [a, b, c].entries()) {
        const td = document.createElement('td');
        td.textContent = text;
        if (i === 0) td.className = 'k';
        if (i === 2) td.className = 'note';
        tr.appendChild(td);
      }
      body.appendChild(tr);
    }
    $('results').hidden = rows.length === 0;
  }

  function renderDevice() {
    const d = state.device;
    if (!d) return;
    const has = (f) => d.features.includes(f);
    const yes = (b) => (b ? 'yes' : 'no');
    const L = d.limits;
    const rows = [
      ['Graphics chip', [d.vendor, d.architecture, d.device, d.description].filter(Boolean).join(' · ') || 'the browser does not say'],
      ['Chip timers (timestamp-query)', yes(has('timestamp-query'))],
      ['Half-precision maths (shader-f16)', yes(has('shader-f16'))],
      ['Filtered 32-bit textures (float32-filterable)', yes(has('float32-filterable'))],
      ['ASTC textures', yes(has('texture-compression-astc'))],
      ['Subgroups', yes(has('subgroups'))],
      ['Storage buffers a stage', L.maxStorageBuffersPerShaderStage],
      ['Largest storage buffer', L.maxStorageBufferBindingSize ? Math.round(L.maxStorageBufferBindingSize / 1048576) + ' MB' : ''],
      ['Largest buffer', L.maxBufferSize ? Math.round(L.maxBufferSize / 1048576) + ' MB' : ''],
      ['Workgroup memory', L.maxComputeWorkgroupStorageSize ? (L.maxComputeWorkgroupStorageSize / 1024) + ' KB' : ''],
      ['Largest texture', L.maxTextureDimension2D],
      ['Texture layers', L.maxTextureArrayLayers],
      ['Phone cores', navigator.hardwareConcurrency || 'unknown'],
      ['Cores can share memory (isolated page)', yes(window.crossOriginIsolated)],
      ['Screen', `${screen.width} x ${screen.height} at ×${window.devicePixelRatio}`],
      ['Empty submit costs', C.fmt(d.baselineMs, 2) + ' ms'],
    ];
    const body = $('device');
    body.innerHTML = '';
    for (const [k, v] of rows) {
      const tr = document.createElement('tr');
      const a = document.createElement('td'), b = document.createElement('td');
      a.className = 'k'; a.textContent = k; b.textContent = String(v);
      tr.append(a, b);
      body.appendChild(tr);
    }
    $('devicebox').hidden = false;
  }

  function drawHeat(series) {
    const cv = $('heat');
    cv.hidden = false;
    const dpr = Math.min(window.devicePixelRatio || 1, 3);
    const w = cv.clientWidth, h = 140;
    cv.width = w * dpr; cv.height = h * dpr;
    const g = cv.getContext('2d');
    g.scale(dpr, dpr);
    g.fillStyle = '#111'; g.fillRect(0, 0, w, h);
    if (series.length < 2) return;
    const lo = Math.min(...series) * 0.9, hi = Math.max(...series) * 1.05;
    g.strokeStyle = '#ffd27a'; g.lineWidth = 1.5; g.beginPath();
    series.forEach((v, i) => {
      const x = 28 + (i / Math.max(series.length - 1, 1)) * (w - 36), y = h - 16 - ((v - lo) / Math.max(hi - lo, 1e-6)) * (h - 28);
      i ? g.lineTo(x, y) : g.moveTo(x, y);
    });
    g.stroke();
    g.fillStyle = '#999'; g.font = '10px -apple-system, sans-serif';
    g.fillText(C.fmt(hi, 1), 2, 12); g.fillText(C.fmt(lo, 1), 2, h - 18); g.fillText(series.length + ' s', w - 34, h - 3);
    $('heatnow').textContent = `${series.length} s · ${C.fmt(series[series.length - 1])} ms a frame`;
  }

  function persist() {
    try { localStorage.setItem('labResults', JSON.stringify({ when: state.when, results: state.results })); } catch (e) { /* private mode */ }
  }

  function fullResult() {
    const results = state.results;
    const r = {
      lab: 1, id: C.stamp(state.when), when: state.when.toISOString(), build: (document.querySelector('meta[name=loop-build]') || {}).content || '',
      userAgent: navigator.userAgent, device: state.device, notes: state.notes, errors: state.errors.concat(state.ctx ? state.ctx.errors : []),
      results, log: state.logLines,
    };
    r.summary = C.summarize(r);
    return r;
  }
  window.labResult = fullResult;

  async function runTests(list, opts = {}) {
    if (state.running) return;
    state.running = true; state.stop = { stop: false };
    state.when = new Date(); state.notes = []; state.errors = [];   // one run: its own id, its own notes
    document.body.classList.add('busy');
    $('stop').hidden = false;
    let lock = null;
    try { lock = await navigator.wakeLock.request('screen'); log('Screen kept awake.'); } catch (e) { log('The screen may go to sleep: keep touching it now and then.'); }
    try {
      if (!state.ctx) {
        log('Asking the browser for the graphics chip...');
        state.ctx = await G.init(log);
        state.device = G.deviceReport(state.ctx);
        renderDevice();
        log('Ready: ' + ([state.device.vendor, state.device.architecture].filter(Boolean).join(' ') || 'a graphics chip'));
      }
      for (const t of list) {
        if (state.stop.stop) { log('Stopped.'); break; }
        setStatus(`Running: ${t.name}`);
        state.hidden = document.hidden;
        const s = performance.now();
        try {
          const r = await t.run(Object.assign({ scale, full: opts.full, ceiling: opts.ceiling }, t.id === 'heat' ? {} : {}));
          r.seconds = (performance.now() - s) / 1000;
          if (state.hidden) { r.hiddenDuringRun = true; state.notes.push(`${t.id}: the page was in the background while it ran, so its numbers are not good`); }
          state.results[t.id] = r;
          log(`${t.name}: done in ${C.fmt(r.seconds, 1)} s`);
        } catch (e) {
          state.errors.push(`${t.id}: ${e.message}`);
          state.results[t.id] = state.results[t.id] || { error: e.message };
          log(`${t.name}: FAILED: ${e.message}`);
          if (state.ctx && state.ctx.lost) { log('The graphics device is gone; reload the page to go on.'); break; }
        }
        renderTable(); persist();
      }
      setStatus(state.stop.stop ? 'Stopped. Tap Copy results.' : 'Done. Tap Copy results and paste them into the chat.');
    } catch (e) {
      state.errors.push('start: ' + e.message);
      log('Could not start: ' + e.message);
      setStatus(e.message);
    } finally {
      if (lock) try { await lock.release(); } catch (e) { /* fine */ }
      state.running = false;
      document.body.classList.remove('busy');
      $('stop').hidden = true;
      $('copy').disabled = Object.keys(state.results).length === 0;
    }
  }

  const setStatus = (m) => { $('status').textContent = m; };

  async function copyResults() {
    const text = JSON.stringify(fullResult(), null, 1);
    $('json').value = text;
    $('jsonbox').hidden = false;
    try {
      await navigator.clipboard.writeText(text);
      setStatus(`Copied (${Math.round(text.length / 1024)} KB). Paste it into the chat.`);
    } catch (e) {
      $('json').focus(); $('json').select();
      try { document.execCommand('copy'); setStatus('Copied. Paste it into the chat.'); } catch (e2) { setStatus('Press and hold the text below, Select All, Copy.'); }
    }
  }

  function boot() {
    const list = $('tests');
    for (const t of TESTS) {
      const li = document.createElement('li');
      const b = document.createElement('button');
      b.textContent = t.name;
      const s = document.createElement('span');
      s.textContent = t.secs >= 90 ? `${Math.round(t.secs / 60)} min` : `${Math.round(t.secs)} s`;
      b.onclick = () => runTests([t]);
      li.append(b, s);
      list.appendChild(li);
    }
    $('quick').onclick = () => runTests(TESTS.filter((t) => t.quick));
    $('all').onclick = () => runTests(TESTS, { full: true });
    $('ceiling').onclick = () => runTests([TESTS.find((t) => t.id === 'load')], { ceiling: true });
    $('stop').onclick = () => { state.stop.stop = true; setStatus('Stopping after this step...'); };
    $('copy').onclick = copyResults;
    document.addEventListener('visibilitychange', () => { if (document.hidden) state.hidden = true; });
    $('copy').disabled = true;
    $('isolated').textContent = window.crossOriginIsolated ? 'yes' : 'no';
    let m = null;
    try { m = JSON.parse(localStorage.getItem('labLoadMarker') || 'null'); } catch (e) { /* none */ }
    if (m) {
      $('crash').hidden = false;
      $('crash').textContent = `Last time the page was loading ${m.mb} MB onto the graphics chip and did not come back: the tab was killed there. That is a real limit of this phone.`;
      state.notes.push(`the tab died while loading ${m.mb} MB (found on the next visit)`);
      try { localStorage.removeItem('labLoadMarker'); } catch (e) { /* none */ }
    }
    const auto = params.get('auto');
    if (auto) {
      const pick = auto === 'all' ? TESTS : auto === 'quick' ? TESTS.filter((t) => t.quick) : TESTS.filter((t) => auto.split(',').includes(t.id));
      runTests(pick, { full: auto === 'all' && !small });
    }
  }
  window.addEventListener('DOMContentLoaded', boot);
})();
