"""The narrator: reads script.txt, speaks every line with the Kokoro voice, and writes
narration.wav (24 kHz), timeline.json (when every scene, line and word starts) and captions.srt.

    python -I tools/voice.py <models dir> <out dir>

Unchanged sentences come from the cache, so editing one line re-speaks only that line.
"""
import hashlib, json, os, re, sys
import numpy as np, soundfile as sf

HERE = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
VOICE, SPEED, SR = "am_michael", 0.85, 24000
LEAD = 3.2          # quiet seconds before the first word (the picture opens first)
GAP_SENT = 0.36     # between sentences inside one line
GAP_LINE = 0.66     # after a line
GAP_ASK = 0.80      # after a line that ends in a question
GAP_SCENE = 2.4     # added before each new scene
TAIL = 16.0         # after the last word: the closing picture and the credits


def parse(path):
    scenes = []
    for raw in open(path, encoding="utf-8"):
        s = raw.strip()
        if not s or s.startswith("#"):
            continue
        if s.startswith("@"):
            sid, _, title = s[1:].partition("|")
            scenes.append({"id": sid.strip(), "title": title.strip(), "lines": []})
            continue
        m = re.match(r"\[(\w+)\]\s*(.*?)\s*(?:\|\s*([\d.]+))?$", s)
        if not m:
            raise SystemExit(f"bad line: {s}")
        scenes[-1]["lines"].append({"key": m[1], "text": m[2], "pause": float(m[3]) if m[3] else None})
    return scenes


def sentences(text):
    return [p for p in re.split(r"(?<=[.?!])\s+", text) if p]


def silent_runs(a, min_len=0.075):
    """(start, end) seconds of quiet stretches inside a take."""
    hop = int(SR * 0.01)
    n = len(a) // hop
    rms = np.sqrt(np.mean(a[: n * hop].reshape(n, hop) ** 2, axis=1) + 1e-12)
    db = 20 * np.log10(rms / (rms.max() + 1e-9))
    quiet = db < -34
    runs, i = [], 0
    while i < n:
        if quiet[i]:
            j = i
            while j < n and quiet[j]:
                j += 1
            if (j - i) * 0.01 >= min_len and i > 0 and j < n:
                runs.append((i * 0.01, j * 0.01))
            i = j
        else:
            i += 1
    return runs


def word_times(tokens, dur, audio):
    """Start time of each spoken token, by its share of phonemes, pinned to the pauses heard at commas."""
    items, pos = [], 0.0
    for t in tokens:
        ph = (t.phonemes or "").replace("ˈ", "").replace("ˌ", "")
        txt = t.text
        if ph and re.search(r"\w", txt):
            items.append({"w": txt, "at": pos, "kind": "word"})
            pos += len(ph) + 1.2
        elif txt in (",", ";", ":", "—", "-", "–"):
            items.append({"w": txt, "at": pos, "kind": "pause"})
            pos += 3.0
    total = max(pos, 1e-6)
    pauses = [it for it in items if it["kind"] == "pause"]
    runs = silent_runs(audio)
    anchors = [(0.0, 0.0), (total, dur)]
    used = set()
    for p in pauses:
        guess = p["at"] / total * dur
        best = None
        for k, (a, b) in enumerate(runs):
            if k in used:
                continue
            c = (a + b) / 2
            if abs(c - guess) < 0.35 * dur and (best is None or abs(c - guess) < abs(best[1] - guess)):
                best = (k, c, a, b)
        if best:
            used.add(best[0])
            anchors.append((p["at"], best[2]))           # the pause starts where the quiet starts
            anchors.append((p["at"] + 3.0, best[3]))     # and the next word where it ends
    anchors.sort()
    xs, ys = [anchors[0][0]], [anchors[0][1]]
    for x, y in anchors[1:]:
        if x > xs[-1] and y >= ys[-1]:
            xs.append(x); ys.append(y)
    return [(it["w"], float(np.interp(it["at"], xs, ys))) for it in items if it["kind"] == "word"]


def main():
    models, out = sys.argv[1], sys.argv[2]
    os.makedirs(os.path.join(out, "cache"), exist_ok=True)
    from kokoro_onnx import Kokoro
    from misaki import en, espeak
    g2p = en.G2P(trf=False, british=False, fallback=espeak.EspeakFallback(british=False))
    tts = None
    scenes = parse(os.path.join(HERE, "script.txt"))

    track, t = [np.zeros(int(LEAD * SR), np.float32)], LEAD
    timeline = {"voice": VOICE, "speed": SPEED, "scenes": [], "lines": {}}
    srt, n_cue = [], 0
    for si, sc in enumerate(scenes):
        if si:
            track.append(np.zeros(int(GAP_SCENE * SR), np.float32)); t += GAP_SCENE
        timeline["scenes"].append({"id": sc["id"], "title": sc["title"], "first": sc["lines"][0]["key"]})
        for ln in sc["lines"]:
            line = {"scene": sc["id"], "text": ln["text"], "s": t, "w": [], "sent": []}
            parts = sentences(ln["text"])
            for pi, sent in enumerate(parts):
                h = hashlib.sha1(f"{VOICE}|{SPEED}|{sent}".encode()).hexdigest()[:16]
                cache = os.path.join(out, "cache", h)
                if os.path.exists(cache + ".wav"):
                    a, _ = sf.read(cache + ".wav", dtype="float32")
                    words = json.load(open(cache + ".json"))
                else:
                    if tts is None:
                        tts = Kokoro(os.path.join(models, "kokoro-v1.0.onnx"), os.path.join(models, "voices-v1.0.bin"))
                    ph, toks = g2p(sent)
                    a, _ = tts.create(ph, voice=VOICE, speed=SPEED, is_phonemes=True)
                    a = a.astype(np.float32)
                    words = word_times(toks, len(a) / SR, a)
                    sf.write(cache + ".wav", a, SR)
                    json.dump(words, open(cache + ".json", "w"))
                line["sent"].append([t, t + len(a) / SR])
                line["w"] += [[re.sub(r"[^\w']", "", w.lower()), round(t + wt, 3)] for w, wt in words]
                n_cue += 1
                srt.append((n_cue, t, t + len(a) / SR, sent))
                track.append(a); t += len(a) / SR
                if pi < len(parts) - 1:
                    track.append(np.zeros(int(GAP_SENT * SR), np.float32)); t += GAP_SENT
            line["e"] = t
            gap = ln["pause"] if ln["pause"] is not None else (GAP_ASK if ln["text"].endswith("?") else GAP_LINE)
            track.append(np.zeros(int(gap * SR), np.float32)); t += gap
            timeline["lines"][ln["key"]] = line
    track.append(np.zeros(int(TAIL * SR), np.float32)); t += TAIL
    timeline["duration"] = t
    audio = np.concatenate(track)
    sf.write(os.path.join(out, "narration.wav"), audio, SR)
    json.dump(timeline, open(os.path.join(out, "timeline.json"), "w"), indent=0)

    def ts(x):
        ms = int(round(x * 1000)); return f"{ms//3600000:02}:{ms//60000%60:02}:{ms//1000%60:02},{ms%1000:03}"
    with open(os.path.join(out, "captions.srt"), "w", encoding="utf-8") as f:
        for n, a, b, s in srt:
            f.write(f"{n}\n{ts(a)} --> {ts(b + 0.25)}\n{s}\n\n")
    words = sum(len(l["text"].split()) for l in timeline["lines"].values())
    print(f"{len(timeline['lines'])} lines, {words} words, {t/60:.1f} min ({t:.0f} s)")


if __name__ == "__main__":
    main()
