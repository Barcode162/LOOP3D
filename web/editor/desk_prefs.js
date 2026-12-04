// The computer layout's own preferences (desk.html; docs/DESKTOP.md): its theme, panels and their layouts, the view's
// overlays, the script editor and the console. The project's settings stay the ones in settings_schema.js, shared
// with the phone layout; only the editor's own preferences differ, because the two layouts are built differently.
// Kept in this browser as loop3d.desk.prefs, apart from the phone layout's loop3d.editor.prefs.
window.LE = window.LE || {};
(() => {
  const S = (id, label, type, def, extra = {}) => ({ id, label, type, def, ...extra });
  const tog = (id, label, def, extra) => S(id, label, 'toggle', def, extra);
  const sl = (id, label, def, min, max, step, extra) => S(id, label, 'slider', def, { min, max, step, ...extra });
  const en = (id, label, def, options, extra) => S(id, label, 'enum', def, { options, ...extra });
  const col = (id, label, def, extra) => S(id, label, 'color', def, extra);
  const opts = (...pairs) => pairs.map((p) => (Array.isArray(p) ? { value: p[0], label: p[1] } : { value: p, label: String(p) }));
  const NB = (help) => ({ status: 'nb', help });            // a feature not built yet
  const ED = { bind: 'editor' };
  const editor = [
    { id: 'appearance', title: 'Appearance', icon: '◑', groups: [
      { title: 'Theme', items: [
        en('ed.theme', 'Theme', 'dark', opts(['dark', 'Dark'], ['midnight', 'Midnight'], ['light', 'Light']), ED),
        col('ed.accent', 'Accent', '#4c9dff', ED),
        sl('ed.fontSize', 'Interface text size', 12, 10, 18, 1, { unit: 'px', ...ED }),
        en('ed.density', 'Density', 'comfortable', opts('compact', 'comfortable', 'spacious'), ED),
        tog('ed.tooltips', 'Tooltips', true, ED),
        tog('ed.badges', 'Show status badges', true, ED),
      ] },
    ] },
    { id: 'layout', title: 'Layout', icon: '▤', groups: [
      { title: 'Window', items: [
        en('ed.layout', 'Layout', 'default', opts(['default', 'Default'], ['scripting', 'Scripting'], ['lighting', 'Look & lighting'], ['performance', 'Performance'], ['viewport', 'Viewport only']), ED),
        tog('ed.toolbar', 'Toolbar', true, ED),
        tog('ed.statusbar', 'Status bar', true, ED),
        tog('ed.rememberLayout', 'Remember panel layout', true, ED),
      ] },
    ] },
    { id: 'viewport', title: 'Viewport', icon: '▢', groups: [
      { title: 'Overlays', items: [
        tog('vp.stats', 'Stats overlay', true, ED),
        tog('vp.grid', 'Grid', false, ED),
        tog('vp.thirds', 'Rule of thirds', false, ED),
        tog('vp.safe', 'Safe frames', false, ED),
        tog('vp.crosshair', 'Centre mark', false, ED),
        sl('vp.statsEvery', 'Refresh stats every', 500, 100, 2000, 50, { unit: 'ms', ...ED }),
      ] },
      { title: 'Navigation', items: [
        en('vp.drag', 'Look with', 'any', opts(['any', 'Any mouse button'], ['right', 'Right button (Unreal style)']), ED),
        tog('vp.keysNeedFocus', 'Keys move only when the viewport has focus', true, ED),
        sl('vp.flySpeed', 'Free camera speed', 5, 0.5, 50, 0.5, { unit: 'm/s', ...NB('Comes with object editing.') }),
      ] },
    ] },
    { id: 'gizmos', title: 'Gizmos & snapping', icon: '✣', groups: [
      { title: 'Snapping', items: [
        tog('snap.move', 'Snap moves', true, NB('Comes with object editing.')),
        en('snap.moveStep', 'Move step', 0.25, opts(0.01, 0.05, 0.1, 0.25, 0.5, 1, 5, 10), { unit: 'm', ...NB('Comes with object editing.') }),
        tog('snap.rotate', 'Snap turns', true, NB('Comes with object editing.')),
        en('snap.rotateStep', 'Turn step', 15, opts(1, 5, 10, 15, 30, 45, 90), { unit: '°', ...NB('Comes with object editing.') }),
        tog('snap.scale', 'Snap scale', false, NB('Comes with object editing.')),
        en('snap.scaleStep', 'Scale step', 0.1, opts(0.01, 0.05, 0.1, 0.25, 0.5, 1), NB('Comes with object editing.')),
      ] },
      { title: 'Gizmo', items: [
        sl('gizmo.size', 'Size', 1, 0.5, 3, 0.1, { unit: 'x', ...NB('Comes with object editing.') }),
        en('gizmo.space', 'Space', 'world', opts('world', 'local'), NB('Comes with object editing.')),
      ] },
    ] },
    { id: 'code', title: 'Script editor', icon: '✎', groups: [
      { title: 'Editing', items: [
        sl('code.fontSize', 'Text size', 13, 10, 22, 1, { unit: 'px', ...ED }),
        en('code.tab', 'Tab width', 2, opts(2, 4), ED),
        tog('code.wrap', 'Wrap long lines', false, ED),
        tog('code.lineNumbers', 'Line numbers', true, ED),
        tog('code.runOnSave', 'Run on Ctrl+S', true, ED),
        tog('code.autoIndent', 'Keep indentation on Enter', true, ED),
        tog('code.autocomplete', 'Word suggestions', true, ED),
        tog('code.minimap', 'Minimap', false, ED),
      ] },
    ] },
    { id: 'console', title: 'Console', icon: '›_', groups: [
      { title: 'Messages', items: [
        sl('con.max', 'Keep at most', 1000, 100, 10000, 100, { unit: 'lines', ...ED }),
        tog('con.time', 'Timestamps', true, ED),
        tog('con.clearOnLoad', 'Clear when a scene loads', false, ED),
        tog('con.engine', 'Engine messages', true, ED),
        tog('con.lines', 'Dialogue lines', true, ED),
      ] },
    ] },
    { id: 'autosave', title: 'Autosave', icon: '⟳', groups: [
      { title: 'Autosave', items: [
        tog('save.auto', 'Keep script edits in this browser', true, ED),
        sl('save.every', 'Every', 5, 1, 60, 1, { unit: 's', ...ED }),
      ] },
    ] },
  ];


  LE.SCHEMA.editor = editor;
})();
