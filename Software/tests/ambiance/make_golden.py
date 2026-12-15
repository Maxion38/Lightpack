"""Generates golden.json for AmbianceEffectsTest from the Python reference.

Run it again whenever effects_reference.py or the seed presets change:

    python -I make_golden.py

The C++ port (src/ambiance/AmbianceEffects.cpp) must reproduce these values.
"""
import json
import os
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
sys.dont_write_bytecode = True  # keep __pycache__ out of the repository
sys.path.insert(0, HERE)
import effects_reference as fx  # noqa: E402

PRESETS = os.path.join(HERE, "..", "..", "res", "ambiances", "presets.json")

# Extra presets covering defaults (no parameters), short palettes and fallbacks
SYNTHETIC = [{"name": "defaults %s" % name, "effect": name, "palette": ["#102030", "#FF8000", "#00C0FF", "#FFFFFF"]}
             for name in fx.EFFECTS] + [
    {"name": "one color", "effect": "gradient", "palette": ["#FF0000"]},
    {"name": "two colors ocean", "effect": "ocean", "palette": ["#003366", "#AADDFF"]},
    {"name": "two colors orbit", "effect": "orbit", "palette": ["#000000", "#FF00FF"]},
    {"name": "one color twinkle", "effect": "twinkle", "palette": ["#334455"], "density": 3},
    {"name": "unknown effect", "effect": "does-not-exist", "palette": ["#123", "#ABC"], "speed": 0.5},
    {"name": "negative speed", "effect": "aurora", "palette": ["#000000", "#00FF88", "#8800FF"], "speed": -0.3},
]

COUNTS = [106, 7, 1]
TIMES = [0.0, 0.7, 13.37, 251.9, 86400.123]
SAMPLE_STEP = 5  # every 5th LED for the big strip, to keep the file small


def hex_to_rgb(h):
    h = h.strip().lstrip("#")
    if len(h) == 3:
        h = "".join(c * 2 for c in h)
    return (int(h[0:2], 16) / 255.0, int(h[2:4], 16) / 255.0, int(h[4:6], 16) / 255.0)


def main():
    with open(PRESETS, encoding="utf-8") as f:
        presets = [p for p in json.load(f)["presets"] if p.get("name")]
    all_presets = presets + SYNTHETIC
    cases = []
    for index, preset in enumerate(all_presets):
        pal = [hex_to_rgb(c) for c in preset["palette"]]
        for n in COUNTS:
            step = SAMPLE_STEP if n > 20 else 1
            for t in TIMES:
                frame = fx.render(n, t, preset, pal)
                leds = list(range(0, n, step))
                cases.append({
                    "preset": index,
                    "n": n,
                    "t": t,
                    "leds": leds,
                    "rgb": [[round(v, 9) for v in frame[i]] for i in leds],
                })
    out = os.path.join(HERE, "golden.json")
    with open(out, "w", encoding="utf-8", newline="\n") as f:
        json.dump({"generated_by": "make_golden.py", "presets": all_presets, "cases": cases}, f, ensure_ascii=False, separators=(",", ":"))
    print("%d cases written to %s (%d bytes)" % (len(cases), out, os.path.getsize(out)))


if __name__ == "__main__":
    main()
