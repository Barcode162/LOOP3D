// Times a scene's load and its first seconds in Chromium (WebGPU on SwiftShader):
// when the engine was ready, when the scene started, when its first frame
// showed, the engine's own load steps (loop_load_steps), and the frames after.
//   xvfb-run -a node tools/load_check.js <url> [seconds] [width] [height]
// SwiftShader draws on the processor, so its graphics-chip times are not the
// phone's; the main thread's times (load steps, CPU a frame, hitches) are real.
const { chromium } = require('playwright');
const fs = require('fs');
(async () => {
  const [url, secs = '12', w = '430', h = '932'] = process.argv.slice(2);
  const exe = fs.readdirSync('/opt/pw-browsers').filter((d) => d.startsWith('chromium-'))[0];
  const browser = await chromium.launch({
    headless: !process.env.DISPLAY,
    executablePath: `/opt/pw-browsers/${exe}/chrome-linux64/chrome`,
    args: ['--enable-unsafe-webgpu', '--enable-features=Vulkan', '--use-vulkan=swiftshader', '--use-webgpu-adapter=swiftshader', '--disable-vulkan-surface'],
  });
  const page = await browser.newPage({ viewport: { width: +w, height: +h } });
  const errors = [];
  page.on('console', (m) => { if (process.env.VERBOSE) console.log(m.type(), m.text().slice(0, 300)); if (m.type() === 'error' && !m.text().includes('Failed to load resource')) errors.push(m.text()); });
  page.on('pageerror', (e) => errors.push(String(e)));
  await page.addInitScript(() => {
    window.__t = { open: performance.now() };
    const hook = (name, key) => {
      let f = null;
      Object.defineProperty(window, name, {
        configurable: true,
        get() { return f && ((...a) => { if (!window.__t[key]) window.__t[key] = performance.now(); return f(...a); }); },
        set(v) { f = v; },
      });
    };
    hook('loopReady', 'ready');
    // the page's own fetches (the scene, its library entries, models): how many, and when the last ended
    const f0 = window.fetch;
    window.__fetches = 0;
    window.fetch = async (...a) => { window.__fetches++; const r = await f0(...a); window.__t.lastFetch = performance.now(); return r; };
    hook('loopStarted', 'started');
    hook('loopShown', 'shown');
    // every frame's gap, from the page's own clock
    window.__gaps = [];
    let last = 0;
    const tick = (t) => { if (last) window.__gaps.push(t - last); last = t; requestAnimationFrame(tick); };
    requestAnimationFrame(tick);
  });
  const t0 = Date.now();
  await page.goto(url);
  await page.waitForFunction(() => window.__t.shown, null, { timeout: 240000 }).catch(() => errors.push('no first frame in 240 s'));
  const shownAt = await page.evaluate(() => { window.__gaps = []; return window.__t; });
  const samples = [];
  for (let i = 0; i < +secs; i++) {
    await page.waitForTimeout(1000);
    samples.push(await page.evaluate(() => { try { return JSON.parse(Module.UTF8ToString(Module._loop_stats())); } catch (e) { return {}; } }));
  }
  const gaps = await page.evaluate(() => window.__gaps);
  const steps = await page.evaluate(() => { try { return Module._loop_load_steps ? Module.UTF8ToString(Module._loop_load_steps()) : ''; } catch (e) { return ''; } });
  const meter = await page.evaluate(() => { try { return Module.UTF8ToString(Module._loop_meter()); } catch (e) { return ''; } });
  const r = (x) => (x == null ? '-' : (x / 1000).toFixed(2) + ' s');
  const fetches = await page.evaluate(() => window.__fetches);
  console.log(`fetches: ${fetches}, the last ended at ${r(shownAt.lastFetch - shownAt.open)}`);
  console.log(`page open -> engine ready ${r(shownAt.ready - shownAt.open)}, -> scene started ${r(shownAt.started - shownAt.open)}, -> first frame ${r(shownAt.shown - shownAt.open)}  (wall ${((Date.now() - t0) / 1000).toFixed(1)} s)`);
  if (steps) console.log('load steps:', steps);
  gaps.sort((a, b) => a - b);
  const pct = (p) => gaps.length ? gaps[Math.min(gaps.length - 1, Math.floor(p * gaps.length))].toFixed(1) : '-';
  console.log(`after: ${gaps.length} page frames in ${secs} s, gap median ${pct(0.5)} ms, p95 ${pct(0.95)} ms, worst ${gaps.length ? gaps[gaps.length - 1].toFixed(0) : '-'} ms`);
  for (const s of samples) console.log(`  fps ${s.fps} cpu ${s.cpu} gpu ${s.gpu} scale ${s.scale} cacheWaiting ${s.cacheWaiting} probes ${s.cacheProbes} lampShadowDraws ${s.lampShadowDraws}`);
  console.log('meter:', meter);
  if (errors.length) console.log('problems:', errors.slice(0, 5).join(' | '));
  await browser.close();
})();
