#!/usr/bin/env python3
"""Bigger, livelier talking face.  GitHub runs this before the models are converted.
It edits source/main.c and tools/model2h.py inside the build only (your files in the repo are not changed)."""
import os, re, sys

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")

def read(p):
    return open(os.path.join(ROOT, p), encoding="utf-8").read()

def write(p, s):
    open(os.path.join(ROOT, p), "w", encoding="utf-8").write(s)

def loose(s):
    """match the text no matter how it is spaced"""
    return r"\s*".join(re.escape(w) for w in re.findall(r"\w+|[^\w\s]", s))

def swap(text, pattern, new, what):
    out, n = re.subn(pattern, lambda m: new, text, count=1, flags=re.S)
    if n != 1:
        sys.exit("PATCH ERROR: could not find " + what)
    return out

# ---- main.c: more sensitive and more lively ----
c = read("source/main.c")
c = swap(c, loose("#define VC_FACE_QUIET") + r"\s+[\d.]+f", "#define VC_FACE_QUIET   60.0f", "VC_FACE_QUIET")
c = swap(c, loose("#define VC_FACE_YELL") + r"\s+[\d.]+f", "#define VC_FACE_YELL    1800.0f", "VC_FACE_YELL")
old = (loose("const float t = clampf((lvl - VC_FACE_QUIET) / (VC_FACE_YELL - VC_FACE_QUIET), 0.0f, 1.0f);")
       + r"\s*" + loose("g_act[e].talk += (t - g_act[e].talk) * (t > g_act[e].talk ? 0.6f : 0.25f);"))
new = """static float avg[NUM_ACTORS];
		float t = clampf((lvl - VC_FACE_QUIET) / (VC_FACE_YELL - VC_FACE_QUIET), 0.0f, 1.0f);
		t = powf(t, 0.65f);                                    /* quiet talking already moves a lot */
		avg[e] += (t - avg[e]) * 0.08f;
		if (t > 0.0f) t = clampf(t + 1.4f * (t - avg[e]), 0.05f, 1.0f);   /* exaggerate every syllable */
		g_act[e].talk += (t - g_act[e].talk) * (t > g_act[e].talk ? 0.85f : 0.55f);"""
c = swap(c, old, new, "the talking face code")
write("source/main.c", c)

# ---- model2h.py: the model's own mouth and eyes stretch much more ----
SHAPE = '''def refine_mouth(tris, face, opt, limit):
    """add triangles around the mouth, so there is something to stretch"""
    spots, w, h = face
    mx, my, mz = spots[2]
    mw, mh = opt.get("mouthsize", 0.34) * w, 0.11 * h
    todo, done = list(tris), []
    while todo:
        t = todo.pop()
        best = None
        for e in range(3):
            a, b = t[e], t[(e + 1) % 3]
            L = math.dist(a[0], b[0])
            m = mul(add(a[0], b[0]), 0.5)
            if (L > limit * w and abs(m[0] - mx) < 1.6 * mw and -7.0 * mh < m[1] - my < 4.0 * mh
                    and m[2] > mz - 0.45 * w and (best is None or L > best[0])):
                best = (L, e, m)
        if best is None:
            done.append(t)
            continue
        _, e, m = best
        a, b, c = t[e], t[(e + 1) % 3], t[(e + 2) % 3]
        mid = (m, mul(add(a[1], b[1]), 0.5))
        todo += [[a, mid, c], [mid, b, c]]
    return done

def talk_shape(p, col, t, face, opt):
    """the model's OWN head at loudness t: eyes grow, mouth stretches wide open"""
    spots, w, h = face
    x, y, z = p
    R = opt.get("eyesize", 0.2) * w
    for ex, ey, ez in spots[:2]:
        d = math.hypot(p[0] - ex, p[1] - ey)
        if d < 2.0 * R and p[2] > ez - 0.45 * w:
            f = 1.0 - smooth(R, 2.0 * R, d)
            g = 1.0 + 1.1 * t * f
            x, y, z = ex + (x - ex) * g, ey + (y - ey) * g, z + 0.35 * R * t * f
    mx, my, mz = spots[2]
    mw, mh = opt.get("mouthsize", 0.34) * w, 0.11 * h
    fx = 1.0 - smooth(0.8 * mw, 1.6 * mw, abs(p[0] - mx))
    dy = p[1] - my
    if fx > 0 and -7.0 * mh < dy < 4.0 * mh and p[2] > mz - 0.45 * w:
        s = 3.8 * t * fx
        if dy < -mh:
            move = -mh * s * (1.0 - smooth(mh, 7.0 * mh, -dy))
        elif dy < 0:
            move = dy * s
        elif dy < mh:
            move = dy * s * 0.45
        else:
            move = mh * s * 0.45 * (1.0 - smooth(mh, 4.0 * mh, dy))
        y += move - 0.8 * mh * t * fx                        # the jaw drops
        side = 1.0 - smooth(mh, 4.0 * mh, abs(dy))
        x += (p[0] - mx) * 0.35 * t * fx * side              # and gets wider
        inside = (1.0 - smooth(0.6, 1.05, math.hypot((p[0] - mx) / mw, dy / (mh * 1.1)))) * min(1.0, t * 2.0)
        col = tuple(c * (1 - inside) + d_ * inside for c, d_ in zip(col, (0.22, 0.02, 0.03)))
    return (x, y, z), col

'''
m = read("tools/model2h.py")
m = swap(m, r"LEVELS = \d+(?=\s)", "LEVELS = 9", "LEVELS")
m = swap(m, r"def talk_shape\(.*?(?=def colour\()", SHAPE, "talk_shape")
line = 'small = decimate(front, int(budget["HEAD"] * 0.62)) + decimate(back, int(budget["HEAD"] * 0.38))'
found = re.search(r"\n( +)" + re.escape(line), m)
if not found:
    sys.exit("PATCH ERROR: could not find the head code")
pad = found.group(1)
extra = [
    'mid_h = centres["HEAD"]',
    'moved = [[(sub(p, mid_h), col) for p, col in t] for t in small]',
    'moved = refine_mouth(moved, face, opt, 0.07 if budget["HEAD"] > 1000 else 0.12)',
    'small = [[(add(p, mid_h), col) for p, col in t] for t in moved]',
]
m = m[:found.end()] + "".join("\n" + pad + x for x in extra) + m[found.end():]
write("tools/model2h.py", m)
print("talking face patched")
