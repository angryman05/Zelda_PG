# gen_trees.py
# Genereaza copacii pentru padure (Python simplu, fara Blender si fara numpy):
#   python scripts\gen_trees.py
#
# Produce in Zelda_PG\models\trees (coordonate OpenGL, Y in sus, 1 unitate = 1 m,
# baza trunchiului in origine -> din C++ fiecare copac e doar o matrice model):
#   pine.obj     - brad: trunchi + 4 conuri suprapuse (opac), ~9 m
#   oak.obj      - foios: trunchi + ramuri + coroana, ~8 m
#   bigtree.obj  - arborele mare din sat (acelasi tip ca foiosul, mai mare), ~14 m
#   *.png        - texturi procedurale: scoarta, ace, frunze (leaves.png are canal alpha)
#
# Coroana foiosului: cateva "ciorchini" sferici; fiecare are un miez opac (sfera deformata)
# si in jurul lui multe dreptunghiuri mici ("cartonase") cu textura de frunze cu alpha.
# Pixelii transparenti se arunca in shader (discard), deci printre frunze se vede cerul,
# iar umbra are forma frunzelor (discard si in depthMap.frag).
# Normala fiecarui cartonas e directia de la centrul ciorchinelui spre el (nu normala
# dreptunghiului): coroana e luminata ca un volum rotund, din orice parte ai privi-o.

import math
import os
import random
import struct
import zlib

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Zelda_PG", "models", "trees")


# ------------------------------------------------------------------ vectori
def add(a, b): return (a[0] + b[0], a[1] + b[1], a[2] + b[2])
def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def mul(a, s): return (a[0] * s, a[1] * s, a[2] * s)
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]


def norm(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)


def rand_unit(rng):
    while True:
        p = (rng.uniform(-1, 1), rng.uniform(-1, 1), rng.uniform(-1, 1))
        if 0.01 < dot(p, p) <= 1.0:
            return norm(p)


# ------------------------------------------------------------------ mesh
class Mesh:
    """triunghiuri grupate pe obiecte; fiecare obiect are un singur material
    (Model3D face cate un gps::Mesh pentru fiecare obiect din OBJ)."""
    def __init__(self):
        self.groups = {}           # nume -> (material, lista de triunghiuri)

    def tri(self, group, mat, p, n, uv):
        """p, n, uv: cate 3 elemente. Ordinea e facuta CCW fata de normala medie."""
        fn = cross(sub(p[1], p[0]), sub(p[2], p[0]))
        if dot(fn, add(add(n[0], n[1]), n[2])) < 0:
            p, n, uv = (p[0], p[2], p[1]), (n[0], n[2], n[1]), (uv[0], uv[2], uv[1])
        self.groups.setdefault(group, (mat, []))[1].append((p, n, uv))

    def quad(self, group, mat, p, n, uv):
        self.tri(group, mat, (p[0], p[1], p[2]), (n[0], n[1], n[2]), (uv[0], uv[1], uv[2]))
        self.tri(group, mat, (p[0], p[2], p[3]), (n[0], n[2], n[3]), (uv[0], uv[2], uv[3]))

    def write(self, path, mtl_name):
        lines = [f"# generat de scripts/gen_trees.py", f"mtllib {mtl_name}"]
        vi = 1
        body = []
        for name, (mat, tris) in self.groups.items():
            body.append(f"o {name}")
            body.append(f"usemtl {mat}")
            for p, n, uv in tris:
                for k in range(3):
                    body.append(f"v {p[k][0]:.4f} {p[k][1]:.4f} {p[k][2]:.4f}")
                    body.append(f"vt {uv[k][0]:.4f} {uv[k][1]:.4f}")
                    body.append(f"vn {n[k][0]:.4f} {n[k][1]:.4f} {n[k][2]:.4f}")
                body.append(f"f {vi}/{vi}/{vi} {vi + 1}/{vi + 1}/{vi + 1} {vi + 2}/{vi + 2}/{vi + 2}")
                vi += 3
        with open(path, "w") as f:
            f.write("\n".join(lines + body) + "\n")
        return vi // 3


# ------------------------------------------------------------------ piese
def cylinder(m, group, mat, p0, p1, r0, r1, seg=8, v_tile=1.5):
    """trunchi de con de la p0 (raza r0) la p1 (raza r1), cu normale netede."""
    axis = sub(p1, p0)
    length = math.sqrt(dot(axis, axis))
    a = norm(axis)
    t = norm(cross(a, (0, 0, 1) if abs(a[1]) > 0.9 else (0, 1, 0)))
    b = cross(a, t)
    slope = (r0 - r1) / length                       # normala se inclina pe un con
    for i in range(seg):
        ang = [2 * math.pi * (i + k) / seg for k in (0, 1)]
        d = [add(mul(t, math.cos(x)), mul(b, math.sin(x))) for x in ang]
        n = [norm(add(dd, mul(a, slope))) for dd in d]
        q = [add(p0, mul(d[0], r0)), add(p0, mul(d[1], r0)), add(p1, mul(d[1], r1)), add(p1, mul(d[0], r1))]
        u0, u1 = 2 * i / seg, 2 * (i + 1) / seg
        m.quad(group, mat, q, (n[0], n[1], n[1], n[0]),
               ((u0, 0), (u1, 0), (u1, length / v_tile), (u0, length / v_tile)))


def cone(m, group, mat, y0, y1, radius, rng, seg=10):
    """un etaj de brad: con cu baza la y0 si varful la y1, plus baza (spre jos)."""
    h = y1 - y0
    ring = []
    for i in range(seg):
        ang = 2 * math.pi * i / seg + rng.uniform(-0.12, 0.12)
        r = radius * rng.uniform(0.85, 1.1)
        ring.append((r * math.cos(ang), y0 + rng.uniform(-0.15, 0.15), r * math.sin(ang)))
    apex = (rng.uniform(-0.1, 0.1), y1, rng.uniform(-0.1, 0.1))
    for i in range(seg):
        a, b = ring[i], ring[(i + 1) % seg]
        na = norm((a[0], radius / h * math.hypot(a[0], a[2]) * 0.6, a[2]))
        nb = norm((b[0], radius / h * math.hypot(b[0], b[2]) * 0.6, b[2]))
        u0, u1 = 3 * i / seg, 3 * (i + 1) / seg
        m.tri(group, mat, (a, b, apex), (na, nb, (0, 1, 0)), ((u0, 0), (u1, 0), ((u0 + u1) / 2, h / 2.0)))
        center = (0, y0 + 0.1, 0)                       # baza conului, vazuta de jos
        m.tri(group, mat, (a, center, b), ((0, -1, 0),) * 3,
              ((a[0] / 3, a[2] / 3), (0, 0), (b[0] / 3, b[2] / 3)))


def blob(m, group, mat, c, radius, rng, nu=8, nv=6):
    """sfera deformata (miezul opac al unui ciorchine de frunze)."""
    def pt(i, j):
        th, ph = 2 * math.pi * i / nu, math.pi * j / nv
        d = (math.sin(ph) * math.cos(th), math.cos(ph), math.sin(ph) * math.sin(th))
        return d
    jitter = {}
    for i in range(nu):
        for j in range(nv + 1):
            jitter[(i, j)] = rng.uniform(0.85, 1.12) if 0 < j < nv else 1.0
    for i in range(nu):
        for j in range(nv):
            ids = [(i, j), ((i + 1) % nu, j), ((i + 1) % nu, j + 1), (i, j + 1)]
            d = [pt(k[0], k[1]) for k in ids]
            p = [add(c, mul(dd, radius * jitter[k])) for dd, k in zip(d, ids)]
            uv = [(k[0] / nu * 2, k[1] / nv * 2) for k in ids]
            m.quad(group, mat, p, d, uv)


def leaf_cards(m, group, mat, c, radius, count, size, rng):
    """cartonase cu frunze pe suprafata unui ciorchine, orientate aleator."""
    for _ in range(count):
        d = rand_unit(rng)
        if d[1] < -0.6:                               # sub coroana sunt mai putine frunze
            d = norm((d[0], -d[1] * 0.3, d[2]))
        p = add(c, mul(d, radius * rng.uniform(0.55, 1.0)))
        t = rand_unit(rng)
        t = norm(sub(t, mul(d, dot(t, d))))           # o axa in planul tangent...
        b = cross(d, t)                               # ...si inca una, perpendiculara
        s = size * rng.uniform(0.8, 1.2) / 2
        # cartonasul e inclinat aleator fata de planul tangent, ca sa nu para o "solzi"
        tilt = rng.uniform(-0.6, 0.6)
        b = norm(add(b, mul(d, tilt)))
        q = [add(p, add(mul(t, -s), mul(b, -s))), add(p, add(mul(t, s), mul(b, -s))),
             add(p, add(mul(t, s), mul(b, s))), add(p, add(mul(t, -s), mul(b, s)))]
        n = [norm(sub(v, c)) for v in q]               # normala "de volum", vezi sus
        m.quad(group, mat, q, n, ((0, 0), (1, 0), (1, 1), (0, 1)))


def make_pine(seed=1):
    rng = random.Random(seed)
    m = Mesh()
    cylinder(m, "trunk", "bark", (0, -0.3, 0), (0, 3.2, 0), 0.24, 0.12)
    for k in range(4):
        y0 = 1.6 + k * 1.75
        cone(m, f"needles{k}", "needles", y0, y0 + 3.3 - k * 0.35, 2.4 - k * 0.5, rng)
    return m


def make_broadleaf(seed, n_clusters, crown_y, spread, r_min, r_max, cards, card_size,
                   trunk_r=0.35):
    rng = random.Random(seed)
    m = Mesh()
    top = crown_y - r_min * 0.5
    cylinder(m, "trunk", "bark", (0, -0.3, 0), (0, top, 0), trunk_r, trunk_r * 0.55)
    centers = [(0, crown_y + spread * 0.35, 0)]
    for i in range(n_clusters - 1):
        ang = 2 * math.pi * i / (n_clusters - 1) + rng.uniform(-0.3, 0.3)
        r = spread * rng.uniform(0.7, 1.0)
        centers.append((r * math.cos(ang), crown_y + rng.uniform(-0.35, 0.25) * spread, r * math.sin(ang)))
    for i, c in enumerate(centers):
        rad = rng.uniform(r_min, r_max)
        if i > 0:                                         # ramura de la trunchi la ciorchine
            start = (0, top * rng.uniform(0.7, 0.9), 0)
            cylinder(m, "branches", "bark", start, c, trunk_r * 0.4, trunk_r * 0.18, seg=6)
        blob(m, "crown", "leaves_solid", c, rad * 0.72, rng)
        leaf_cards(m, "leaves", "leaves", c, rad, cards, card_size, rng)
    return m


# ------------------------------------------------------------------ texturi
class Noise:
    """value noise periodic (n x n celule) -> texturi care se repeta fara cusatura"""
    def __init__(self, n, rng):
        self.n = n
        self.g = [[rng.random() for _ in range(n)] for _ in range(n)]

    def __call__(self, x, y):
        n = self.n
        x0, y0 = math.floor(x), math.floor(y)
        tx, ty = x - x0, y - y0
        tx, ty = tx * tx * (3 - 2 * tx), ty * ty * (3 - 2 * ty)
        x0, y0 = int(x0) % n, int(y0) % n
        x1, y1 = (x0 + 1) % n, (y0 + 1) % n
        a = self.g[y0][x0] + (self.g[y0][x1] - self.g[y0][x0]) * tx
        b = self.g[y1][x0] + (self.g[y1][x1] - self.g[y1][x0]) * tx
        return a + (b - a) * ty


def write_png(path, w, h, pixels, channels):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    ctype = 6 if channels == 4 else 2
    raw = b"".join(b"\x00" + bytes(pixels[y * w * channels:(y + 1) * w * channels]) for y in range(h))
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, ctype, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def clamp8(v):
    return int(min(max(v, 0), 255))


def tex_bark(path, rng, w=128, h=256):
    n = Noise(16, rng)
    px = bytearray()
    for y in range(h):
        for x in range(w):
            # dungi verticale: zgomotul variaza repede pe x si incet pe y
            s = 0.6 * n(x * 16 / w * 2, y * 16 / h * 0.5) + 0.4 * n(x * 16 / w * 6, y * 16 / h * 2)
            base = 45 + 55 * s
            px += bytes((clamp8(base * 1.25), clamp8(base * 0.95), clamp8(base * 0.7)))
    write_png(path, w, h, px, 3)


def tex_noise_green(path, rng, dark, light, w=256, h=256, cells=(8, 32, 64)):
    ns = [Noise(c, rng) for c in cells]
    px = bytearray()
    for y in range(h):
        for x in range(w):
            v = sum(nn(x * nn.n / w, y * nn.n / h) for nn in ns) / len(ns)
            v = min(max((v - 0.5) * 1.8 + 0.5 + rng.uniform(-0.08, 0.08), 0), 1)
            px += bytes(clamp8(a + (b - a) * v) for a, b in zip(dark, light))
    write_png(path, w, h, px, 3)


def tex_leaves(path, rng, w=256, h=256):
    """frunze desenate pe fond transparent. Fondul are culoarea medie a frunzelor
    (alpha 0), altfel filtrarea liniara / mipmap-urile ar face un contur negru."""
    bg = (60, 92, 34)
    rgba = [[list(bg) + [0] for _ in range(w)] for _ in range(h)]
    margin = 14                                       # frunzele nu ating marginea (GL_REPEAT)
    for _ in range(95):
        cx, cy = rng.uniform(margin, w - margin), rng.uniform(margin, h - margin)
        L, W = rng.uniform(14, 24), rng.uniform(6, 10)
        ang = rng.uniform(0, math.pi)
        ca, sa = math.cos(ang), math.sin(ang)
        tone = rng.uniform(0, 1)
        col = (40 + 50 * tone, 70 + 60 * tone, 22 + 30 * tone)
        for y in range(int(cy - L), int(cy + L) + 1):
            for x in range(int(cx - L), int(cx + L) + 1):
                if not (0 <= x < w and 0 <= y < h):
                    continue
                dx, dy = x - cx, y - cy
                u = (dx * ca + dy * sa) / L           # de-a lungul frunzei, -1..1
                v = (-dx * sa + dy * ca) / W          # pe latime
                # forma de frunza: latimea scade spre capete (varf ascutit)
                if abs(u) <= 1 and abs(v) <= (1 - u * u) ** 0.8:
                    shade = 0.85 + 0.15 * (1 - abs(v)) - (0.18 if abs(v) < 0.08 else 0)  # nervura
                    rgba[y][x] = [clamp8(col[0] * shade), clamp8(col[1] * shade), clamp8(col[2] * shade), 255]
    px = bytearray()
    for row in rgba:
        for p in row:
            px += bytes(p)
    write_png(path, w, h, px, 4)


def write_mtl(path, mats):
    with open(path, "w") as f:
        for name, tex, ks in mats:
            f.write(f"newmtl {name}\nKa 1.0 1.0 1.0\nKd 1.0 1.0 1.0\nKs {ks} {ks} {ks}\nNs 16\nd 1.0\nillum 2\n"
                    f"map_Kd {tex}\n\n")


if __name__ == "__main__":
    os.makedirs(OUT_DIR, exist_ok=True)
    rng = random.Random(3)
    tex_bark(os.path.join(OUT_DIR, "bark.png"), rng)
    tex_noise_green(os.path.join(OUT_DIR, "needles.png"), rng, (18, 40, 24), (46, 78, 40))
    tex_noise_green(os.path.join(OUT_DIR, "leaves_solid.png"), rng, (28, 50, 18), (52, 80, 30))
    tex_leaves(os.path.join(OUT_DIR, "leaves.png"), rng)

    mats_pine = [("bark", "bark.png", 0.05), ("needles", "needles.png", 0.08)]
    mats_oak = [("bark", "bark.png", 0.05), ("leaves_solid", "leaves_solid.png", 0.08),
                ("leaves", "leaves.png", 0.12)]
    write_mtl(os.path.join(OUT_DIR, "pine.mtl"), mats_pine)
    write_mtl(os.path.join(OUT_DIR, "oak.mtl"), mats_oak)
    write_mtl(os.path.join(OUT_DIR, "bigtree.mtl"), mats_oak)

    n1 = make_pine().write(os.path.join(OUT_DIR, "pine.obj"), "pine.mtl")
    n2 = make_broadleaf(7, 5, 5.6, 1.6, 1.7, 2.2, 22, 1.3).write(
        os.path.join(OUT_DIR, "oak.obj"), "oak.mtl")
    n3 = make_broadleaf(21, 9, 9.8, 3.4, 2.6, 3.4, 40, 1.6, trunk_r=0.7).write(
        os.path.join(OUT_DIR, "bigtree.obj"), "bigtree.mtl")
    print(f"pine: {n1} triunghiuri, oak: {n2}, bigtree: {n3}")
