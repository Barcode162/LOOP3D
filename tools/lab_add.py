#!/usr/bin/env python3
"""Keep a phone-lab run (WG1, docs/LAB.md): the page's "Copy results" text, pasted into a file.

    python3 tools/lab_add.py result.json [--name iphone15pm]

Puts the run whole in perf/lab/raw/<id>.json and adds one line to perf/lab/runs.md, made from the run's
`summary` (the same flat numbers the page computes). Keeping the same run again replaces its line (and its file).
"""
import json, os, sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
LAB = os.path.join(ROOT, 'perf', 'lab')
KEYS = [
    ('tri_idx_900k_ms', '900k tris indexed ms'), ('tri_pull_900k_ms', 'pulled'), ('tri_idx_ms_per_mtri', 'ms/Mtri'),
    ('tile_flush_indexed_at', 'flush at'), ('discard_cost_x', 'cut-out ×'), ('discard_x8_cost_ms', 'cut-out extra at 8× thick ms'),
    ('astc4_upload_mbps', 'ASTC copy MB/s'), ('rgba8_upload_mbps', 'RGBA8 copy MB/s'),
    ('compact_100k_group_ms', 'compact grouped ms'), ('compact_100k_naive_ms', 'naive ms'),
    ('leaves_solid_ms', 'leaves ms'), ('leaves_outline_ms', 'outlines ms'), ('load_survived_mb', 'load MB'),
    ('cook_513_1_ms', 'cook 513² ms'), ('cook_parallel', 'four ×'), ('heat_slower_pct', 'heat %'),
]


def cell(v):
    if v is None:
        return ''
    if isinstance(v, float):
        return f'{v:.3g}'
    return str(v)


def main(argv):
    if len(argv) < 2 or argv[1].startswith('-'):
        print(__doc__)
        return 2
    text = open(argv[1], encoding='utf-8').read().strip()
    # the page's text may come pasted with a leading word or fence: take from the first brace to the last
    a, b = text.find('{'), text.rfind('}')
    run = json.loads(text[a:b + 1])
    if run.get('lab') != 1 or 'results' not in run:
        print('This is not a phone-lab run.')
        return 1
    name = argv[argv.index('--name') + 1] if '--name' in argv else ''
    rid = run.get('id') or 'run'
    os.makedirs(os.path.join(LAB, 'raw'), exist_ok=True)
    path = os.path.join(LAB, 'raw', rid + '.json')
    with open(path, 'w', encoding='utf-8') as f:
        json.dump(run, f, indent=1)
        f.write('\n')
    dev = run.get('device') or {}
    chip = ' '.join(x for x in [dev.get('vendor'), dev.get('architecture')] if x) or 'unknown chip'
    ua = run.get('userAgent', '')
    where = name or ('iPhone' if 'iPhone' in ua else 'SwiftShader (test machine)' if 'swiftshader' in chip.lower() else chip)
    s = run.get('summary') or {}
    runs = os.path.join(LAB, 'runs.md')
    head = '| run | machine | ' + ' | '.join(h for _, h in KEYS) + ' |\n|' + '---|' * (len(KEYS) + 2) + '\n'
    line = f'| {rid} | {where} | ' + ' | '.join(cell(s.get(k)) for k, _ in KEYS) + ' |\n'
    old = open(runs, encoding='utf-8').read() if os.path.exists(runs) else ''
    if not old:
        old = ('# Phone lab runs\n\nOne line per run of the lab page (`web/lab`, WG1, `docs/LAB.md`). Whole runs are in `raw/`; add one with '
               '`python3 tools/lab_add.py result.json`. Runs on "SwiftShader" come from the test machine and only show the lab works.\n\n' + head)
    lines = [l for l in old.splitlines(keepends=True) if not l.startswith(f'| {rid} |')]   # a run kept again replaces its line
    with open(runs, 'w', encoding='utf-8') as f:
        f.write(''.join(lines) + line)
    print(f'kept {path}')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
