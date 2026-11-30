// Renders the film's pictures with the test browser.
//   node tools/render.js stills <timeline.json> <outdir> <t1,t2,...> [debug]   -> one PNG per time
//   node tools/render.js video  <timeline.json> <out.mp4> <fromFrame> <toFrame> -> an H.264 piece
const { chromium } = require('playwright');
const { spawn } = require('child_process');
const fs = require('fs'), path = require('path');
const FPS = 30;
(async () => {
  const [mode, tlPath, out, a, b] = process.argv.slice(2);
  const tl = JSON.parse(fs.readFileSync(tlPath, 'utf8'));
  const browser = await chromium.launch({ args: ['--font-render-hinting=none'] });
  const page = await browser.newPage({ viewport: { width: 1920, height: 1080 }, deviceScaleFactor: 1 });
  const errs = [];
  page.on('pageerror', e => errs.push(String(e)));
  page.on('console', m => { if (m.type() === 'error') errs.push(m.text()); });
  await page.goto('file://' + path.resolve(__dirname, '../film/film.html'));
  await page.evaluate(async () => { await document.fonts.load('200 40px "Inter Display"'); await document.fonts.load('300 40px "Inter Display"'); await document.fonts.load('500 20px "Inter"'); await document.fonts.ready; });
  await page.evaluate(t => window.setTimeline(t), tl);
  if (mode === 'stills') {
    fs.mkdirSync(out, { recursive: true });
    await page.evaluate(d => window.setDebug(d), process.argv[7] === 'debug');
    for (const t of a.split(',').map(Number)) {
      await page.evaluate(t => window.renderAt(t), t);
      await page.screenshot({ path: path.join(out, `t${t.toFixed(2).padStart(7, '0')}.png`) });
    }
  } else {
    const from = +a, to = +b;
    const ff = spawn('ffmpeg', ['-y', '-loglevel', 'error', '-f', 'image2pipe', '-framerate', String(FPS), '-c:v', 'png', '-i', '-',
      '-vf', 'scale=out_color_matrix=bt709:out_range=tv,format=yuv420p', '-c:v', 'libx264', '-preset', process.env.X264_PRESET || 'slow', '-crf', process.env.X264_CRF || '19',
      '-x264-params', 'aq-mode=3:keyint=150', '-colorspace', 'bt709', '-color_primaries', 'bt709', '-color_trc', 'bt709', '-r', String(FPS), out]);
    ff.stderr.on('data', d => process.stderr.write(d));
    const t0 = Date.now();
    for (let f = from; f < to; f++) {
      await page.evaluate(t => window.renderAt(t), f / FPS);
      const buf = await page.screenshot({ type: 'png' });
      if (!ff.stdin.write(buf)) await new Promise(r => ff.stdin.once('drain', r));
      if ((f - from) % 300 === 0) process.stderr.write(`[${path.basename(out)}] ${f - from}/${to - from} ${((Date.now() - t0) / 1000).toFixed(0)}s\n`);
    }
    ff.stdin.end();
    await new Promise(r => ff.on('close', r));
  }
  const bad = await page.evaluate(() => window.ERR.slice(0, 30));
  if (bad.length || errs.length) console.log('PROBLEMS', JSON.stringify([...new Set(bad)]), errs.slice(0, 5));
  await browser.close();
})();
