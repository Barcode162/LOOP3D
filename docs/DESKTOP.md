# Loop3D on the desktop: the engine as an app, like Unity

The owner's word (2026-12-04): "I want to open Looped on my desktop as a real full engine like Unity", and Electron
was fine with them. Chosen instead: **the same web engine, installed as an app** from its own site (a web app
card, `web/app/app.webmanifest`). Why: one engine, not a second build; free; no "unknown developer" warning (an
Electron download needs a paid Apple key to open cleanly on a Mac); it updates itself whenever the player is
published; and Electron would ship a whole second browser inside, an outside runtime. A downloadable file can
still come later if the owner wants one.

**How the owner installs it:** on the computer, open https://barcode162.github.io/LOOP3D/editor.html in **Chrome
or Edge** and click **Install** in the editor's top bar (or the install icon at the right of the address bar). Loop3D
then opens in its own window, from an icon in the Dock or Start menu. Safari on a Mac can do it with File → Add to
Dock, but Safari can't open folders on the computer (step 4), so Chrome or Edge is the one to use.

## The steps (one goal each; the three states are NORTH 4)

| # | Goal (what the owner sees) | State |
|---|---|---|
| 1 | Loop3D opens in its own window from an icon on the desktop | working (APP1, 2026-12-04) |
| 2 | It opens with no internet (the engine kept on the computer) | not started |
| 3 | A start screen like Unity Hub: your projects, New, Open | not started |
| 4 | Projects are real folders on the computer, opened and saved there | not started |
| 5 | The editor laid out like Unity: the scene, the list of things, the picked thing's settings, the library shelf, Play | not started |

## The parts

- `web/app/app.webmanifest`: the card. Name Loop3D, opens `editor.html` in its own window (`standalone`), black
  like the editor. Built to the site's root (`tools/build_site.sh`), so its scope is the whole site.
- `web/app/icon-*.png`: made from the J Production loop mark by `tools/app_icons.py` (run it again when the mark
  changes). 192 and 512 in a rounded square for the Dock and Start menu, a maskable 512, and 180 for Safari.
- The Install button (`web/editor/editor.html`): hidden until the browser offers installing, then one click.
- The test: `tests/editor_source_test.js` checks the card, that each icon is the size it says, and the links.
- The proof Chromium gives: `Page.getInstallabilityErrors` is empty on the built site.
- Later (step 2): the service worker `web/isolate.js` already sits over the whole site (it adds the headers the
  many-core player needs); keeping the engine for offline use grows there, one worker, not a second one.
