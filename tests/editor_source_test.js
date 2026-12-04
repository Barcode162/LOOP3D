// The editor's script edits (web/editor/source.js): run with `node tests/editor_source_test.js`.
// Every rewritten line is also checked by the engine itself when `build/loop` exists.
const S = require('../web/editor/source.js');
const fs = require('fs'), os = require('os'), path = require('path'), { execFileSync } = require('child_process');
let failed = 0, checks = 0;
const eq = (got, want, what) => {
  checks++;
  if (JSON.stringify(got) !== JSON.stringify(want)) { failed++; console.log('FAIL ' + what + '\n  got:  ' + JSON.stringify(got) + '\n  want: ' + JSON.stringify(want)); }
};

// numbers as people write them
eq(S.num(1.5), '1.5', 'num 1.5'); eq(S.num(2), '2', 'num 2'); eq(S.num(-0.0001), '0', 'no -0'); eq(S.num(0.12345), '0.123', 'num rounds');

// finding a setting's value at the call's own level
const box = 'box size: vec(1, 2, 3), at: vec(0, 1, 0), material: material("wool", color: rgb(1, 0, 0))  # a crate';
eq(S.getArg(box, 'at'), 'vec(0, 1, 0)', 'at found');
eq(S.getArg(box, 'color'), null, 'nested settings are not the call\'s');
eq(S.getArg('let c = box(size: vec(1, 1, 1), at: vec(2, 0, 0))', 'at'), 'vec(2, 0, 0)', 'inside parentheses');
eq(S.getArg('shot "a", 3 s, from: {at: vec(1, 2, 3)}', 'at'), null, 'a shot\'s from: {at} is not its at');

// moving: a plain vec is replaced, the comment kept
eq(S.moveLine(box, [1, 1.25, -2], [1, 0.25, -2], false), 'box size: vec(1, 2, 3), at: vec(1, 1.25, -2), material: material("wool", color: rgb(1, 0, 0))  # a crate', 'move plain');
eq(S.moveLine('sphere 0.5', [0, 0.5, 1], [0, 0.5, 1], false), 'sphere 0.5, at: vec(0, 0.5, 1)', 'move adds at');
eq(S.moveLine('let b = sphere(0.5)', [1, 0, 0], [1, 0, 0], false), 'let b = sphere(0.5, at: vec(1, 0, 0))', 'move adds at in parentheses');
eq(S.moveLine('cube()', [1, 0, 0], [1, 0, 0], false), 'cube(at: vec(1, 0, 0))', 'first setting in empty parentheses');
// a repeat or an expression: an offset is added, and folds into the same offset next time
const rep = '  cylinder 0.2, 1, at: vec(-3 - i, 0.5, 0)';
const r1 = S.moveLine(rep, null, [0.5, 0, 0], true);
eq(r1, '  cylinder 0.2, 1, at: (vec(-3 - i, 0.5, 0)) + vec(0.5, 0, 0)', 'repeat gets an offset');
eq(S.moveLine(r1, null, [-0.5, 0, 0], true), rep, 'offsets that cancel go away');
eq(S.moveLine('box at: corner, size: vec(1, 1, 1)', [0, 0, 0], [0, 1, 0], false), 'box at: (corner) + vec(0, 1, 0), size: vec(1, 1, 1)', 'a variable gets an offset');

// turning
eq(S.turnLine('box size: vec(1, 1, 1)', Math.PI / 4, Math.PI / 4, false), 'box size: vec(1, 1, 1), turn: 45 deg', 'turn added');
eq(S.turnLine('model "a.glb", turn: 30 deg', Math.PI / 2, Math.PI / 3, false), 'model "a.glb", turn: 90 deg', 'turn replaced');
eq(S.turnLine('box rotation: vec(0, 0, 90 deg)', Math.PI / 2, Math.PI / 2, false), 'box rotation: vec(90 deg, 0 deg, 90 deg)', 'rotation\'s yaw');
eq(S.turnLine('  log turn: i * 10 deg', 0, Math.PI / 18, true), '  log turn: (i * 10 deg) + 10 deg', 'turn offset');

// sizing, and back to normal size removes the setting
eq(S.scaleLine('sphere 1, at: vec(0, 1, 0)', [2, 2, 2]), 'sphere 1, at: vec(0, 1, 0), scale: vec(2, 2, 2)', 'scale added');
eq(S.scaleLine('sphere 1, scale: vec(2, 2, 2), at: vec(0, 1, 0)', [1, 1, 1]), 'sphere 1, at: vec(0, 1, 0)', 'scale 1 removed');
eq(S.removeArg('box at: vec(0, 0, 0), size: vec(1, 1, 1)', 'at'), 'box size: vec(1, 1, 1)', 'remove the first setting');

// whole-text edits
const text = 'title "T"\nlet crate = box(size: vec(1, 1, 1), at: vec(0, 0.5, 0))\nsphere 0.5, at: vec(2, 0.5, 0)\ncrate.turn = 10 deg\n';
eq(S.removeLine(text, 2).refused, [4], 'removing a used name is refused');
eq(S.removeLine(text, 3).text, 'title "T"\nlet crate = box(size: vec(1, 1, 1), at: vec(0, 0.5, 0))\ncrate.turn = 10 deg\n', 'remove a line');
const dup = S.duplicateLine(text, 2, [1, 0.5, 0], [1, 0, 0], false);
eq(S.lineAt(dup.text, 3), 'let crate_2 = box(size: vec(1, 1, 1), at: vec(1, 0.5, 0))', 'duplicate renames a let');
eq(dup.line, 3, 'duplicate\'s line');
eq(S.insertAfter('a\nb\n', 9, 'c'), 'a\nb\nc\n', 'insert at the end keeps the last newline');
eq(S.shotLines('title "x"\nshot "a", 2 s\norbit "b", 3 s\n'), [2, 3], 'shot lines');
eq(S.soundLines('sound "fire", at: vec(1, 0, 2), volume: 0.5\n'), [{ line: 1, kind: 'fire', at: [1, 0, 2], volume: 0.5 }], 'sound lines');
eq(S.setStatement('title "x"\nmode "game"\nbox\n', 'look', '"noir"'), 'title "x"\nmode "game"\nlook "noir"\nbox\n', 'look added after mode');
eq(S.setStatement('look "golden"\n', 'look', '"noir"'), 'look "noir"\n', 'look replaced');

// the Studio: a thing gets a name, and its clip's lines are put in, changed and taken out
const scene = 'title "T"\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)  # the crate\nplinth(vec(0, 0, 2))\nlet door = box(size: vec(1, 2, 0.1))\nlet box_1 = 5\n';
const named = S.nameThing(scene, 2);
eq(S.lineAt(named.text, 2), 'let box_2 = box(size: vec(1, 1, 1), at: vec(0, 0.5, 0))  # the crate', 'a thing gets a name no line uses, its comment kept');
eq(named.name, 'box_2', 'the new name');
eq(S.lineAt(S.nameThing(scene, 3).text, 3), 'let plinth_1 = plinth(vec(0, 0, 2))', 'a call in parentheses is named as it is');
eq(S.nameThing(scene, 4), { text: scene, name: 'door' }, 'a named thing keeps its name and its line');
eq(S.nameThing('for i from 0 to 2\n', 1), null, 'a line that makes nothing gets no name');
const block = 'clip door, loop: yes\n  key 0 s, turn: 0\n  key 1 s, turn: 90 deg\n';
const keyed = S.setClipBlock(scene, 'door', 4, block);
eq(keyed, 'title "T"\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)  # the crate\nplinth(vec(0, 0, 2))\nlet door = box(size: vec(1, 2, 0.1))\nclip door, loop: yes\n  key 0 s, turn: 0\n  key 1 s, turn: 90 deg\nlet box_1 = 5\n', 'a clip goes in right after its thing');
eq(S.clipBlock(keyed, 'door'), { start: 5, end: 7, indent: '', held: '' }, 'the clip is found with its key lines');
eq(S.clipBlock(keyed, 'doo'), null, 'a name that only starts the same is not it');
eq(S.setClipBlock(keyed, 'door', 4, 'clip door\n  key 0 s, turn: 45 deg\n'), scene.replace('let box_1', 'clip door\n  key 0 s, turn: 45 deg\nlet box_1'), 'its lines are replaced, however many there were');
eq(S.setClipBlock(keyed, 'door', 4, ''), scene, 'with no keys left the clip goes');
const held = 'let door = box(size: vec(1, 2, 0.1))\nlet swing = clip(door, play: no)\n  key 0 s, turn: 0\n\n  key 1 s, turn: 90 deg\nwhen "use"\n  swing.play()\n';
eq(S.clipBlock(held, 'door'), { start: 2, end: 5, indent: '', held: 'let swing = ' }, 'a clip held in a let, an empty line inside it');
eq(S.setClipBlock(held, 'door', 1, 'clip door, play: no\n  key 0 s, turn: 10 deg\n'), 'let door = box(size: vec(1, 2, 0.1))\nlet swing = clip(door, play: no)\n  key 0 s, turn: 10 deg\nwhen "use"\n  swing.play()\n', 'a held clip keeps its let');
eq(S.setClipBlock(held, 'door', 1, ''), 'let door = box(size: vec(1, 2, 0.1))\nlet swing = clip(door)\nwhen "use"\n  swing.play()\n', 'a held clip with no keys keeps its line, so its name still reads');

// a box's hand edits: the step goes under the box, after the ones already there, and a clip goes after them
const pulled = S.addStep('title "T"\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)\nlight(at: vec(0, 3, 0))\n', 2, 'pull point: 3, by: vec(0.1, 0.2, 0)');
eq(pulled, 'title "T"\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)\n  pull point: 3, by: vec(0.1, 0.2, 0)\nlight(at: vec(0, 3, 0))\n', 'a step is written indented under its box');
const pulled2 = S.addStep(pulled, 2, 'pull point: 8, by: vec(0, 0.3, 0)');
eq(pulled2, 'title "T"\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)\n  pull point: 3, by: vec(0.1, 0.2, 0)\n  pull point: 8, by: vec(0, 0.3, 0)\nlight(at: vec(0, 3, 0))\n', 'the next step goes after the ones there');
eq(S.addStep('  box size: vec(1, 1, 1)\n', 1, 'pull point: 1, by: vec(0, 1, 0)'), '  box size: vec(1, 1, 1)\n    pull point: 1, by: vec(0, 1, 0)\n', 'a box in a block keeps its own indent');
eq(S.addStep('sphere radius: 1\n', 1, 'pull point: 1, by: vec(0, 1, 0)'), null, 'only a box takes steps for now');
eq(S.blockEnd(pulled2, 2), 4, 'the lines under a box end where the indent does');
const namedPulled = S.nameThing(pulled2, 2);
eq(namedPulled.text, 'title "T"\nlet box_1 = box(size: vec(1, 1, 1), at: vec(0, 0.5, 0))\n  pull point: 3, by: vec(0.1, 0.2, 0)\n  pull point: 8, by: vec(0, 0.3, 0)\nlight(at: vec(0, 3, 0))\n', 'naming a box with steps keeps them under it');
const clipped = S.setClipBlock(namedPulled.text, 'box_1', 2, 'clip box_1\n  key 0 s, at: vec(0, 0, 0)\n');
eq(clipped, 'title "T"\nlet box_1 = box(size: vec(1, 1, 1), at: vec(0, 0.5, 0))\n  pull point: 3, by: vec(0.1, 0.2, 0)\n  pull point: 8, by: vec(0, 0.3, 0)\nclip box_1\n  key 0 s, at: vec(0, 0, 0)\nlight(at: vec(0, 3, 0))\n', 'a clip goes after the box\'s steps, not between them');

// what the box's steps do to the other edits: a new line goes after them, a copy brings them, a removal takes them
eq(S.insertAfter(pulled2, 2, 'sphere radius: 1'), 'title "T"\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)\n  pull point: 3, by: vec(0.1, 0.2, 0)\n  pull point: 8, by: vec(0, 0.3, 0)\nsphere radius: 1\nlight(at: vec(0, 3, 0))\n', 'a new line goes after the box\'s steps, not between them');
eq(S.insertAfter('box size: vec(1, 1, 1)\n', 1, '  pull point: 1, by: vec(0, 1, 0)'), 'box size: vec(1, 1, 1)\n  pull point: 1, by: vec(0, 1, 0)\n', 'a line indented under a line still goes right under it');
const copied = S.duplicateLine(pulled2, 2, [1, 0.5, 0], [1, 0, 0], false);
eq(copied.text, 'title "T"\nbox size: vec(1, 1, 1), at: vec(0, 0.5, 0)\n  pull point: 3, by: vec(0.1, 0.2, 0)\n  pull point: 8, by: vec(0, 0.3, 0)\nbox size: vec(1, 1, 1), at: vec(1, 0.5, 0)\n  pull point: 3, by: vec(0.1, 0.2, 0)\n  pull point: 8, by: vec(0, 0.3, 0)\nlight(at: vec(0, 3, 0))\n', 'a copy of a pulled box is pulled the same');
eq(copied.line, 5, 'and the copy\'s line is where it starts');
eq(S.removeLine(pulled2, 2).text, 'title "T"\nlight(at: vec(0, 3, 0))\n', 'removing a box takes its steps with it');

// the engine reads what the editor writes
const loop = path.join(__dirname, '..', 'build', 'loop');
if (fs.existsSync(loop)) {
  const script = ['title "Edited"', S.moveLine('box size: vec(1, 1, 1)', [1, 0.5, 0], [1, 0.5, 0], false),
    'for i from 0 to 2', S.moveLine(rep, null, [0.5, 0, 0], true), S.turnLine('  log turn: i * 10 deg, length: 1', 0, Math.PI / 18, true),
    'let corner = vec(1, 0, 1)', S.moveLine('box at: corner, size: vec(1, 1, 1)', [0, 0, 0], [0, 1, 0], false),
    S.lineAt(dup.text, 3), S.turnLine('box rotation: vec(0, 0, 90 deg)', Math.PI / 2, Math.PI / 2, false),
    S.setClipBlock(S.nameThing('box size: vec(1, 1, 1)  # a crate', 1).text, 'box_1', 1, 'clip box_1\n  key 0 s, at: vec(0, 0, 0)\n  key 1 s, at: vec(1, 0, 0)\n'),
    S.setClipBlock(held, 'door', 1, 'clip door, play: no\n  key 0 s, turn: 10 deg\n'), S.setClipBlock(held, 'door', 1, ''), clipped, ''].join('\n');
  const f = path.join(os.tmpdir(), 'editor_source_test.loop');
  fs.writeFileSync(f, script);
  checks++;
  try { execFileSync(loop, ['check', f], { stdio: 'pipe' }); } catch (e) { failed++; console.log('FAIL the engine refuses the edited script:\n' + script + '\n' + String(e.stdout) + String(e.stderr)); }
}

// the desktop app (docs/DESKTOP.md): the card the browser installs from, its icons, the editor's link to it
{
  const root = path.join(__dirname, '..');
  const card = JSON.parse(fs.readFileSync(path.join(root, 'web/app/app.webmanifest'), 'utf8'));
  eq([card.name, card.start_url, card.scope, card.display], ['Loop3D', './editor.html', './', 'standalone'], 'app card: name, start, scope, own window');
  const pngSize = (f) => { const b = fs.readFileSync(f); return b.toString('latin1', 1, 4) === 'PNG' ? b.readUInt32BE(16) + 'x' + b.readUInt32BE(20) : 'not a png'; };
  for (const icon of card.icons) eq(pngSize(path.join(root, 'web', icon.src)), icon.sizes, 'app icon ' + icon.src + ' is the size its card says');
  eq(card.icons.some((i) => i.purpose === 'any' && i.sizes === '512x512') && card.icons.some((i) => i.purpose === 'maskable'), true, 'app card: a 512 icon and a maskable one');
  const page = fs.readFileSync(path.join(root, 'web/editor/editor.html'), 'utf8');
  eq(page.includes('<link rel="manifest" href="app.webmanifest">'), true, 'the editor links the app card');
  eq(fs.readFileSync(path.join(root, 'tools/build_site.sh'), 'utf8').includes('cp web/app/app.webmanifest site/'), true, 'the site build carries the app card');
  // the computer layout (desk.html): editor.html sends a computer there; every file it loads exists; its own
  // preferences are kept apart from the phone layout's
  eq(/matchMedia\('\(pointer: fine\) and \(min-width: 1000px\)'\)/.test(page) && page.includes("location.replace('desk.html'"), true, 'the editor sends a computer to the computer layout');
  const desk = fs.readFileSync(path.join(root, 'web/editor/desk.html'), 'utf8');
  const loads = [...desk.matchAll(/<(?:script src|link rel="(?:stylesheet|manifest)" href)="([^"]+)"/g)].map((m) => m[1]);
  const where = (f) => (f.startsWith('editor/') ? 'web/editor/' + f.slice(7) : f.startsWith('app') ? 'web/app/' + f.replace(/^app\//, '') : 'web/' + f);
  eq(loads.filter((f) => !fs.existsSync(path.join(root, where(f)))), [], 'every file the computer layout loads exists');
  eq(['editor/desk.css', 'editor/desk_prefs.js', 'editor/desk_ui.js', 'editor/desk_panels.js', 'editor/desk.js', 'editor/engine.js'].every((f) => loads.includes(f)), true, 'the computer layout loads its own parts and the one engine');
  eq(desk.includes('<link rel="manifest" href="app.webmanifest">') && desk.includes('id="installBtn"'), true, 'the computer layout installs as the app too');
  const deskUi = fs.readFileSync(path.join(root, 'web/editor/desk_ui.js'), 'utf8');
  eq(deskUi.includes("'loop3d.desk.prefs'") && deskUi.includes("'loop3d.desk.layout'") && !deskUi.includes("'loop3d.editor.prefs'"), true, 'the computer layout keeps its preferences apart from the phone layout');
  eq(fs.readFileSync(path.join(root, 'tools/build_site.sh'), 'utf8').includes('cp web/editor/desk.html site/desk.html'), true, 'the site build carries the computer layout');
}

console.log(checks + ' editor source checks, ' + failed + ' failed');
process.exit(failed ? 1 : 0);
