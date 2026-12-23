#!/usr/bin/env python3
"""Turns your FULL models into source/models_gen.h.  GitHub runs this before every build.

   models/player.glb    every gorilla in the game
   models/monster1.glb  the normal monster (without it, the player model is used)
   models/monster2.glb  the void gorilla (without it, the player model is used)

The script cuts each model into head, chest, belly, upper arms, forearms and hands by itself.
Open models_preview_*.png (download "model-preview" on the Actions page) to see where it cut.
models/model.txt, optional, one line per model:   player turn=180 size=1.1 armcut=0.35 head=0.3
While you talk, the model's own eyes grow and its own mouth stretches open.  If the preview shows the circles in the
wrong place, move them (fractions of half the head):   player eyex=0.36 eyey=0.12 mouthy=-0.42 eyesize=0.2 mouthsize=0.34
The models can be made bigger or smaller with size=1.1
"""
import base64, heapq, io, json, math, os, struct, sys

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
# triangle budgets: 0 = close up, 1 = further away            HEAD  TORSO  UP  FORE HAND
BUDGET = [{"HEAD": 1300, "TORSO": 900, "UP": 120, "FORE": 140, "HAND": 220},
          {"HEAD": 450, "TORSO": 320, "UP": 40, "FORE": 50, "HAND": 80}]
LEVELS = 6                  # talking face steps (0 = quiet ... 5 = yelling)
SCALE = 0.90                # body height in metres (it was 0.72)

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
        mats.append((p.get("baseColorFactor", [1, 1, 1, 1])[:3], img, m.get("name", "").lower()))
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
                mat = mats[pr["material"]] if "material" in pr else ((0.6, 0.6, 0.6), None, "")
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
    """cut big triangles so the colours and the arms come out cleanly (every edge longer than the limit, so no cracks)"""
    while True:
        todo, done = list(tris), []
        while todo and len(done) + len(todo) <= 60000:
            t, label = todo.pop()
            L, e = max((math.dist(t[e][0], t[(e + 1) % 3][0]), e) for e in range(3))
            if L <= longest:
                done.append((t, label))
                continue
            a, b, c = t[e], t[(e + 1) % 3], t[(e + 2) % 3]
            mid = lambda x, y: tuple((i + j) / 2 for i, j in zip(x, y))
            m = (mid(a[0], b[0]), mid(a[1], b[1]), mid(a[2], b[2]), a[3])
            todo += [((a, m, c), label), ((m, b, c), label)]
        if not todo:
            return done
        longest *= 1.25

def find_arms(tris, opt, name):
    """follow each arm from its tip toward the body; it ends where the cross-section suddenly gets much wider (the armpit)"""
    lo, hi = bounds([c[0] for t, _ in tris for c in t])
    h, cx, cy = hi[1] - lo[1], (lo[0] + hi[0]) / 2, (lo[1] + hi[1]) / 2
    ids, pos, faces = {}, [], []
    for t, _ in tris:
        f = []
        for c in t:
            key = tuple(round(v / (h * 0.002)) for v in c[0])
            if key not in ids:
                ids[key] = len(pos)
                pos.append(c[0])
            f.append(ids[key])
        faces.append(f)
    if "armcut" in opt:                                             # set by hand in model.txt
        cut = opt["armcut"] * (hi[0] - lo[0]) / 2
        out, along = [], {}
        for (t, l) in tris:
            x = centre(t)[0] - cx
            if abs(x) > cut and centre(t)[1] > lo[1] + 0.2 * h:
                half = (hi[0] - lo[0]) / 2
                u = (half - abs(x)) / max(half - cut, 1e-6)
                out.append((t, "hand" if u < 0.25 else ("fore" if u < 0.6 else "up")))
            else:
                out.append((t, l if l == HEAD_LABEL else TORSO))
        return out
    adj = [dict() for _ in pos]
    group = list(range(len(pos)))
    def find(i):
        while group[i] != i:
            group[i] = group[group[i]]
            i = group[i]
        return i
    def link(i, j):
        adj[i][j] = adj[j][i] = math.dist(pos[i], pos[j])
    for f in faces:
        for k in range(3):
            if f[k] != f[(k + 1) % 3]:
                link(f[k], f[(k + 1) % 3])
                group[find(f[k])] = find(f[(k + 1) % 3])
    r = h * 0.045                                                   # join loose pieces that sit close together
    cell, grid = lambda p: tuple(int(math.floor(v / r)) for v in p), {}
    for i, p in enumerate(pos):
        grid.setdefault(cell(p), []).append(i)
    comp = [find(i) for i in range(len(pos))]
    for i, p in enumerate(pos):
        k = cell(p)
        near = {}
        for dx in (-1, 0, 1):
            for dy in (-1, 0, 1):
                for dz in (-1, 0, 1):
                    for j in grid.get((k[0] + dx, k[1] + dy, k[2] + dz), []):
                        if comp[j] != comp[i]:
                            d = math.dist(p, pos[j])
                            if d < r and (comp[j] not in near or d < near[comp[j]][0]):
                                near[comp[j]] = (d, j)
        for _, j in near.values():
            link(i, j)
    arm_of, which, wrist = {}, {}, {}
    for side in (0, 1):
        sign = 1 if side else -1
        ok = [i for i, p in enumerate(pos) if (p[0] - cx) * sign > 0 and p[1] < hi[1] - 0.12 * h]
        if not ok:
            die(name + ": could not find the arms")
        tip = max(ok, key=lambda i: (pos[i][0] - cx) * sign - 0.3 * (pos[i][1] - cy))
        dist, heap = {tip: 0.0}, [(0.0, tip)]
        while heap:
            d, i = heapq.heappop(heap)
            if d > dist[i] or d > 1.3 * h:
                continue
            for j, w in adj[i].items():
                if d + w < dist.get(j, 1e18):
                    dist[j] = d + w
                    heapq.heappush(heap, (d + w, j))
        step = h * 0.035
        rings = {}
        for i, d in dist.items():
            rings.setdefault(int(d / step), []).append(pos[i])
        def width(k):
            pts = rings.get(k)
            if not pts:
                return None
            c = mean(pts)
            v = sorted(math.dist(p, c) for p in pts)
            return v[int(len(v) * 0.8)]
        narrow, cut = None, None
        for k in range(int(0.14 * h / step), int(1.1 * h / step)):
            w, w2 = width(k), width(k + 1)
            if w is None:
                break
            narrow = w if narrow is None else min(narrow, w)
            wide = max(1.6 * narrow, narrow + 0.055 * h)
            if w > wide and (w2 is None or w2 > wide) and k * step > 0.22 * h:
                cut = k * step
                break
        if cut is None:
            cut = 0.45 * h
            print(name + ": not sure where the %s arm ends - check the preview (armcut=0.35 in model.txt sets it by hand)" % ("left" if side else "right"))
        ws = [(width(k), (k + 0.5) * step) for k in range(int(0.14 * h / step), int(0.6 * cut / step) + 1) if width(k) is not None]
        wrist[side] = min(max(min(ws)[1] / cut, 0.22), 0.45) if ws else 0.3
        for i, d in dist.items():
            if d < cut and (i not in arm_of or d / cut < arm_of[i]):
                arm_of[i] = d / cut
                which[i] = side
    out = []
    for (t, l), f in zip(tris, faces):
        u = [arm_of[i] for i in f if i in arm_of]
        if len(u) >= 2:
            u = sum(u) / len(u)
            w = wrist[next(which[i] for i in f if i in which)]
            out.append((t, "hand" if u < w else ("fore" if u < (1.0 + w) / 2 else "up")))
        else:
            out.append((t, l if l == HEAD_LABEL else TORSO))
    return out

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
    tris = split_small(tris, max(hi[i] - lo[i] for i in range(3)) * 0.035)
    # use the model's bones only if BOTH arms really got a sensible share of the model from them
    cx = (lo[0] + hi[0]) / 2
    share = [sum(1 for t, l in tris if l in (ARM_LABEL, "hand") and (centre(t)[0] > cx) == bool(s)) / len(tris) for s in (0, 1)]
    if min(share) > 0.06 and "armcut" not in opt:
        print(name + ": using the model's bones")
    else:
        tris = find_arms([(t, l if l == HEAD_LABEL else TORSO) for t, l in tris], opt, name)
    body = [c[0] for t, l in tris if l in (TORSO, HEAD_LABEL) for c in t]
    lo, hi = bounds(body)
    s = SCALE * opt.get("size", 1.0) / (hi[1] - lo[1])
    midx, midz = (lo[0] + hi[0]) / 2, (lo[2] + hi[2]) / 2
    fit = lambda p: ((p[0] - midx) * s, (p[1] - lo[1]) * s - 0.38 + opt.get("lift", 0.0), (p[2] - midz) * s + 0.02)
    tris = [(tuple((fit(c[0]),) + c[1:] for c in t), l) for t, l in tris]
    lo, hi = bounds([fit(p) for p in body])
    if not any(l == HEAD_LABEL for _, l in tris):
        line = hi[1] - opt.get("head", 0.38) * (hi[1] - lo[1])
        if "head" not in opt:
            H, slices = hi[1] - lo[1], {}
            for t, l in tris:
                if l == TORSO:
                    for c in t:
                        slices.setdefault(int((c[0][1] - lo[1]) / H * 40), []).append(abs(c[0][0]))
            wid = {k: max(v) for k, v in slices.items()}
            neck = [(wid[k], k) for k in wid if 20 <= k <= 32]
            if neck:
                nw, nk = min(neck)
                if nw < 0.9 * max([wid[k] for k in wid if k > nk] or [0]):
                    line = lo[1] + (nk + 0.5) / 40 * H
        tris = [(t, HEAD_LABEL if l == TORSO and centre(t)[1] > line else l) for t, l in tris]
    parts = {"HEAD": [t for t, l in tris if l == HEAD_LABEL], "TORSO": [t for t, l in tris if l == TORSO]}

    arms = {}
    for side in (0, 1):
        arm = [(t, l) for t, l in tris if l not in (HEAD_LABEL, TORSO) and (centre(t)[0] > 0) == bool(side)]
        if len(arm) < 12:
            die(name + ": only one arm was found; check the preview or set armcut= in models/model.txt")
        pts = [centre(t) for t, _ in arm]
        hands = [centre(t) for t, l in arm if l == "hand"]
        bone = any(l == ARM_LABEL for _, l in arm)
        inner = sorted(pts, key=lambda p: math.dist(p, (0.0, p[1], 0.02)))[:max(3, len(pts) // 10)]
        ups = [centre(t) for t, l in arm if l == "up"]
        root = mean(sorted(ups or pts, key=lambda p: -math.dist(p, mean(hands or pts)))[:max(3, len(pts) // 10)]) if not bone else mean(inner)
        handc = mean(hands) if hands else mean(sorted(pts, key=lambda p: -math.dist(p, root))[:max(3, len(pts) // 8)])
        axis = sub(handc, root)
        along = lambda p: dot(sub(p, root), axis) / (dot(axis, axis) or 1.0)
        groups = {"UP": [], "FORE": [], "HAND": []}
        for t, l in arm:
            if l == ARM_LABEL:
                a = along(centre(t))
                l = "hand" if a > 0.85 else ("up" if a < 0.48 else "fore")
            groups[l.upper()].append(t)
        if not all(groups.values()):
            die(name + ": could not split an arm into upper arm / forearm / hand")
        joint = [centre(t) for t in groups["UP"] + groups["FORE"] if abs(along(centre(t)) - 0.5) < 0.1]
        elbow = mean(joint) if joint else add(root, mul(axis, 0.5))
        arms[side] = (root, elbow, mean([centre(t) for t in groups["HAND"]]))
        for k in groups:
            parts[k + str(side)] = groups[k]
    return parts, arms

def decimate(tris, target):
    """fewer triangles by collapsing the least visible edges (quadric error).  tris = [[(position, colour), ...3]].
    Open borders (where two body parts meet) and colour edges (eyes, mouth) are kept."""
    if len(tris) <= target:
        return tris
    lo, hi = bounds([c[0] for t in tris for c in t])
    span = max(hi[i] - lo[i] for i in range(3)) or 1.0
    ids, P, C, N, F = {}, [], [], [], []
    for t in tris:
        f = []
        for p, col in t:
            key = tuple(round(v / span * 2000) for v in p)
            i = ids.get(key)
            if i is None:
                i = ids[key] = len(P)
                P.append(p); C.append(col); N.append(1)
            else:
                N[i] += 1
                C[i] = tuple(a + (b - a) / N[i] for a, b in zip(C[i], col))
            f.append(i)
        if len(set(f)) == 3:
            F.append(f)
    Q = [[0.0] * 10 for _ in P]
    faces_of = [set() for _ in P]
    def plane(v, n, p, w):
        a, b, c = n
        d = -dot(n, p)
        for k, x in enumerate((a * a, a * b, a * c, a * d, b * b, b * c, b * d, c * c, c * d, d * d)):
            Q[v][k] += x * w
    edges = {}
    for fi, f in enumerate(F):
        a, b, c = (P[i] for i in f)
        n = cross(sub(b, a), sub(c, a))
        area = math.sqrt(dot(n, n))
        n = norm(n)
        for i in f:
            faces_of[i].add(fi)
            plane(i, n, a, area)
        for k in range(3):
            edges.setdefault(tuple(sorted((f[k], f[(k + 1) % 3]))), []).append(n)
    for (i, j), ns in edges.items():
        if len(ns) == 1:
            d = sub(P[j], P[i])
            m = norm(cross(d, ns[0]))
            for v in (i, j):
                plane(v, m, P[i], dot(d, d) * 8.0)
    ver, alive = [0] * len(P), [True] * len(F)
    def err(q, p):
        x, y, z = p
        return (q[0] * x * x + 2 * q[1] * x * y + 2 * q[2] * x * z + 2 * q[3] * x + q[4] * y * y + 2 * q[5] * y * z
                + 2 * q[6] * y + q[7] * z * z + 2 * q[8] * z + q[9])
    heap = []
    def push(i, j):
        q = [a + b for a, b in zip(Q[i], Q[j])]
        best = min((err(q, p), k) for k, p in ((0.0, P[i]), (1.0, P[j]), (0.5, mul(add(P[i], P[j]), 0.5))))
        L = sub(P[i], P[j])
        dc = sum((a - b) ** 2 for a, b in zip(C[i], C[j]))
        cost = best[0] + dot(L, L) ** 2 * 0.02 + dc * dot(L, L) * span * span * 0.15
        heapq.heappush(heap, (cost, i, j, ver[i], ver[j], best[1]))
    for i, j in edges:
        push(i, j)
    count = len(F)
    while heap and count > target:
        _, i, j, vi, vj, w = heapq.heappop(heap)
        if ver[i] != vi or ver[j] != vj:
            continue
        new = add(mul(P[i], 1.0 - w), mul(P[j], w))
        flip = False
        for v in (i, j):
            for fi in faces_of[v]:
                f = F[fi]
                if i in f and j in f:
                    continue
                old = [P[k] for k in f]
                mod = [new if k == v else P[k] for k in f]
                n0 = cross(sub(old[1], old[0]), sub(old[2], old[0]))
                n1 = cross(sub(mod[1], mod[0]), sub(mod[2], mod[0]))
                if dot(norm(n0), norm(n1)) < 0.25:
                    flip = True
                    break
            if flip:
                break
        if flip:
            continue
        C[i] = tuple(a * (1.0 - w) + b * w for a, b in zip(C[i], C[j]))
        P[i] = new
        Q[i] = [a + b for a, b in zip(Q[i], Q[j])]
        for fi in list(faces_of[j]):
            f = F[fi]
            if i in f:
                alive[fi] = False
                count -= 1
                for k in f:
                    faces_of[k].discard(fi)
            else:
                f[f.index(j)] = i
                faces_of[i].add(fi)
        faces_of[j] = set()
        ver[i] += 1
        ver[j] += 1
        for n in {k for fi in faces_of[i] for k in F[fi]} - {i}:
            push(i, n)
    return [[(P[i], C[i]) for i in f] for f, ok in zip(F, alive) if ok]

def face_spots(head, opt):
    """where the eyes and mouth are.  head = finished triangles of the head, around its own centre.
    Materials with "eye" / "mouth" in their name win; otherwise fixed places, adjustable in model.txt."""
    verts = [c[0] for t in head for c in t]
    size = lambda i: sorted(abs(v[i]) for v in verts)[int(len(verts) * 0.9)]
    w, h = size(0), size(1)
    named = lambda word: [c[0] for t in head for c in t if word in c[3][2]]

    def front(x, y):
        near = [v[2] for v in verts if abs(v[0] - x) < 0.14 * w and abs(v[1] - y) < 0.14 * h]
        return max(near) if near else max(v[2] for v in verts)

    ex, ey, my = opt.get("eyex", 0.36) * w, opt.get("eyey", 0.12) * h, opt.get("mouthy", -0.42) * h
    spots = [(-ex, ey), (ex, ey), (0.0, my)]
    eyes, mouth = named("eye"), named("mouth")
    if eyes and not any(k in opt for k in ("eyex", "eyey")):
        for i, side in enumerate((-1, 1)):
            pts = [p for p in eyes if p[0] * side > 0]
            if pts:
                m = mean(pts)
                spots[i] = (m[0], m[1])
    if mouth and "mouthy" not in opt:
        spots[2] = (0.0, mean(mouth)[1])
    return [(x, y, front(x, y)) for x, y in spots], w, h

def smooth(a, b, x):
    t = min(max((x - a) / (b - a), 0.0), 1.0)
    return t * t * (3 - 2 * t)

def talk_shape(p, col, t, face, opt):
    """the model's OWN head at loudness t: eyes grow, mouth stretches open"""
    spots, w, h = face
    x, y, z = p
    R = opt.get("eyesize", 0.2) * w
    for ex, ey, ez in spots[:2]:
        d = math.hypot(p[0] - ex, p[1] - ey)
        if d < 2.0 * R and p[2] > ez - 0.45 * w:
            f = 1.0 - smooth(R, 2.0 * R, d)
            g = 1.0 + 0.6 * t * f
            x, y, z = ex + (x - ex) * g, ey + (y - ey) * g, z + 0.18 * R * t * f
    mx, my, mz = spots[2]
    mw, mh = opt.get("mouthsize", 0.34) * w, 0.11 * h
    fx = 1.0 - smooth(0.8 * mw, 1.5 * mw, abs(p[0] - mx))
    dy = p[1] - my
    if fx > 0 and -4.0 * mh < dy < 2.5 * mh and p[2] > mz - 0.45 * w:
        stretch = 2.6 * t * fx
        if abs(dy) < mh:
            move = dy * stretch
        elif dy < 0:
            move = -mh * stretch * (1.0 - smooth(mh, 4.0 * mh, -dy))
        else:
            move = mh * stretch * (1.0 - smooth(mh, 2.5 * mh, dy))
        y += move - 0.6 * mh * t * fx                        # the jaw drops
        inside = (1.0 - smooth(0.55, 1.0, math.hypot((p[0] - mx) / mw, dy / (mh * 1.1)))) * min(1.0, t * 1.6)
        col = tuple(c * (1 - inside) + d_ * inside for c, d_ in zip(col, (0.22, 0.02, 0.03)))
    return (x, y, z), col

def colour(corner):
    _, uv, vc, (factor, img, _name) = corner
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

def finish(parts, arms, opt):
    """bake the colours, simplify each part for two distances, make the talking heads"""
    lum = lambda c: 0.30 * c[0] + 0.59 * c[1] + 0.11 * c[2]
    baked, buckets = {}, {}
    for name, tris in parts.items():
        if not tris:
            die("could not find the " + name.lower() + "; check the preview, or set head= in models/model.txt")
        baked[name] = []
        for t in tris:
            cs = [tuple(colour(c)) for c in t]
            baked[name].append([(c[0], k) for c, k in zip(t, cs)])
            g = [c[0] for c in t]
            n = cross(sub(g[1], g[0]), sub(g[2], g[0]))
            area = math.sqrt(dot(n, n))
            c = mean(cs)
            b = buckets.setdefault(tuple(int(v * 7.99) for v in c), [0.0, (0.0, 0.0, 0.0)])
            b[0] += area
            b[1] = add(b[1], mul(c, area))
    area, total = max(buckets.values(), key=lambda b: b[0])
    base = mul(total, 1.0 / (area or 1.0))           # the fur = the colour that covers most of the model
    chroma = lambda c: mul(c, 1.0 / (sum(c) or 1.0))

    def is_fur(c):
        if math.dist(c, base) < 0.16: return True
        return (lum(c) > 0.08 and 0.5 < lum(c) / max(lum(base), 0.05) < 1.7
                and math.dist(chroma(c), chroma(base)) < 0.06)
    light = norm((0.35, 0.85, 0.40))

    torso_y = [centre(t)[1] for t in parts["TORSO"]]
    waist = (min(torso_y) + max(torso_y)) / 2
    mid = lambda pts: tuple((a + b) / 2 for a, b in zip(*bounds(pts)))
    centres = {"HEAD": mid([c[0] for t in parts["HEAD"] for c in t])}
    for name, keep in (("CHEST", lambda y: y > waist), ("BELLY", lambda y: y <= waist)):
        pts = [c[0] for t in parts["TORSO"] if keep(centre(t)[1]) for c in t]
        centres[name] = mid(pts)
    places = {n: (lambda p, c=centres[n]: sub(p, c)) for n in centres}
    for side in (0, 1):
        root, elbow, handc = arms[side]
        for part in ("UP", "FORE", "HAND"):
            a, b = (root, elbow) if part == "UP" else (elbow, handc)
            seg = sub(b, a)
            length = math.sqrt(dot(seg, seg)) or 1.0
            z = norm(seg)
            ref = (0.0, 0.0, 1.0) if abs(z[1]) > 0.9 else (0.0, 1.0, 0.0)
            y = norm(sub(ref, mul(z, dot(ref, z))))
            x = cross(y, z)
            o, k = (handc, 1.0) if part == "HAND" else (a, length)
            places[part + str(side)] = lambda p, x=x, y=y, z=z, o=o, k=k: (dot(sub(p, o), x), dot(sub(p, o), y), dot(sub(p, o), z) / k)
            centres[part + str(side)] = handc

    head0 = [tuple((sub(c[0], centres["HEAD"]), c[1], c[2], c[3]) for c in t) for t in parts["HEAD"]]
    face = face_spots(head0, opt)

    def normals(tris):
        out = {}
        for t in tris:
            g = [c[0] for c in t]
            n = cross(sub(g[1], g[0]), sub(g[2], g[0]))
            for p in g:
                k = tuple(round(v, 5) for v in p)
                out[k] = add(out.get(k, (0.0, 0.0, 0.0)), n)
        # (mirroring the model flipped the face direction, so the normals are flipped back)
        return {k: mul(norm(v), -1.0) for k, v in out.items()}

    def verts_of(tris, place, shape=None, smooth_n=None):
        fur, grey, rest = [], [], []
        smooth_n = smooth_n or normals(tris)
        for t in tris:
            furry = is_fur(mean([c[1] for c in t]))
            for p, col in t:
                q = place(p)
                if shape:
                    q, col = shape(q, col)
                shade = 0.72 + 0.28 * max(0.0, dot(smooth_n[tuple(round(v, 5) for v in p)], light))
                lit = tuple(min(1.0, v * shade) for v in col)
                if furry:
                    v = min(1.0, 0.9 * shade * lum(col) / max(lum(base), 0.05))
                    fur.append(q + lit)
                    grey.append(q + (v, v, v))
                else:
                    rest.append(q + lit)
        return fur + rest + grey, len(fur) + len(rest), len(fur)    # original fur, everything else, grey copy of the fur

    lods = []
    for budget in BUDGET:
        out = {}
        for name, tris in baked.items():
            if name == "TORSO":
                small = decimate(tris, budget["TORSO"])
                sn = normals(small)
                for part, keep in (("CHEST", lambda y: y > waist), ("BELLY", lambda y: y <= waist)):
                    out[part] = [verts_of([t for t in small if keep(mean([c[0] for c in t])[1])], places[part], smooth_n=sn)]
            elif name == "HEAD":
                # the face keeps more triangles than the back of the head, so it can move smoothly
                def near(t):
                    q = sub(mean([c[0] for c in t]), centres["HEAD"])
                    spots, w, h = face
                    return q[2] > min(s[2] for s in spots) - 0.45 * w and any(math.hypot(q[0] - s[0], q[1] - s[1]) < 0.45 * w for s in spots)
                front = [t for t in tris if near(t)]
                back = [t for t in tris if not near(t)]
                small = decimate(front, int(budget["HEAD"] * 0.62)) + decimate(back, int(budget["HEAD"] * 0.38))
                sn = normals(small)
                out["HEAD"] = [verts_of(small, places["HEAD"], lambda q, c, t=L / (LEVELS - 1): talk_shape(q, c, t, face, opt), sn)
                               for L in range(LEVELS)]
            else:
                out[name] = [verts_of(decimate(tris, budget[name[:-1]]), places[name])]
        lods.append(out)

    # round joints that fill the gaps at the shoulders and elbows when the arms bend
    joints = []
    for side in (0, 1):
        row = []
        for j, parts_j in enumerate((("UP",), ("UP", "FORE"))):
            at = arms[side][j]
            a, b = arms[side][j], arms[side][j + 1]
            axis = norm(sub(b, a))
            pts = [c for p in parts_j for t in baked[p + str(side)] for c in t]
            near = sorted(pts, key=lambda c: abs(dot(sub(c[0], at), axis)))[:max(6, len(pts) // 8)]
            rad = sorted(math.dist(c[0], add(at, mul(axis, dot(sub(c[0], at), axis)))) for c in near)[len(near) // 2]
            col = mean([c[1] for c in near])
            fur = 1.0 if is_fur(col) else 0.0
            row.append((rad * (0.85 if j == 0 else 0.95),) + tuple(min(1.0, v * 0.9) for v in col) + (fur,))
        joints.append(row)
    top = centres["CHEST"][1] + max(v[1] for v in lods[0]["CHEST"][0][0])
    front_z = centres["CHEST"][2] + max(v[2] for v in lods[0]["CHEST"][0][0])
    head_h = max(abs(v[1]) for v in lods[0]["HEAD"][0][0])
    return {"lods": lods, "c": centres, "arms": arms, "joints": joints, "top": top, "front": front_z,
            "headh": head_h, "face": face}

def preview(built, parts, path):
    """left: where the model was cut.  middle: how it looks.  right: talking loud.  Circles = eyes and mouth."""
    from PIL import Image, ImageDraw
    cols = {"HEAD": (230, 80, 80), "TORSO": (80, 160, 230), "UP0": (90, 200, 90), "FORE0": (240, 200, 60),
            "HAND0": (200, 90, 200), "UP1": (60, 140, 60), "FORE1": (200, 140, 40), "HAND1": (130, 60, 160)}
    lo, hi = bounds([c[0] for n in parts for t in parts[n] for c in t])
    k = 560 / max(hi[0] - lo[0], hi[1] - lo[1])
    im = Image.new("RGB", (1800, 600), (25, 25, 25))
    d = ImageDraw.Draw(im)
    xy = lambda p, panel: (300 + panel * 600 - (p[0] - (lo[0] + hi[0]) / 2) * k, 300 - (p[1] - (lo[1] + hi[1]) / 2) * k)
    for _, n, t in sorted(((sum(c[0][2] for c in t), n, t) for n in parts for t in parts[n]), key=lambda f: f[0]):
        d.polygon([xy(c[0], 0) for c in t], fill=cols[n])
    for panel, level in ((1, 0), (2, LEVELS - 1)):
        faces = []
        for n in ("CHEST", "BELLY", "HEAD"):
            v, count, _ = built["lods"][0][n][level if n == "HEAD" else 0]
            c = built["c"][n]
            faces += [[(add(x[:3], c), x[3:6]) for x in v[i:i + 3]] for i in range(0, count, 3)]
        for t in [t for n in parts if n[:-1] in ("UP", "FORE", "HAND") for t in parts[n]]:
            faces.append([(c[0], tuple(colour(c))) for c in t])
        for f in sorted(faces, key=lambda f: sum(c[0][2] for c in f)):
            d.polygon([xy(c[0], panel) for c in f], fill=tuple(int(255 * v) for v in mean([c[1] for c in f])))
    for s in built["face"][0]:
        x, y = xy(add(s, built["c"]["HEAD"]), 0)
        d.ellipse([x - 8, y - 8, x + 8, y + 8], outline=(255, 255, 255), width=3)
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
        built[n] = finish(parts, arms, opt.get(n, {}))
        preview(built[n], parts, os.path.join(root, "models_preview_%s.png" % n))
    out = ["/* made by tools/model2h.py - do not edit */", "#define MDL_ON %d" % bool(built)]
    if built:
        names = [n if n in built else "player" for n in ("player", "monster1", "monster2")]
        verts, done = [], {}
        first, count, furn = ([[[0] * 9 for _ in range(3)] for _ in BUDGET] for _ in range(3))
        for ch, n in enumerate(names):
            for l in range(len(BUDGET)):
                for i, p in enumerate(PARTS):
                    if (n, l, p) not in done:
                        entry = built[n]["lods"][l][p]
                        done[n, l, p] = (len(verts), entry[0][1], entry[0][2])
                        for v, _, _ in entry:                  # (the head has one copy per loudness step)
                            verts += v
                        print(n, "detail", l, p.lower(), entry[0][1] // 3)
                    first[l][ch][i], count[l][ch][i], furn[l][ch][i] = done[n, l, p]
        chars = [built[n] for n in names]
        row = lambda v: "{" + ",".join("%.4ff" % x for x in v) + "}"
        arr = lambda items: "{" + ",".join(items) + "}"
        ints = lambda g: arr(arr(arr(map(str, r)) for r in lod) for lod in g)
        out.append("#define MDL_VERTS %d" % len(verts))
        out.append("#define MDL_LEVELS %d" % LEVELS)
        out.append("#define MDL_HAS1 %d" % ("monster1" in built))
        out.append("#define MDL_HAS2 %d" % ("monster2" in built))
        out.append("static const int k_mdlFirst[2][3][9] = %s;" % ints(first))
        out.append("static const int k_mdlCount[2][3][9] = %s;" % ints(count))
        out.append("static const int k_mdlFur[2][3][9] = %s;" % ints(furn))
        out.append("static const float k_mdlC[3][9][3] = %s;" % arr(arr(row(c["c"][p]) for p in PARTS) for c in chars))
        out.append("static const float k_mdlSh[3][2][3] = %s;" % arr(arr(row(c["arms"][i][0]) for i in (0, 1)) for c in chars))
        out.append("static const float k_mdlArm[3][2][2] = %s;" % arr(arr(
            row((math.dist(c["arms"][i][0], c["arms"][i][1]), math.dist(c["arms"][i][1], c["arms"][i][2]))) for i in (0, 1)) for c in chars))
        out.append("static const float k_mdlJoint[3][2][2][5] = %s;" % arr(arr(arr(row(j) for j in s) for s in c["joints"]) for c in chars))
        out.append("static const float k_mdlHeadH[3] = %s;" % row([c["headh"] for c in chars]))
        out.append("static const float k_mdlTop[3] = %s;" % row([c["top"] for c in chars]))
        out.append("static const float k_mdlFront[3] = %s;" % row([c["front"] for c in chars]))
        out.append("static const Vertex k_mdlVerts[] = {")
        out += ["{%.4ff,%.4ff,%.4ff,0.0f,0.0f,%.3ff,%.3ff,%.3ff,1.0f}," % v for v in verts]
        out.append("};")
    target = os.path.join(root, "source", "models_gen.h")
    os.makedirs(os.path.dirname(target), exist_ok=True)
    open(target, "w").write("\n".join(out) + "\n")
    print("wrote", target)

if __name__ == "__main__":
    main()
