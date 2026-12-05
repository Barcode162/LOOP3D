#!/usr/bin/env python3
"""Puts the built phone lab (tools/build_lab.sh <dir>) into ONE html file, for a place that serves a single page
(the private page inside claude.ai). The cook's worker is started from the page's own text.

    python3 tools/lab_bundle.py <dir with the built lab> <out.html>
"""
import json, os, re, sys


def read(d, n):
    with open(os.path.join(d, n), encoding='utf-8') as f:
        return f.read()


def main(argv):
    if len(argv) != 3:
        print(__doc__)
        return 2
    d, out = argv[1], argv[2]
    html = read(d, 'index.html')
    worker = read(d, 'lab_cook.js') + '\n' + re.sub(r"^if \(typeof createLabCook.*importScripts.*$", '', read(d, 'lab_worker.js'), flags=re.M)
    # a script's text must never contain the closing tag
    def safe(t):
        return t.replace('</script', '<\\/script')
    for n in ('lab_core.js', 'lab_gpu.js', 'lab_ui.js'):
        tag = f'<script src="{n}"></script>'
        assert tag in html, n
        html = html.replace(tag, '<script>' + safe(read(d, n)) + '</script>')
    src = 'window.LAB_WORKER_SOURCE = ' + safe(json.dumps(worker)) + ';'
    html = html.replace('<script>', '<script>' + src + '</script><script>', 1)
    with open(out, 'w', encoding='utf-8') as f:
        f.write(html)
    print(f'{out}: {len(html) // 1024} KB')
    return 0


if __name__ == '__main__':
    sys.exit(main(sys.argv))
