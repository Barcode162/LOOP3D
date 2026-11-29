#!/usr/bin/env python3
"""The Yardstick (docs/YARDSTICK.md): one set of tests for any game engine.

  python3 tools/yardstick.py check            every card has a mark, a way it is known and a reason; measured
                                              cards agree with what was measured
  python3 tools/yardstick.py measure [godot]  runs the measured cards on Loop3D (build/loop yardstick all) and,
                                              given Godot's binary, on Godot (its own physics and Jolt);
                                              writes tests/yardstick/measured.json
  python3 tools/yardstick.py score            writes docs/YARDSTICK_SCORES.md and tests/yardstick/scores.json

The cards are the tables in docs/YARDSTICK.md (one source). Loop3D's marks: tests/yardstick/loop3d.json.
Godot's marks come from the cards' G column (has it 3, partly 2, not built in 0; "desktop" only: 1 on the web),
and Godot stands at 3 by definition: mark 3 means "as good as Godot".
"""
import json
import os
import re
import subprocess
import sys
from datetime import date
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
CARDS = ROOT / "docs/YARDSTICK.md"
MARKS = ROOT / "tests/yardstick/loop3d.json"
MEASURED = ROOT / "tests/yardstick/measured.json"
SCORES_MD = ROOT / "docs/YARDSTICK_SCORES.md"
SCORES_JSON = ROOT / "tests/yardstick/scores.json"
GODOT_DIR = ROOT / "tests/yardstick/godot"

# the owner's eye (docs/YARDSTICK.md section 5)
WEIGHT = {d: 3 for d in "ABDFGHI"} | {"L": 2, "W": 2}
# measured cards: which way is better
LOWER_IS_BETTER = {"K01", "K12", "I02", "I13"}
HIGHER_IS_BETTER = {"I01", "I03", "I04"}


def cards():
    """Every card in the catalogue: {id: {domain, test, g, bar3, bar4}}, and the domains' names."""
    out, domains, current = {}, {}, None
    for line in CARDS.read_text().splitlines():
        m = re.match(r"^### ([A-W]) · (.+)$", line)
        if m:
            current = m.group(1)
            domains[current] = m.group(2)
            continue
        m = re.match(r"^\| ([A-W]\d\d) \| (.+?) \| (.+?) \| (.+?) \| (.+?) \|$", line)
        if m:
            cid = m.group(1)
            out[cid] = {"domain": cid[0], "test": m.group(2), "g": m.group(3), "bar3": m.group(4), "bar4": m.group(5)}
    return out, domains


def godot_marks(g):
    """Godot's mark from its G cell: (desktop, web)."""
    first = g.strip()[0]
    base = {"✓": 3, "~": 2, "✗": 0}.get(first)
    if base is None:
        raise ValueError("G column must start with ✓, ~ or ✗: " + g)
    web = 1 if (first == "✓" and "desktop" in g) else base
    return base, web


def load_marks():
    return json.loads(MARKS.read_text())["marks"]


def load_measured():
    return json.loads(MEASURED.read_text()) if MEASURED.exists() else {"results": []}


def best_godot(measured, cid):
    vals = [r["value"] for r in measured["results"] if r["card"] == cid and r["engine"].startswith("godot")]
    if not vals:
        return None
    return min(vals) if cid in LOWER_IS_BETTER else max(vals)


def loop_value(measured, cid):
    vals = [r["value"] for r in measured["results"] if r["card"] == cid and r["engine"] == "loop3d"]
    return vals[0] if vals else None


def check():
    cs, _ = cards()
    marks = load_marks()
    measured = load_measured()
    bad = []
    for cid, c in cs.items():
        try:
            godot_marks(c["g"])
        except ValueError as e:
            bad.append(f"{cid}: {e}")
        if cid not in marks:
            bad.append(f"{cid}: no Loop3D mark")
            continue
        mark, how, why = marks[cid]
        if not (isinstance(mark, int) and 0 <= mark <= 5):
            bad.append(f"{cid}: mark {mark} is not 0 to 5")
        if how not in ("m", "c", "u"):
            bad.append(f"{cid}: how it is known must be m, c or u, not {how}")
        if len(why) < 8:
            bad.append(f"{cid}: say why")
        if how == "u" and mark > 3:
            bad.append(f"{cid}: a mark above 3 must be measured or read from the code, not believed")
        lv, gv = loop_value(measured, cid), best_godot(measured, cid)
        if how == "m" and cid in LOWER_IS_BETTER | HIGHER_IS_BETTER and (lv is None or gv is None):
            bad.append(f"{cid}: marked as measured, but measured.json lacks both engines (run measure)")
        if lv is not None and gv is not None:
            worse = lv > gv if cid in LOWER_IS_BETTER else lv < gv
            if worse and mark >= 3:
                bad.append(f"{cid}: marked {mark}, but Godot measured better ({gv} against {lv})")
    for cid in marks:
        if cid not in cs:
            bad.append(f"{cid}: marked, but there is no such card")
    if bad:
        print("\n".join(bad))
        return 1
    print(f"yardstick: {len(cs)} cards, every one marked; measured cards agree")
    return 0


def median_runs(results):
    """The middle of each engine's runs of a card (the rules: the median of 3)."""
    groups = {}
    for r in results:
        groups.setdefault((r["engine"], r["card"]), []).append(r)
    out = []
    for runs in groups.values():
        runs.sort(key=lambda r: r["value"])
        m = dict(runs[len(runs) // 2])
        m["runs"] = [r["value"] for r in runs]
        out.append(m)
    return out


def measure(godot, repeats=3):
    results = []
    for _ in range(repeats):
        out = subprocess.run([str(ROOT / "build/loop"), "yardstick", "all"], capture_output=True, text=True,
                             check=True).stdout
        results += [json.loads(l) for l in out.splitlines() if l.startswith("{")]
    if godot:
        for engine in ("DEFAULT", "Jolt Physics"):
            override = GODOT_DIR / "override.cfg"
            if engine != "DEFAULT":
                override.write_text(f'[physics]\n3d/physics_engine="{engine}"\n')
            try:
                for cid in sorted(LOWER_IS_BETTER | HIGHER_IS_BETTER) * repeats:
                    if engine != "DEFAULT" and cid[0] != "I":
                        continue  # the physics engine changes only physics cards
                    p = subprocess.run([godot, "--headless", "--path", str(GODOT_DIR), "--fixed-fps", "60", "--script",
                                        "bench.gd", "--", cid], capture_output=True, text=True, timeout=600)
                    results += [json.loads(l) for l in p.stdout.splitlines() if l.startswith("{")]
            finally:
                if override.exists():
                    override.unlink()
        ver = subprocess.run([godot, "--headless", "--version"], capture_output=True, text=True).stdout.strip()
    else:
        ver = load_measured().get("godot", "")
        old = [r for r in load_measured()["results"] if r["engine"].startswith("godot")]
        results += [dict(r, value=v) for r in old for v in r.get("runs", [r["value"]])]
    results = median_runs(results)
    cpu = ""
    try:
        cpu = next(l.split(":", 1)[1].strip() for l in open("/proc/cpuinfo") if l.startswith("model name"))
    except (OSError, StopIteration):
        pass
    MEASURED.write_text(json.dumps({"about": "The Yardstick's measured cards, both engines on one machine "
                                    "(python3 tools/yardstick.py measure <godot>): the median of 3 runs each (runs: all three). "
                                    "Native Linux on one core, not the phone.", "date": str(date.today()), "machine": cpu, "godot": ver,
                                    "results": results}, indent=1, ensure_ascii=False) + "\n")
    print(f"measured {len(results)} results -> {MEASURED.relative_to(ROOT)}")
    return 0


def score():
    if check():
        return 1
    cs, domains = cards()
    marks = load_marks()
    measured = load_measured()
    rows, ahead, behind = [], [], []
    tot = {"loop": 0.0, "gd": 0.0, "gw": 0.0, "w": 0.0}
    per = {}
    for d, name in domains.items():
        ids = [c for c in cs if cs[c]["domain"] == d]
        lm = [marks[c][0] for c in ids]
        gd = [godot_marks(cs[c]["g"])[0] for c in ids]
        gw = [godot_marks(cs[c]["g"])[1] for c in ids]
        a = sum(1 for c in ids if marks[c][0] > godot_marks(cs[c]["g"])[0])
        b = sum(1 for c in ids if marks[c][0] < godot_marks(cs[c]["g"])[0])
        w = WEIGHT.get(d, 1)
        avg = lambda xs: sum(xs) / len(xs)
        per[d] = {"name": name, "cards": len(ids), "weight": w, "loop3d": round(avg(lm), 2),
                  "godot_desktop": round(avg(gd), 2), "godot_web": round(avg(gw), 2), "ahead": a, "behind": b,
                  "zeros": sum(1 for m in lm if m == 0)}
        rows.append(per[d])
        for k, xs in (("loop", lm), ("gd", gd), ("gw", gw)):
            tot[k] += avg(xs) * w
        tot["w"] += w
        for c in ids:
            g = godot_marks(cs[c]["g"])[0]
            entry = {"card": c, "test": cs[c]["test"], "loop3d": marks[c][0], "godot": g, "why": marks[c][2],
                     "weight": w, "need": cs[c]["bar3"], "how": marks[c][1]}
            if marks[c][0] < g:
                entry["gap"] = g - marks[c][0]
                behind.append(entry)
            elif marks[c][0] > g:
                ahead.append(entry)
    behind.sort(key=lambda e: (-e["weight"] * e["gap"], e["card"]))
    ahead.sort(key=lambda e: (-(e["loop3d"] - e["godot"]), e["card"]))
    total = {k: round(tot[k] / tot["w"], 2) for k in ("loop", "gd", "gw")}
    at_godot = sum(1 for c in cs if marks[c][0] >= godot_marks(cs[c]["g"])[0])
    hows = {h: sum(1 for c in cs if marks[c][1] == h) for h in "mcu"}

    SCORES_JSON.write_text(json.dumps({"date": str(date.today()), "cards": len(cs), "total": total,
                                       "at_or_above_godot": at_godot, "known": hows, "domains": per,
                                       "measured": measured, "behind": behind, "ahead": ahead},
                                      indent=1, ensure_ascii=False) + "\n")

    L = []
    L.append("# The Yardstick's scores: Loop3D beside Godot")
    L.append("")
    L.append(f"Made by `python3 tools/yardstick.py score` on {date.today()} from the cards (`docs/YARDSTICK.md`), "
             "Loop3D's marks (`tests/yardstick/loop3d.json`) and the measured cards "
             "(`tests/yardstick/measured.json`). Do not edit by hand: change the marks and run it again.")
    L.append("")
    L.append("Marks: 0 missing · 1 framed · 2 working · **3 as good as Godot** · 4 as good as the best anywhere · "
             "5 beyond. Godot's marks come from what it ships (3 where it has it, by definition); "
             "*web* is Godot in a browser, where its desktop-only light (SDFGI, VoxelGI, volumetric fog) is not there.")
    L.append("")
    L.append(f"**Weighted total: Loop3D {total['loop']} · Godot {total['gd']} (desktop) · Godot {total['gw']} (web).**  ")
    L.append(f"Loop3D is at or above Godot on **{at_godot} of {len(cs)}** cards, behind on {len(behind)}, "
             f"ahead on {len(ahead)}. How the marks are known: {hows['m']} measured here, {hows['c']} read from the "
             f"code and docs, {hows['u']} believed but never tried (most need the phone).")
    L.append("")
    L.append("## By domain")
    L.append("")
    L.append("| Domain | Weight | Loop3D | Godot | Godot web | Ahead | Behind | Missing (0) |")
    L.append("|---|---|---|---|---|---|---|---|")
    for d, r in per.items():
        L.append(f"| {d} · {r['name']} | ×{r['weight']} | {r['loop3d']:.2f} | {r['godot_desktop']:.2f} | "
                 f"{r['godot_web']:.2f} | {r['ahead']} | {r['behind']} | {r['zeros']} |")
    L.append("")
    L.append("## The measured cards (both engines, one machine)")
    L.append("")
    L.append(f"{measured.get('date', '')}, {measured.get('machine', '')}; Godot {measured.get('godot', '')}. "
             "Native, not the phone: these compare the engines' own code (script and physics), which the phone "
             "runs the same way, only slower. The same scene and counts on both sides "
             "(`tools/yardstick.cpp`, `tests/yardstick/godot/bench.gd`).")
    L.append("")
    L.append("| Card | Test | Loop3D | Godot (its own physics) | Godot (Jolt) | Better |")
    L.append("|---|---|---|---|---|---|")
    for cid in sorted(LOWER_IS_BETTER | HIGHER_IS_BETTER, key=lambda c: (c[0] != "K", c)):
        rs = {r["engine"]: r for r in measured["results"] if r["card"] == cid}
        lo = rs.get("loop3d")
        g1 = rs.get("godot-DEFAULT")
        g2 = rs.get("godot-Jolt Physics")
        fmt = lambda r: f"{r['value']:g} {r['unit']} ({r['detail']})" if r else "—"
        gv = best_godot(measured, cid)
        lv = lo["value"] if lo else None
        better = "—"
        if lv is not None and gv is not None:
            if lv == gv:
                better = "level"
            else:
                lwin = lv < gv if cid in LOWER_IS_BETTER else lv > gv
                better = "**Loop3D**" if lwin else "Godot"
        L.append(f"| {cid} | {cs[cid]['test']} | {fmt(lo)} | {fmt(g1)} | {fmt(g2) if cid[0] == 'I' else '(same)'} | {better} |")
    L.append("")
    L.append("## The upgrade list: where Loop3D is behind Godot")
    L.append("")
    L.append("Most important first (the domain's weight × how far behind). Cost is weighed when each is written as a "
             "work order (`docs/WORK_ORDERS.md`); the owner picks the order.")
    L.append("")
    L.append("### To build (known from the code or measured)")
    L.append("")
    L.append("| # | Card | Test | Loop3D → Godot | Today | To reach Godot |")
    L.append("|---|---|---|---|---|---|")
    for i, e in enumerate([e for e in behind if e["how"] != "u"], 1):
        L.append(f"| {i} | {e['card']} | {e['test']} | {e['loop3d']} → {e['godot']} | {e['why']} | {e['need']} |")
    L.append("")
    L.append("### To measure first (never tried; most need the phone, and may already be fine)")
    L.append("")
    L.append("| Card | Test | Mark today | Why | The bar |")
    L.append("|---|---|---|---|---|")
    for e in [e for e in behind if e["how"] == "u"]:
        L.append(f"| {e['card']} | {e['test']} | {e['loop3d']} | {e['why']} | {e['need']} |")
    L.append("")
    L.append("## Where Loop3D is already ahead of Godot")
    L.append("")
    L.append("| Card | Test | Loop3D | Godot | Why |")
    L.append("|---|---|---|---|---|")
    for e in ahead:
        L.append(f"| {e['card']} | {e['test']} | {e['loop3d']} | {e['godot']} | {e['why']} |")
    L.append("")
    SCORES_MD.write_text("\n".join(L))
    print(f"Loop3D {total['loop']} · Godot {total['gd']} (desktop) · {total['gw']} (web); at or above Godot on "
          f"{at_godot}/{len(cs)}; behind {len(behind)}, ahead {len(ahead)} -> {SCORES_MD.relative_to(ROOT)}")
    return 0


if __name__ == "__main__":
    cmd = sys.argv[1] if len(sys.argv) > 1 else "check"
    if cmd == "check":
        sys.exit(check())
    if cmd == "measure":
        sys.exit(measure(sys.argv[2] if len(sys.argv) > 2 else os.environ.get("GODOT", "")))
    if cmd == "score":
        sys.exit(score())
    print(__doc__)
    sys.exit(2)
