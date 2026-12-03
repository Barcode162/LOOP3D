#!/usr/bin/env python3
"""Make Swordbound's public data tables (data/*.json) from the private plan pack.

    python3 projects/swordbound/import_data.py <the pack's data folder>

Only the fields listed below are copied, so a note or a field the pack keeps for
the owner never reaches this public repo. The pack's secret table is never read.
Each gate adds the tables and fields it needs here, after reading them.
"""
import json
import re
import sys
from pathlib import Path

here = Path(__file__).resolve().parent
out = here / "data"

# the rules: every number the fight, the stamina, the minds and the growth use
RULES = ["combat", "stamina", "speeds_mps", "jump_m", "class_factor", "crit", "rarity_factor",
         "defense_factor", "formulas", "respawn_s", "mind", "death", "unlocks", "price", "sell", "drops", "day"]
WEAPON = ["name", "class", "level", "tier", "damage", "crit", "cap", "buy", "sell", "brief"]
MOB = ["name", "kind", "floor", "level", "arch", "hp", "damage", "exp", "gild", "respawn_s", "beh", "look", "mind"]
MOB_FLOORS = {1}  # P1: the first floor's mobs (the boar first)

# each class's combo, ours: where each hit's blade starts and ends round the body
# (degrees, + to the right), the tilt of its arc (90 is overhead), and the finisher's step
PATHS = {
    "longsword": [{"from": 70, "to": -60, "tilt": 30}, {"from": -65, "to": 65, "tilt": -10},
                  {"from": 70, "to": -55, "tilt": 5}, {"from": 80, "to": -50, "tilt": 80, "lunge": 0.6}],
    "dual longswords": [{"from": 65, "to": -55, "tilt": 20}, {"from": -60, "to": 60, "tilt": -15},
                        {"from": 75, "to": -60, "tilt": 45}, {"from": 0, "to": 0, "tilt": 0, "spin": True}],
    "greatsword": [{"from": 80, "to": -70, "tilt": 25}, {"from": -75, "to": 70, "tilt": -20},
                   {"from": 85, "to": -45, "tilt": 85, "lunge": 0.8}],
    "katana": [{"from": -60, "to": 70, "tilt": -40}, {"from": 70, "to": -60, "tilt": 15},
               {"from": -50, "to": 75, "tilt": -60}, {"from": 75, "to": -50, "tilt": 80, "lunge": 0.5}],
    "rapier": [{"thrust": True}, {"from": 40, "to": -30, "tilt": 10}, {"thrust": True},
               {"thrust": True, "strikes": 2}, {"thrust": True, "lunge": 1.0}],
}


def number(text):
    m = re.search(r"-?\d+(\.\d+)?", str(text))
    return float(m.group()) if m else None


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    pack = Path(sys.argv[1])
    settings = json.loads((pack / "settings.json").read_text())
    items = json.loads((pack / "items.json").read_text())
    mobs = json.loads((pack / "mobs.json").read_text())

    rules = {k: settings[k] for k in RULES}

    classes = {}
    for row in settings["classes"]:
        key = row["Class"].lower()
        frames = [int(n) for n in re.findall(r"\d+", row["Frames at 30 fps (wind-up, hit, recovery)"])]
        classes[key.replace(" ", "_")] = {
            "name": row["Class"],
            "hits": int(number(row["Combo"])),
            "frames": frames,  # at 30 a second: wind-up, the blade's window, recovery
            "reach": number(row["Reach"]),
            "arc": number(row["Arc"]),
            "thrust": "thrust" in row["Arc"],
            "swings_per_s": number(row["Swings/s"]),
            "crit": number(row["Crit"]) / 100,
            "hands": 3 if key.startswith("dual") else (2 if key == "greatsword" else 1),
            "combo": PATHS[key],
        }
        if len(PATHS[key]) != classes[key.replace(" ", "_")]["hits"]:
            sys.exit(f"{key}: the combo has {len(PATHS[key])} paths for {classes[key.replace(' ', '_')]['hits']} hits")

    weapons = {w["id"].removeprefix("w_"): {k: w[k] for k in WEAPON if k in w} for w in items if w["kind"] == "weapon"}
    foes = {m["id"].split("_", 1)[1]: {k: m[k] for k in MOB if k in m} for m in mobs if m.get("floor") in MOB_FLOORS}

    tables = {"rules": rules, "classes": classes, "weapons": weapons, "mobs": foes}
    # nothing written names where a number came from: the copied text is checked for a game's initials and a version
    for name, table in tables.items():
        text = json.dumps(table)
        if re.search(r"\b[A-Z]{2,4}\d\b", text, re.I):
            sys.exit(f"{name}: a note naming a source got through; add a field to the keep-list with care")
    out.mkdir(exist_ok=True)
    for name, table in tables.items():
        (out / f"{name}.json").write_text(json.dumps(table, indent=1, ensure_ascii=False) + "\n")
        print(f"data/{name}.json: {len(table)} entries")


main()
