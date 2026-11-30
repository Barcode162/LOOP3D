# The Point of It All

A 16½-minute narrated film for J Production: what the point of it all is, seen at every zoom level
(the universe's rules, where we are in space and time, a human life from newborn to the oldest, what humans
and machines have and know, what we've done, infinity), ending where all of them meet.

Made 2026-11-30 at the owner's request. **It is not made with Loop3D.** It is a separate film, drawn with plain
canvas code in the test browser, so it is kept here as a recipe, outside the engine.

## What is here
| File | What it is |
|---|---|
| `script.txt` | The narration: one line per voice take, grouped into scenes and chapters. Edit words here. |
| `tools/voice.py` | Speaks the script with the Kokoro voice; writes the narration, the timing of every word, and captions. |
| `film/*.js`, `film/film.html` | The pictures: one palette, one type family (Inter), one symbol (the warm point). Each scene listens for the words it shows. |
| `tools/render.js`, `tools/render_all.sh` | Draws every frame in the test browser and encodes it (12 pieces, 4 at a time). |
| `tools/music.py` | The score (a slow pad that follows the chapters, a chime at each chapter card) and the mix. |

## Rebuild
```
python -I tools/voice.py <models> <out>       # needs kokoro-onnx, misaki[en], soundfile (and the model files below)
tools/render_all.sh <out>/timeline.json <out>/parts      # about 35 minutes on 4 cores
python -I tools/music.py <out>
tools/finish.sh <out> <out>/the-point-of-it-all.mp4    # joins the pieces, levels the sound, adds captions
```
Model files (not in the repo, 350 MB): `kokoro-v1.0.onnx` and `voices-v1.0.bin` from
github.com/thewh1teagle/kokoro-onnx releases (`model-files-v1.0`).

## Credits and licences
- Voice: Kokoro-82M by hexgrad, voice `am_michael`, Apache-2.0 (run with kokoro-onnx, MIT; words to sounds with misaki, MIT).
- Type: Inter by Rasmus Andersson, SIL Open Font License 1.1.
- Music, pictures and words: made for this film.

## Sources for the numbers
NASA/JPL (Voyager 1 reached one light-day on 18 Nov 2026) · IEA, *Energy and AI* (2025): data centres 415 TWh in
2024, about 945 TWh expected in 2030 · Our World in Data (child mortality 1800 and today; life expectancy) · WHO
(smallpox) · Harvard Study of Adult Development (since 1938) · TOP500 (El Capitan, about 1.8 exaflops at about
30 MW) · Harvard Center on the Developing Child (a million new connections a second) · Y. LeCun's estimate of a
four-year-old's visual input · Energy Institute statistical review (about 20 TW of world energy use).
