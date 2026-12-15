"""Effets d'animation. Chaque effet reçoit le nombre de LEDs, le temps (s), le preset
et sa palette, et renvoie une liste de (r, g, b) en flottants 0-1.

Les LEDs sont supposées faire le tour de l'écran : la position p = i / n est cyclique.
"""
import math

TAU = math.pi * 2


# ------------------------------------------------------------ utilitaires ---

def _hash(i):
    i = (i * 374761393 + 668265263) & 0xFFFFFFFF
    i = ((i ^ (i >> 13)) * 1274126177) & 0xFFFFFFFF
    return ((i ^ (i >> 16)) & 0xFFFF) / 65535.0


def noise(x, seed=0):
    """Bruit de valeur 1D lissé, 0..1."""
    xi = math.floor(x)
    f = x - xi
    f = f * f * (3 - 2 * f)
    a = _hash(int(xi) + seed * 7919)
    b = _hash(int(xi) + 1 + seed * 7919)
    return a + (b - a) * f


def fbm(x, seed=0):
    return (noise(x, seed) * 0.6 + noise(x * 2.1 + 17.3, seed + 1) * 0.3 + noise(x * 4.3 + 5.1, seed + 2) * 0.1)


def cyc_noise(p, t, freq, speed, seed=0):
    """Bruit qui boucle proprement autour de l'écran (pas de couture entre la 1re et la dernière LED)."""
    a = noise(p * freq + t * speed, seed)
    b = noise((p - 1.0) * freq + t * speed, seed)
    return a * (1 - p) + b * p


def mix(c1, c2, k):
    # mélange "perceptif" (en carré) : évite les zones grisâtres entre deux couleurs vives
    return tuple(math.sqrt(max(0.0, a * a * (1 - k) + b * b * k)) for a, b in zip(c1, c2))


def scale(c, k):
    return (c[0] * k, c[1] * k, c[2] * k)


def pal_at(pal, t, cyclic=True):
    n = len(pal)
    if n == 1:
        return pal[0]
    if cyclic:
        t = t % 1.0
        x = t * n
        i = int(x) % n
        j = (i + 1) % n
    else:
        t = min(max(t, 0.0), 1.0)
        x = t * (n - 1)
        i = min(int(x), n - 2)
        j = i + 1
    f = min(max(x - math.floor(x) if cyclic else x - i, 0.0), 1.0)
    f = f * f * (3 - 2 * f)
    return mix(pal[i], pal[j], f)


def hsv(h, s, v):
    h = (h % 1.0) * 6
    i = int(h)
    f = h - i
    p, q, r = v * (1 - s), v * (1 - s * f), v * (1 - s * (1 - f))
    return [(v, r, p), (q, v, p), (p, v, r), (p, q, v), (r, p, v), (v, p, q)][i % 6]


# ---------------------------------------------------------------- effets ----

def fx_static(n, t, pr, pal):
    sc, sp = pr.get("scale", 1.0), pr.get("speed", 0.0)
    return [pal_at(pal, i / n * sc + t * sp) for i in range(n)]


def fx_gradient(n, t, pr, pal):
    sc, sp = pr.get("scale", 1.0), pr.get("speed", 0.02)
    return [pal_at(pal, i / n * sc + t * sp) for i in range(n)]


def fx_breathe(n, t, pr, pal):
    sp = pr.get("speed", 0.02)
    period = pr.get("period", 9.0)
    spread = pr.get("scale", 0.15)
    depth = pr.get("depth", 0.45)
    k = 1 - depth + depth * (0.5 - 0.5 * math.cos(TAU * t / period))
    return [scale(pal_at(pal, t * sp + i / n * spread), k) for i in range(n)]


def fx_aurora(n, t, pr, pal):
    sp = pr.get("speed", 0.08)
    sc = pr.get("scale", 3.0)
    floor = pr.get("floor", 0.25)
    out = []
    for i in range(n):
        p = i / n
        h = cyc_noise(p, t, sc, sp, 1) * 0.7 + cyc_noise(p, t, sc * 2.3, -sp * 1.4, 2) * 0.3
        v = cyc_noise(p, t, sc * 1.3, sp * 1.7, 3)
        v = floor + (1 - floor) * (v * v * (3 - 2 * v))
        out.append(scale(pal_at(pal, (h - 0.15) * 1.4, cyclic=False), v))
    return out


def fx_ocean(n, t, pr, pal):
    sp = pr.get("speed", 0.05)
    sc = pr.get("scale", 2.0)
    out = []
    for i in range(n):
        p = i / n
        base = pal_at(pal[:-1] if len(pal) > 2 else pal, cyc_noise(p, t, sc, sp, 4), cyclic=False)
        w = 0.5 + 0.25 * math.sin(TAU * (p * 2 - t * sp * 1.2)) + 0.25 * math.sin(TAU * (p * 3 + t * sp * 0.8) + 1.3)
        crest = max(0.0, w - 0.72) / 0.28
        c = mix(base, pal[-1], crest * 0.8)
        out.append(scale(c, 0.45 + 0.55 * w))
    return out


def fx_candle(n, t, pr, pal):
    sp = pr.get("speed", 1.0)
    out = []
    for i in range(n):
        p = i / n
        hue = cyc_noise(p, t, 4.0, 0.15 * sp, 5)
        slow = noise(t * 0.9 * sp + i * 0.37, 6)
        fast = noise(t * 6.0 * sp + i * 1.91, 7)
        k = 0.55 + 0.33 * slow + 0.12 * fast
        out.append(scale(pal_at(pal, hue, cyclic=False), k))
    return out


def fx_twinkle(n, t, pr, pal):
    sp = pr.get("speed", 1.0)
    density = pr.get("density", 10)  # plus c'est haut, plus les étincelles sont rares
    base_k = pr.get("floor", 0.35)
    out = []
    for i in range(n):
        p = i / n
        base = scale(pal[0], base_k * (0.8 + 0.4 * cyc_noise(p, t, 3, 0.03, 8)))
        rate = (0.15 + 0.25 * _hash(i * 3 + 1)) * sp
        phase = _hash(i * 3 + 2) * TAU
        s = max(0.0, math.sin(t * rate * TAU / 4 + phase)) ** density
        star = pal[1 + int(_hash(i * 3 + 3) * (len(pal) - 1)) % max(1, len(pal) - 1)] if len(pal) > 1 else pal[0]
        out.append(mix(base, star, s))
    return out


def fx_orbit(n, t, pr, pal):
    sp = pr.get("speed", 0.03)
    width = pr.get("scale", 0.12)
    bg = scale(pal[0], pr.get("floor", 0.4))
    spots = [(t * sp, pal[1 % len(pal)]), (0.5 - t * sp * 0.7, pal[2 % len(pal)])]
    out = []
    for i in range(n):
        p = i / n
        c = bg
        for pos, col in spots:
            d = abs((p - pos + 0.5) % 1.0 - 0.5)
            k = math.exp(-(d / width) ** 2)
            c = mix(c, col, k)
        out.append(c)
    return out


def fx_rainbow(n, t, pr, pal):
    sp = pr.get("speed", 0.01)
    sat = pr.get("saturation", 0.65)
    sc = pr.get("scale", 1.0)
    return [hsv(i / n * sc + t * sp, sat, 1.0) for i in range(n)]


def fx_lava(n, t, pr, pal):
    sp = pr.get("speed", 0.04)
    sc = pr.get("scale", 2.5)
    out = []
    for i in range(n):
        p = i / n
        h = cyc_noise(p, t, sc, sp, 9) * 0.6 + cyc_noise(p, t, sc * 0.5, -sp * 0.6, 10) * 0.4
        h = h * h * (3 - 2 * h)
        v = 0.55 + 0.45 * cyc_noise(p, t, sc * 1.7, sp * 1.3, 11)
        out.append(scale(pal_at(pal, h, cyclic=False), v))
    return out


EFFECTS = {
    "static": fx_static,
    "gradient": fx_gradient,
    "breathe": fx_breathe,
    "aurora": fx_aurora,
    "ocean": fx_ocean,
    "candle": fx_candle,
    "twinkle": fx_twinkle,
    "orbit": fx_orbit,
    "rainbow": fx_rainbow,
    "lava": fx_lava,
}


def render(n, t, preset, pal):
    fn = EFFECTS.get(preset.get("effect", "gradient"), fx_gradient)
    k = preset.get("brightness", 1.0)
    return [scale(c, k) for c in fn(n, t, preset, pal)]
