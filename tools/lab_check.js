// Runs the phone lab (docs/LAB.md) in Chromium on SwiftShader, waits for "Done", prints its log and writes the run as JSON and a screenshot.
//   NODE_PATH=/opt/node-tools/node_modules xvfb-run -a node tools/lab_check.js <dir> "<query>" <out.json> <shot.png> [timeoutSeconds]
// <dir> holds index.html (tools/build_lab.sh <dir>, or a bundle from tools/lab_bundle.py); query: small&auto=quick  (docs/LAB.md)
const { chromium } = require('playwright');
const fs = require('fs'), http = require('http'), path = require('path');
(async () => {
  const [dir, query, out, shot, to = '600'] = process.argv.slice(2);
  const types = { '.html': 'text/html', '.js': 'text/javascript' };
  const srv = http.createServer((q, r) => {
    const f = path.join(dir, q.url.split('?')[0] === '/' ? 'index.html' : q.url.split('?')[0]);
    if (!fs.existsSync(f)) { r.writeHead(404); return r.end(); }
    r.writeHead(200, { 'content-type': types[path.extname(f)] || 'application/octet-stream' }); r.end(fs.readFileSync(f));
  }).listen(0);
  const port = srv.address().port;
  const exe = fs.readdirSync('/opt/pw-browsers').filter((d) => d.startsWith('chromium-'))[0];
  const browser = await chromium.launch({ headless: !process.env.DISPLAY, executablePath: `/opt/pw-browsers/${exe}/chrome-linux64/chrome`,
    args: ['--enable-unsafe-webgpu', '--enable-features=Vulkan', '--use-vulkan=swiftshader', '--use-webgpu-adapter=swiftshader', '--disable-vulkan-surface'] });
  const page = await browser.newPage({ viewport: { width: 430, height: 932 } });
  page.on('console', (m) => { if (m.type() === 'error') console.log('console error:', m.text().slice(0, 300)); });
  page.on('pageerror', (e) => console.log('PAGE ERROR', String(e)));
  await page.goto(`http://localhost:${port}/?${query}`);
  let seen = 0;
  const tick = setInterval(async () => { try { const t = await page.evaluate(() => document.getElementById('log').textContent); console.log(t.slice(seen).trimEnd()); seen = t.length; } catch (e) {} }, 3000);
  await page.waitForFunction(() => !document.body.classList.contains('busy') && document.getElementById('status').textContent.startsWith('Done'), null, { timeout: +to * 1000, polling: 1000 }).catch(() => console.log('timeout waiting'));
  clearInterval(tick);
  const r = await page.evaluate(() => window.labResult());
  fs.writeFileSync(out, JSON.stringify(r, null, 1));
  console.log('ERRORS', JSON.stringify(r.errors));
  await page.screenshot({ path: shot, fullPage: true });
  await browser.close(); srv.close();
})();
