# Loop3D on the desktop: the PC version, an app like Unity

**The owner's words (2026-12-04):** it is **the PC version** (never "the old editor"), and "forget the phone editor
for now": only the PC version is worked on. The phone layout stays as it is, untouched.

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

The owner's word (2026-12-04, with pictures of it): the first editor's computer layout (2026-11-05, replaced on
2026-11-06 by the phone-first rebuild) is what Loop3D should look like on a computer, "and better". So the layout
comes first, before working offline.

| # | Goal (what the owner sees) | State |
|---|---|---|
| 1 | Loop3D opens in its own window from an icon on the desktop | working (APP1) |
| 2 | On a computer, the editor opens in the PC version: menus, toolbar, Project and Outliner, Viewport and Script, Inspector and Look, Console, Timeline, Profiler and Content, the status bar, Project Settings | working (APP2) |
| 3 | The phone layout's tools move in: pick and drag in the Viewport with handles, the library shelf, undo with 200 versions kept, Play keeps changes | not started |
| 4 | The Studio, Logic, Film and Sound from the phone layout, as panels | not started |
| 5 | It opens with no internet (the engine kept on the computer) | not started |
| 6 | A start screen like Unity Hub: your projects, New, Open | not started |
| 7 | Projects are real folders on the computer, opened and saved there | not started |
| 8 | Polish: panels that glide, the picture filling its space, every setting working (220 of 250 today) | not started |

## The PC version and the phone layout: one editor, one engine

- **One engine, one page per layout.** `editor.html` is the phone layout (big buttons, one thumb). On a computer (a
  mouse and a window at least 1000 px wide) it sends you to `desk.html`, the PC version. `?layout=phone` or
  `?layout=desk` on either page chooses, and the choice is kept (`loop.layout` in the browser); Window → Phone
  layout goes back. Both load the same `engine.js`, the same `settings_schema.js` (the project's settings) and the
  same scenes, and keep script edits under the same name (`loop3d.script.<scene>`), so an edit made in one layout
  is there in the other.
- **The PC version's own parts** came back from the first editor as they were (`cb88328`): `desk.html`,
  `desk.css`, `desk_ui.js` (menus, docking, the settings store and windows), `desk_panels.js` (the panels),
  `desk.js` (commands, menus, toolbar, status bar). Its editor preferences (`desk_prefs.js`: theme, layouts, the
  view's overlays, the script editor, the console) are its own and kept apart (`loop3d.desk.prefs`), because the
  phone layout's preferences were rewritten for it. Every engine call it makes still exists (checked
  2026-12-04), so it runs on today's engine unchanged.
- **The check:** `tools/editor_check.js` runs the phone layout on a phone and a computer screen (with
  `?layout=phone`) and then the computer layout (`desk`): sent there, the nine menus, the toolbar, ten panels,
  the status bar, the scene ready, Project Settings, and `?layout=` both ways.

## The parts

- `web/app/app.webmanifest`: the card. Name Loop3D, opens `editor.html` in its own window (`standalone`), black
  like the editor. Built to the site's root (`tools/build_site.sh`), so its scope is the whole site.
- `web/app/icon-*.png`: made from the J Production loop mark by `tools/app_icons.py` (run it again when the mark
  changes). 192 and 512 in a rounded square for the Dock and Start menu, a maskable 512, and 180 for Safari.
- The Install button (`web/editor/editor.html`, and in `desk.html`'s menu bar): hidden until the browser offers installing, then one click.
- The test: `tests/editor_source_test.js` checks the card, that each icon is the size it says, and the links.
- The proof Chromium gives: `Page.getInstallabilityErrors` is empty on the built site.
- Later (step 2): the service worker `web/isolate.js` already sits over the whole site (it adds the headers the
  many-core player needs); keeping the engine for offline use grows there, one worker, not a second one.
