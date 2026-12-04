// Bounced light keeps up (the light cache, relit on the graphics chip): the
// Dark Room plays, then its moving bulb goes out (its own script, changed).
// With the exposure held still (cam.minEv = cam.maxEv = 0), the picture 24
// frames after (three sweeps of the probes, under half a second on the phone)
// must already be within a tenth of how dark it ends up (120 frames after):
// the bounce went out with the bulb, it didn't linger.
//   serve site/ on a port, then: xvfb-run -a node tools/cache_check.js http://localhost:8125
const { chromium } = require('playwright');
const fs = require('fs');
const path = require('path');
(async () => {
  const base = process.argv[2] || 'http://localhost:8125';
  const exe = fs.readdirSync('/opt/pw-browsers').filter((d) => d.startsWith('chromium-'))[0];
  const b = await chromium.launch({ headless: false, executablePath: `/opt/pw-browsers/${exe}/chrome-linux64/chrome`,
    args: ['--enable-unsafe-webgpu', '--enable-features=Vulkan', '--use-vulkan=swiftshader', '--use-webgpu-adapter=swiftshader', '--disable-vulkan-surface'] });
  const p = await b.newPage({ viewport: { width: 320, height: 240 }, deviceScaleFactor: 1 });
  const errors = [];
  p.on('pageerror', (e) => errors.push(String(e)));
  p.on('console', (m) => { if (m.type() === 'error' && !m.text().includes('Failed to load resource')) errors.push(m.text()); });
  await p.addInitScript(() => { let shown = null; Object.defineProperty(window, 'loopShown', { configurable: true, get() { return shown && (() => { window.loopFirstFrame = true; shown(); }); }, set(f) { shown = f; } }); });
  await p.goto(`${base}/?quality=0&res=1&ui=0#dark_room`);
  await p.waitForFunction(() => window.loopFirstFrame === true, null, { timeout: 280000 });
  const set = (id, v) => p.evaluate(([id, v]) => {
    const M = window.Module, put = (s) => { const n = M.lengthBytesUTF8(s) + 1, q = M._malloc(n); M.stringToUTF8(s, q, n); return q; };
    const a = put(id), c = put(v); M._loop_set_setting(a, c); M._free(a); M._free(c);
  }, [id, v]);
  const st = () => p.evaluate(() => JSON.parse(window.Module.UTF8ToString(window.Module._loop_stats())));
  const untilFrames = async (n) => { const f0 = (await st()).frames; for (let i = 0; i < 2400 && (await st()).frames < f0 + n; i++) await p.waitForTimeout(50); };
  const untilTime = async (t) => { for (let i = 0; i < 2400 && (await st()).time < t; i++) await p.waitForTimeout(50); };
  // the picture's mean brightness (0..255) from a screenshot
  const bright = async () => {
    const png = await p.screenshot();
    return p.evaluate(async (b64) => {
      const img = new Image(); img.src = 'data:image/png;base64,' + b64; await img.decode();
      const c = new OffscreenCanvas(img.width, img.height), g = c.getContext('2d'); g.drawImage(img, 0, 0);
      const d = g.getImageData(0, 0, img.width, img.height).data; let s = 0;
      for (let i = 0; i < d.length; i += 4) s += d[i] + d[i + 1] + d[i + 2];
      return s / (d.length / 4) / 3;
    }, png.toString('base64'));
  };
  // the Dark Room's script, its bulb put out at 25 seconds (moving all the while)
  const src = fs.readFileSync(path.join(__dirname, '..', 'site', 'scenes', 'dark_room.loop'), 'utf8') +
    '\nevery 1 / 30 s\n  bulb.lumens = 800 if time() < 25 else 0\n';
  // gathered with its library pieces as the page does (LoopUI.assemble), then run
  await p.evaluate(async (own) => {
    const fetchScene = async (n) => (await fetch('scenes/' + encodeURIComponent(n) + '.loop')).text();
    const s = (await window.LoopUI.assemble(own, fetchScene)).text;
    const M = window.Module, n = M.lengthBytesUTF8(s) + 1, q = M._malloc(n); M.stringToUTF8(s, q, n); M._loop_run_script(q); M._free(q);
  }, src);
  // the exposure held still (after the script: a scene starts with its own settings)
  await set('cam.minEv', '0'); await set('cam.maxEv', '0');
  await untilTime(18);
  if ((await st()).time >= 25) errors.push('the fire went out before it was measured lit (frames too slow)');
  const lit = await bright();
  await untilTime(25);
  await untilFrames(24);
  const soon = await bright();
  await untilFrames(96);
  const after = await bright();
  const fell = lit - after;
  const ok = fell > 1 && Math.abs(soon - after) < 0.1 * fell && !errors.length;
  console.log(`${ok ? 'ok  ' : 'FAIL'} the bulb went out: brightness ${lit.toFixed(1)} lit, ${soon.toFixed(1)} 24 frames after, ${after.toFixed(1)} 120 frames after (0..255)${errors.length ? ' · ' + errors.slice(0, 2).join(' | ') : ''}`);
  process.exitCode = ok ? 0 : 1;
  await b.close();
})();
