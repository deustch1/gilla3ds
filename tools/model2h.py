#!/usr/bin/env python3
"""Turns your FULL models into source/models_gen.h.  GitHub runs this before every build.

   models/player.glb    every gorilla in the game
   models/monster1.glb  the normal monster (without it, the player model is used)
   models/monster2.glb  the void gorilla (without it, the player model is used)

The script cuts each model into head, chest, belly, upper arms, forearms and hands by itself.
Open models_preview_*.png (download "model-preview" on the Actions page) to see where it cut.
models/model.txt, optional, one line per model:   player turn=180 size=1.1 armcut=0.35 head=0.3
The talking eyes and mouth can be moved too (fractions of half the head):   player eyex=0.36 eyey=0.12 mouthy=-0.42
"""
import base64, io, json, math, os, struct, sys

def die(msg):
    sys.exit("MODEL ERROR: " + msg)

def load_glb(path):
    d = open(path, "rb").read()
    if d[:4] != b"glTF":
        die(path + " is not a .glb file")
    off, js, bin_ = 12, None, b""
    while off + 8 <= len(d):
        n, kind = struct.unpack_from("<II", d, off)
        chunk = d[off + 8:off + 8 + n]
        if kind == 0x4E4F534A: js = json.loads(chunk)
        elif kind == 0x004E4942: bin_ = chunk
        off += 8 + n
    bad = set(js.get("extensionsRequired", [])) & {"KHR_draco_mesh_compression", "EXT_meshopt_compression",
                                                   "KHR_mesh_quantization", "KHR_texture_basisu"}
    if bad:
        die(path + " is compressed (" + ", ".join(bad) + "). Export it again with compression OFF.")
    return js, bin_

FMT = {5120: "b", 5121: "B", 5122: "h", 5123: "H", 5125: "I", 5126: "f"}
NCOMP = {"SCALAR": 1, "VEC2": 2, "VEC3": 3, "VEC4": 4}

def accessor(js, bin_, i):
    a = js["accessors"][i]
    if "bufferView" not in a or "sparse" in a:
        die("this .glb uses sparse data; export it again from Blender")
    v = js["bufferViews"][a["bufferView"]]
    f, n = FMT[a["componentType"]], NCOMP[a["type"]]
    size = struct.calcsize(f) * n
    stride = v.get("byteStride", size)
    base = v.get("byteOffset", 0) + a.get("byteOffset", 0)
    out = [struct.unpack_from("<" + f * n, bin_, base + k * stride) for k in range(a["count"])]
    if a.get("normalized"):
        m = {"b": 127.0, "B": 255.0, "h": 32767.0, "H": 65535.0}.get(f, 1.0)
        out = [tuple(x / m for x in t) for t in out]
    return out

def mat_mul(a, b):
    return [[sum(a[i][k] * b[k][j] for k in range(4)) for j in range(4)] for i in range(4)]

def node_matrix(n):
    if "matrix" in n:
        m = n["matrix"]
        return [[m[c * 4 + r] for c in range(4)] for r in range(4)]
    tx, ty, tz = n.get("translation", (0, 0, 0))
    x, y, z, w = n.get("rotation", (0, 0, 0, 1))
    sx, sy, sz = n.get("scale", (1, 1, 1))
    return [[(1 - 2 * (y * y + z * z)) * sx, 2 * (x * y - z * w) * sy, 2 * (x * z + y * w) * sz, tx],
            [2 * (x * y + z * w) * sx, (1 - 2 * (x * x + z * z)) * sy, 2 * (y * z - x * w) * sz, ty],
            [2 * (x * z - y * w) * sx, 2 * (y * z + x * w) * sy, (1 - 2 * (x * x + y * y)) * sz, tz],
            [0, 0, 0, 1]]

def to_srgb(c):
    c = min(max(c, 0.0), 1.0)
    return c * 12.92 if c <= 0.0031308 else 1.055 * c ** (1 / 2.4) - 0.055

def to_lin(c):
    return c / 12.92 if c <= 0.04045 else ((c + 0.055) / 1.055) ** 2.4

def images(js, bin_, folder):
    from PIL import Image
    out = []
    for im in js.get("images", []):
        if "bufferView" in im:
            v = js["bufferViews"][im["bufferView"]]
            o = v.get("byteOffset", 0)
            raw = bin_[o:o + v["byteLength"]]
        elif im.get("uri", "").startswith("data:"):
            raw = base64.b64decode(im["uri"].split(",", 1)[1])
        else:
            raw = open(os.path.join(folder, im["uri"]), "rb").read()
        out.append(Image.open(io.BytesIO(raw)).convert("RGB"))
    return out


ARM_LABEL, HEAD_LABEL, TORSO = "arm", "head", "torso"
PARTS = ["HEAD", "CHEST", "BELLY", "UP0", "FORE0", "HAND0", "UP1", "FORE1", "HAND1"]
LIMIT = [500, 400, 260, 90, 90, 130, 90, 90, 130]

def joint_label(js, parents, node):
    """what part of the body does this bone (or one of its parents) belong to?"""
    while node is not None:
        n = "".join(c for c in js["nodes"][node].get("name", "").lower() if c.isalnum()).replace("armature", "")
        if any(w in n for w in ("hand", "finger", "thumb", "palm", "pinky")): return "hand"
        if any(w in n for w in ("shoulder", "clavicle", "spine", "chest", "hips", "pelvis", "torso", "leg", "thigh")): return TORSO
        if "arm" in n or "elbow" in n: return ARM_LABEL
        if any(w in n for w in ("head", "neck", "jaw", "eye")): return HEAD_LABEL
        node = parents.get(node)
    return TORSO

def triangles(path):
    """list of (corners, label); a corner is (position, uv, vertex colour, material)"""
    js, bin_ = load_glb(path)
    mats = []
    imgs = images(js, bin_, os.path.dirname(path))
    for m in js.get("materials", []):
        p = m.get("pbrMetallicRoughness", {})
        t = p.get("baseColorTexture")
        img = None
        if t is not None:
            src = js["textures"][t["index"]].get("source")
            img = imgs[src] if src is not None else None
        mats.append((p.get("baseColorFactor", [1, 1, 1, 1])[:3], img))
    parents = {c: i for i, n in enumerate(js["nodes"]) for c in n.get("children", [])}
    tris = []

    def walk(i, parent):
        n = js["nodes"][i]
        m = mat_mul(parent, node_matrix(n))
        if "mesh" in n:
            skinned = "skin" in n
            use = [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]] if skinned else m
            joints = js["skins"][n["skin"]]["joints"] if skinned else []
            names = [joint_label(js, parents, j) for j in joints]
            for pr in js["meshes"][n["mesh"]]["primitives"]:
                if pr.get("mode", 4) != 4:
                    continue
                at = pr["attributes"]
                pos = accessor(js, bin_, at["POSITION"])
                pos = [tuple(sum(use[r][c] * p[c] for c in range(3)) + use[r][3] for r in range(3)) for p in pos]
                uv = accessor(js, bin_, at["TEXCOORD_0"]) if "TEXCOORD_0" in at else [(0, 0)] * len(pos)
                col = accessor(js, bin_, at["COLOR_0"]) if "COLOR_0" in at else [(1, 1, 1)] * len(pos)
                lab = [TORSO] * len(pos)
                if skinned and "JOINTS_0" in at:
                    jn = accessor(js, bin_, at["JOINTS_0"])
                    wt = accessor(js, bin_, at["WEIGHTS_0"])
                    lab = [names[int(j[max(range(4), key=lambda k: w[k])])] for j, w in zip(jn, wt)]
                idx = [x[0] for x in accessor(js, bin_, pr["indices"])] if "indices" in pr else list(range(len(pos)))
                mat = mats[pr["material"]] if "material" in pr else ((0.6, 0.6, 0.6), None)
                for k in range(0, len(idx) - 2, 3):
                    three = [lab[j] for j in idx[k:k + 3]]
                    tris.append((tuple((pos[j], uv[j], col[j][:3], mat) for j in idx[k:k + 3]),
                                 max(three, key=three.count)))
        for c in n.get("children", []):
            walk(c, m)

    ident = [[1, 0, 0, 0], [0, 1, 0, 0], [0, 0, 1, 0], [0, 0, 0, 1]]
    for r in js["scenes"][js.get("scene", 0)]["nodes"]:
        walk(r, ident)
    if not tris:
        die(path + " has no triangles")
    return tris

def add(a, b): return tuple(x + y for x, y in zip(a, b))
def sub(a, b): return tuple(x - y for x, y in zip(a, b))
def mul(a, s): return tuple(x * s for x in a)
def dot(a, b): return sum(x * y for x, y in zip(a, b))
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def norm(a): return mul(a, 1.0 / (math.sqrt(dot(a, a)) or 1.0))
def mean(pts): return mul(tuple(map(sum, zip(*pts))), 1.0 / len(pts))
def bounds(pts): return [min(p[i] for p in pts) for i in range(3)], [max(p[i] for p in pts) for i in range(3)]
def centre(tri): return mean([c[0] for c in tri])

def split_small(tris, longest):
    """cut big triangles so the arms can be separated cleanly"""
    todo, done = list(tris), []
    while todo:
        t, label = todo.pop()
        L, e = max((math.dist(t[e][0], t[(e + 1) % 3][0]), e) for e in range(3))
        if L <= longest or len(todo) + len(done) > 30000:
            done.append((t, label))
            continue
        a, b, c = t[e], t[(e + 1) % 3], t[(e + 2) % 3]
        mid = lambda x, y: tuple((i + j) / 2 for i, j in zip(x, y))
        m = (mid(a[0], b[0]), mid(a[1], b[1]), mid(a[2], b[2]), a[3])
        todo += [((a, m, c), label), ((m, b, c), label)]
    return done

def find_arms(tris, opt, name):
    """no usable bones: the arms are where the model gets thin as you go out sideways (T or A pose)"""
    pts = []
    for t, _ in tris:
        p = [c[0] for c in t]
        pts += p + [mean(p)]
    lo, hi = bounds(pts)
    cx, half, h = (lo[0] + hi[0]) / 2, (hi[0] - lo[0]) / 2, hi[1] - lo[1]
    cut = opt.get("armcut")
    if cut is None:
        bins = [[] for _ in range(40)]
        for p in pts:
            bins[min(int(abs(p[0] - cx) / half * 40), 39)].append(p[1])
        tall = [max(b) - min(b) if b else 0.0 for b in bins]
        for i in range(3, 34):
            if all(v < 0.45 * max(tall) for v in tall[i:i + 4]):
                cut = i / 40.0
                break
    if cut is None:
        die(name + ": could not find the arms. They must stick out from the body (T-pose or A-pose), "
            "or add armcut=0.35 to its line in models/model.txt")
    return [(t, ARM_LABEL if abs(centre(t)[0] - cx) > cut * half and centre(t)[1] > lo[1] + 0.2 * h else l) for t, l in tris]

def load(path, name, opt):
    """cut one full model into its parts, in the game's directions and size"""
    turn, tilt = math.radians(opt.get("turn", 0)), math.radians(opt.get("tilt", 0))

    def rot(p):
        x, y, z = p
        y, z = y * math.cos(tilt) - z * math.sin(tilt), y * math.sin(tilt) + z * math.cos(tilt)
        x, z = x * math.cos(turn) + z * math.sin(turn), -x * math.sin(turn) + z * math.cos(turn)
        return (-x, y, z)                                   # the game's "right" is the model's -X

    tris = [(tuple((rot(c[0]),) + c[1:] for c in t), l) for t, l in triangles(path)]
    lo, hi = bounds([c[0] for t, _ in tris for c in t])
    tris = split_small(tris, max(hi[i] - lo[i] for i in range(3)) * 0.05)
    if sum(1 for _, l in tris if l in (ARM_LABEL, "hand")) < 8:
        tris = find_arms(tris, opt, name)
    else:
        print(name + ": using the model's bones")
    body = [c[0] for t, l in tris if l not in (ARM_LABEL, "hand") for c in t]
    lo, hi = bounds(body)
    s = 0.72 * opt.get("size", 1.0) / (hi[1] - lo[1])
    midx, midz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
    fit = lambda p: ((p[0] - midx) * s, (p[1] - lo[1]) * s - 0.38 + opt.get("lift", 0.0), (p[2] - midz) * s + 0.02)
    tris = [(tuple((fit(c[0]),) + c[1:] for c in t), l) for t, l in tris]
    lo, hi = bounds([fit(p) for p in body])
    if not any(l == HEAD_LABEL for _, l in tris):
        line = hi[1] - opt.get("head", 0.3) * (hi[1] - lo[1])
        tris = [(t, HEAD_LABEL if l == TORSO and centre(t)[1] > line else l) for t, l in tris]
    torso_y = [centre(t)[1] for t, l in tris if l == TORSO]
    waist = (min(torso_y) + max(torso_y)) / 2
    parts = {k: [] for k in PARTS}
    for t, l in tris:
        if l == HEAD_LABEL: parts["HEAD"].append(t)
        elif l == TORSO: parts["CHEST" if centre(t)[1] > waist else "BELLY"].append(t)

    arms = {}
    for side in (0, 1):
        arm = [(t, l) for t, l in tris if l in (ARM_LABEL, "hand") and (centre(t)[0] > 0) == bool(side)]
        if len(arm) < 4:
            die(name + ": only one arm was found; check the preview or set armcut= in models/model.txt")
        pts = [centre(t) for t, _ in arm]
        inner = sorted(pts, key=lambda p: math.dist(p, (0.0, p[1], 0.02)))[:max(3, len(pts) // 10)]
        root = mean(inner)
        far = sorted(pts, key=lambda p: -math.dist(p, root))[:max(3, len(pts) // 10)]
        axis = sub(mean(far), root)
        along = lambda p: dot(sub(p, root), axis) / (dot(axis, axis) or 1.0)
        rig_hand = any(l == "hand" for _, l in arm)
        groups = {"UP": [], "FORE": [], "HAND": []}
        for t, l in arm:
            a = along(centre(t))
            hand = l == "hand" if rig_hand else a > 0.8
            groups["HAND" if hand else ("UP" if a < 0.45 else "FORE")].append(t)
        if not all(groups.values()):
            die(name + ": could not split an arm into upper arm / forearm / hand")
        joint = [p for p in pts if abs(along(p) - 0.45) < 0.1]
        elbow = mean(joint) if joint else add(root, mul(axis, 0.45))
        handc = mean([centre(t) for t in groups["HAND"]])
        arms[side] = (root, elbow, handc)
        for k in groups:
            parts[k + str(side)] = groups[k]
    return parts, arms

def cluster(tris, limit):
    """too many triangles: merge nearby points until it fits"""
    if len(tris) <= limit:
        return tris
    pts = [c[0] for t in tris for c in t]
    lo, hi = bounds(pts)
    span = max(hi[i] - lo[i] for i in range(3)) or 1.0

    def at(res):
        key = lambda p: tuple(int((p[i] - lo[i]) / span * res) for i in range(3))
        acc = {}
        for p in pts:
            s = acc.setdefault(key(p), [0, 0, 0, 0])
            for i in range(3): s[i] += p[i]
            s[3] += 1
        out, seen = [], set()
        for t in tris:
            k = [key(c[0]) for c in t]
            if len(set(k)) < 3 or frozenset(k) in seen:
                continue
            seen.add(frozenset(k))
            out.append(tuple((tuple(acc[q][i] / acc[q][3] for i in range(3)),) + c[1:] for q, c in zip(k, t)))
        return out

    low, high, best = 2.0, 256.0, None
    for _ in range(16):
        mid = (low + high) / 2
        r = at(mid)
        if len(r) <= limit:
            if best is None or len(r) > len(best): best = r
            low = mid
        else:
            high = mid
    return best or at(2.0)

def colour(corner):
    _, uv, vc, (factor, img) = corner
    lin = [factor[i] * vc[i] for i in range(3)]
    if img is not None:
        w, h = img.size
        px = img.getpixel((int((uv[0] % 1.0) * (w - 1)), int((uv[1] % 1.0) * (h - 1))))
        lin = [lin[i] * to_lin(px[i] / 255.0) for i in range(3)]
    return [to_srgb(v) for v in lin]

def options(folder):
    out = {}
    path = os.path.join(folder, "model.txt")
    if os.path.exists(path):
        for line in open(path, encoding="utf-8"):
            words = line.split("#")[0].split()
            if words:
                out[words[0].lower()] = {k: float(v) for k, v in (w.split("=") for w in words[1:])}
    return out

def face_spots(verts, opt):
    """where the talking eyes and mouth sit: on the front surface of the finished head"""
    tris = [[v[:3] for v in verts[i:i + 3]] for i in range(0, len(verts), 3)]
    size = lambda i: sorted(abs(v[i]) for v in verts)[int(len(verts) * 0.9)]     # ignores ears, horns, hair tips
    w, h = size(0), size(1)

    def front(x, y):
        best = None
        for a, b, c in tris:
            d = (b[1] - c[1]) * (a[0] - c[0]) + (c[0] - b[0]) * (a[1] - c[1])
            if abs(d) < 1e-12: continue
            u = ((b[1] - c[1]) * (x - c[0]) + (c[0] - b[0]) * (y - c[1])) / d
            t = ((c[1] - a[1]) * (x - c[0]) + (a[0] - c[0]) * (y - c[1])) / d
            if u >= 0 and t >= 0 and u + t <= 1:
                z = u * a[2] + t * b[2] + (1 - u - t) * c[2]
                best = z if best is None else max(best, z)
        return best

    def spot(x, y):
        zs = [front(x + dx * w, y + dy * h) for dx in (-0.12, 0, 0.12) for dy in (-0.1, 0, 0.1)]
        zs = [z for z in zs if z is not None]
        return (x, y, (max(zs) if zs else max(v[2] for v in verts)) + 0.004)

    ex, ey, my = opt.get("eyex", 0.36) * w, opt.get("eyey", 0.12) * h, opt.get("mouthy", -0.42) * h
    return [spot(-ex, ey), spot(ex, ey), spot(0.0, my)], (w, h)

def finish(parts, arms):
    """shrink each part to its triangle budget and put it around its own centre"""
    out, centres, nfur = {}, {}, {}
    # the fur is the colour that covers most of the model; it gets stored as grey so the game can recolour it
    lum = lambda c: 0.30 * c[0] + 0.59 * c[1] + 0.11 * c[2]
    avg = lambda t: mean([colour(c) for c in t])
    buckets = {}
    for name in PARTS:
        for t in parts[name]:
            g = [c[0] for c in t]
            n = cross(sub(g[1], g[0]), sub(g[2], g[0]))
            area = math.sqrt(dot(n, n))
            c = avg(t)
            b = buckets.setdefault(tuple(int(v * 7.99) for v in c), [0.0, (0.0, 0.0, 0.0)])
            b[0] += area
            b[1] = add(b[1], mul(c, area))
    area, total = max(buckets.values(), key=lambda b: b[0])
    base = mul(total, 1.0 / (area or 1.0))
    chroma = lambda c: mul(c, 1.0 / (sum(c) or 1.0))

    def is_fur(c):
        if math.dist(c, base) < 0.16: return True
        return (lum(c) > 0.08 and 0.5 < lum(c) / max(lum(base), 0.05) < 1.7
                and math.dist(chroma(c), chroma(base)) < 0.06)
    light = norm((0.35, 0.85, 0.40))
    for name, limit in zip(PARTS, LIMIT):
        if not parts[name]:
            die("could not find the " + name.lower() + "; check the preview, or set head= in models/model.txt")
        tris = cluster(parts[name], limit)
        lo, hi = bounds([c[0] for t in parts[name] for c in t])
        c0 = tuple((lo[i] + hi[i]) / 2 for i in range(3))
        place = lambda p, c0=c0: sub(p, c0)
        if name[:-1] in ("UP", "FORE", "HAND"):
            root, elbow, handc = arms[int(name[-1])]
            a, b = (root, elbow) if name[:-1] == "UP" else (elbow, handc)
            seg = sub(b, a)
            length = math.sqrt(dot(seg, seg)) or 1.0
            z = norm(seg)
            ref = (0.0, 0.0, 1.0) if abs(z[1]) > 0.9 else (0.0, 1.0, 0.0)
            y = norm(sub(ref, mul(z, dot(ref, z))))
            x = cross(y, z)
            origin, k = (handc, 1.0) if name[:-1] == "HAND" else (a, length)
            place = lambda p, x=x, y=y, z=z, o=origin, k=k: (dot(sub(p, o), x), dot(sub(p, o), y), dot(sub(p, o), z) / k)
            c0 = handc
        verts, rest = [], []
        for t in tris:
            g = [c[0] for c in t]
            # (mirroring the model flipped the face direction, so the normal is flipped back)
            n = mul(norm(cross(sub(g[1], g[0]), sub(g[2], g[0]))), -1.0)
            shade = 0.80 + 0.20 * max(0.0, dot(n, light))
            if is_fur(avg(t)):
                for c in t:
                    grey = min(1.0, 0.9 * shade * lum(colour(c)) / max(lum(base), 0.05))
                    col = tuple(min(1.0, v * shade) for v in colour(c))
                    verts.append((place(c[0]) + col, place(c[0]) + (grey, grey, grey)))
            else:
                for c in t:
                    rest.append(place(c[0]) + tuple(min(1.0, v * shade) for v in colour(c)))
        nfur[name] = len(verts)
        # original fur colours first, then everything else, then the grey copy of the fur
        out[name], centres[name] = [v[0] for v in verts] + rest + [v[1] for v in verts], c0
    return out, centres, nfur

def preview(parts, path):
    from PIL import Image, ImageDraw
    cols = [(230, 80, 80), (80, 160, 230), (60, 90, 200), (90, 200, 90), (240, 200, 60), (200, 90, 200),
            (60, 140, 60), (200, 140, 40), (130, 60, 160)]
    faces = [(sum(c[0][2] for c in t), t, cols[i]) for i, n in enumerate(PARTS) for t in parts[n]]
    lo, hi = bounds([c[0] for _, t, _ in faces for c in t])
    k = 560 / max(hi[0] - lo[0], hi[1] - lo[1])
    im = Image.new("RGB", (600, 600), (25, 25, 25))
    d = ImageDraw.Draw(im)
    for _, t, col in sorted(faces, key=lambda f: f[0]):
        # front view: the model's own right hand is on the left of the picture
        d.polygon([(300 - (c[0][0] - (lo[0] + hi[0]) / 2) * k, 300 - (c[0][1] - (lo[1] + hi[1]) / 2) * k) for c in t], fill=col)
    im.save(path)

def main():
    root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
    folder = os.path.join(root, "models")
    opt = options(folder) if os.path.isdir(folder) else {}
    have = [n for n in ("player", "monster1", "monster2") if os.path.exists(os.path.join(folder, n + ".glb"))]
    if "player" not in have:
        if have or (os.path.isdir(folder) and any(f.lower().endswith(".glb") for f in os.listdir(folder))):
            die("name your files exactly models/player.glb, models/monster1.glb and models/monster2.glb")
        print("no models yet - the game keeps the normal gorilla")
    built = {}
    for n in have:
        parts, arms = load(os.path.join(folder, n + ".glb"), n, opt.get(n, {}))
        preview(parts, os.path.join(root, "models_preview_%s.png" % n))
        built[n] = finish(parts, arms) + (arms,)
    out = ["/* made by tools/model2h.py - do not edit */", "#define MDL_ON %d" % bool(built)]
    if built:
        chars = [built["player"], built.get("monster1", built["player"]), built.get("monster2", built["player"])]
        verts, first, count, furn = [], [], [], []
        for parts, _, nfur, _ in chars:
            first.append([]); count.append([]); furn.append([])
            for p in PARTS:
                n = len(parts[p]) - nfur[p]             # without the grey copy
                first[-1].append(len(verts)); count[-1].append(n); furn[-1].append(nfur[p]); verts += parts[p]
            print(", ".join("%s %d" % (p.lower(), count[-1][i] // 3) for i, p in enumerate(PARTS)))
        row = lambda v: "{" + ",".join("%.4ff" % x for x in v) + "}"
        grid = lambda g: "{" + ",".join("{" + ",".join(map(str, r)) + "}" for r in g) + "}"
        out.append("#define MDL_VERTS %d" % len(verts))
        out.append("#define MDL_HAS1 %d" % ("monster1" in built))
        out.append("#define MDL_HAS2 %d" % ("monster2" in built))
        out.append("static const int k_mdlFirst[3][9] = %s;" % grid(first))
        out.append("static const int k_mdlCount[3][9] = %s;" % grid(count))
        out.append("static const int k_mdlFur[3][9] = %s;" % grid(furn))
        out.append("static const float k_mdlC[3][9][3] = {%s};" % ",".join("{" + ",".join(row(c[p]) for p in PARTS) + "}" for _, c, _, _ in chars))
        out.append("static const float k_mdlSh[3][2][3] = {%s};" % ",".join("{%s,%s}" % (row(a[0][0]), row(a[1][0])) for _, _, _, a in chars))
        # upper arm and forearm length of each model, so the game does not stretch them
        out.append("static const float k_mdlArm[3][2][2] = {%s};" % ",".join(
            "{%s,%s}" % tuple(row((math.dist(a[i][0], a[i][1]), math.dist(a[i][1], a[i][2]))) for i in (0, 1)) for _, _, _, a in chars))
        heads = [max(abs(v[1]) for v in parts["HEAD"]) for parts, _, _, _ in chars]
        out.append("static const float k_mdlHeadH[3] = %s;" % row(heads))
        # how high and how far forward the chest reaches (used to keep your own body out of the camera)
        out.append("static const float k_mdlTop[3] = %s;" % row([c["CHEST"][1] + max(v[1] for v in p["CHEST"]) for p, c, _, _ in chars]))
        out.append("static const float k_mdlFront[3] = %s;" % row([c["CHEST"][2] + max(v[2] for v in p["CHEST"]) for p, c, _, _ in chars]))
        names = ["player"] + [n if n in built else "player" for n in ("monster1", "monster2")]
        faces = [face_spots(c[0]["HEAD"], opt.get(n, {})) for n, c in zip(names, chars)]
        out.append("static const float k_mdlFace[3][3][3] = {%s};" % ",".join("{" + ",".join(row(p) for p in f[0]) + "}" for f in faces))
        out.append("static const float k_mdlFaceSize[3][2] = {%s};" % ",".join(row(f[1]) for f in faces))
        out.append("static const Vertex k_mdlVerts[] = {")
        out += ["{%.4ff,%.4ff,%.4ff,0.0f,0.0f,%.3ff,%.3ff,%.3ff,1.0f}," % v for v in verts]
        out.append("};")
    target = os.path.join(root, "source", "models_gen.h")
    os.makedirs(os.path.dirname(target), exist_ok=True)
    open(target, "w").write("\n".join(out) + "\n")
    print("wrote", target)

if __name__ == "__main__":
    main()
