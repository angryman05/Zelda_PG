# generate_kakariko.py
# Genereaza satul Kakariko (inspirat din Ocarina of Time) pentru proiectul OpenGL.
#
# Rulare in Blender: tab Scripting -> Open/New -> Run Script
# Rulare headless:   blender.exe --background --python scripts\generate_kakariko.py
# (merge si cu Python simplu + numpy: genereaza doar fisierele, fara scena Blender)
#
# Ce produce in OUT_DIR (models\kakariko):
#   kakariko.obj / .mtl          - tot satul static (teren, terasa, case, fantana, turn, poarta...)
#   kakariko_glow.obj / .mtl     - sticla felinarelor (se deseneaza emisiv, fara iluminare)
#   pinwheel_blades.obj / .mtl   - palele unei morisci mici (pivot in origine, se instantiaza din C++)
#   *.png                        - texturi generate procedural (diffuse + specular), 512x512 / 128x128
#   kakariko_colliders.txt       - AABB-urile pentru coliziuni, o cutie pe linie (citite din C++)
#   kakariko_info.json / .txt    - pozitii (GL) pentru moara, felinare (lumini), morisci, camera de start,
#                                  zona libera pentru padure si AABB-uri pentru coliziuni
# In Blender, scena se construieste si vizual, in colectia "Kakariko".
#
# Conventii: 1 unitate = 1 m. Geometria e construita cu Z in sus (ca in Blender) si scrisa in OBJ
# in coordonate OpenGL: (x, y, z)_blender -> (x, z, -y)_GL.
# LOCUL MORII: pe terasa de nord-est, centrul la (18, 28) in Blender, cota 3 m -> GL (18, 3, -28).
# Raza libera 9 m (moara are ~12 m inaltime, palele ~9 m diametru).

import os
import sys
import math
import json
import random
import struct
import zlib
from collections import defaultdict

import numpy as np

try:
    import bpy
    HAVE_BPY = True
except ImportError:
    HAVE_BPY = False

OUT_DIR = r"C:\Facultate\An3sem1\PG\proiect\Zelda_PG\Zelda_PG\models\kakariko"
if "--" in sys.argv and len(sys.argv) > sys.argv.index("--") + 1:
    OUT_DIR = sys.argv[sys.argv.index("--") + 1]
OUT_DIR = os.environ.get("KAKARIKO_OUT", OUT_DIR)
WINDMILL_INFO = os.path.join(os.path.dirname(OUT_DIR), "windmill", "windmill_info.txt")

SEED = 7
TEX = 512

WINDMILL_POS = (18.0, 28.0, 3.0)   # Blender (x, y, z)
WINDMILL_CLEAR_R = 9.0
TERRACE = dict(x0=-34.0, x1=34.0, y0=16.0, y1=42.0, h=3.0)

# ============================================================================ matematica
def T(x, y, z):
    m = np.eye(4)
    m[:3, 3] = (x, y, z)
    return m


def Rx(a):
    c, s = math.cos(a), math.sin(a)
    m = np.eye(4)
    m[1, 1], m[1, 2], m[2, 1], m[2, 2] = c, -s, s, c
    return m


def Ry(a):
    c, s = math.cos(a), math.sin(a)
    m = np.eye(4)
    m[0, 0], m[0, 2], m[2, 0], m[2, 2] = c, s, -s, c
    return m


def Rz(a):
    c, s = math.cos(a), math.sin(a)
    m = np.eye(4)
    m[0, 0], m[0, 1], m[1, 0], m[1, 1] = c, -s, s, c
    return m


I4 = np.eye(4)
D = math.radians


def apply(M, pts):
    pts = np.asarray(pts, dtype=float)
    return pts @ M[:3, :3].T + M[:3, 3]


def newell(p):
    n = np.zeros(3)
    for i in range(len(p)):
        a, b = p[i], p[(i + 1) % len(p)]
        n += ((a[1] - b[1]) * (a[2] + b[2]), (a[2] - b[2]) * (a[0] + b[0]), (a[0] - b[0]) * (a[1] + b[1]))
    return n


def uv_box(fp, n, tile):
    ax = int(np.argmax(np.abs(n)))
    if ax == 0:
        u, v = fp[:, 1] * np.sign(n[0]), fp[:, 2]
    elif ax == 1:
        u, v = -fp[:, 0] * np.sign(n[1]), fp[:, 2]
    else:
        u, v = fp[:, 0], fp[:, 1] * np.sign(n[2])
    return np.stack([u, v], axis=1) / tile


# ============================================================================ geometrie
class Geo:
    """Triunghiuri grupate pe (fisier, material). Fiecare colt: pozitie, normala, uv."""

    def __init__(self):
        self.tris = defaultdict(list)

    def poly(self, g, mat, pts, uvs, normals=None):
        pts = np.asarray(pts, float)
        n = newell(pts)
        ln = np.linalg.norm(n)
        if ln < 1e-12:
            return
        n /= ln
        if normals is None:
            normals = np.tile(n, (len(pts), 1))
        for i in range(1, len(pts) - 1):
            idx = (0, i, i + 1)
            self.tris[(g, mat)].append((pts[list(idx)], np.asarray(normals)[list(idx)], np.asarray(uvs)[list(idx)]))

    def convex(self, g, mat, local, faces, L=I4, B=I4, uv="frame", tile=1.0):
        """Solid convex. Fetele se orienteaza automat spre exterior. UV: proiectie box in
        sistemul cladirii ('frame' = dupa L) sau al piesei ('local' = inainte de L)."""
        local = np.asarray(local, float)
        world = apply(B @ L, local)
        frame = apply(L, local) if uv == "frame" else local
        fc = frame.mean(axis=0)
        for f in faces:
            f = list(f)
            fp = frame[f]
            n = newell(fp)
            if np.dot(n, fp.mean(axis=0) - fc) < 0:
                f.reverse()
                fp = frame[f]
                n = -n
            self.poly(g, mat, world[f], uv_box(fp, n, tile))

    def box(self, g, mat, size, L=I4, B=I4, uv="frame", tile=1.0):
        sx, sy, sz = (s / 2 for s in size)
        c = [(-sx, -sy, -sz), (sx, -sy, -sz), (sx, sy, -sz), (-sx, sy, -sz),
             (-sx, -sy, sz), (sx, -sy, sz), (sx, sy, sz), (-sx, sy, sz)]
        faces = [(4, 5, 6, 7), (0, 3, 2, 1), (0, 1, 5, 4), (2, 3, 7, 6), (1, 2, 6, 5), (3, 0, 4, 7)]
        self.convex(g, mat, c, faces, L, B, uv, tile)

    def prism_tri(self, g, mat, w, h, t, L=I4, B=I4, uv="frame", tile=1.0):
        v = [(-w / 2, -t / 2, 0), (w / 2, -t / 2, 0), (0, -t / 2, h),
             (-w / 2, t / 2, 0), (w / 2, t / 2, 0), (0, t / 2, h)]
        faces = [(0, 1, 2), (3, 5, 4), (0, 3, 4, 1), (1, 4, 5, 2), (2, 5, 3, 0)]
        self.convex(g, mat, v, faces, L, B, uv, tile)

    def pyramid(self, g, mat, w, d, h, L=I4, B=I4, tile=1.0):
        v = [(-w / 2, -d / 2, 0), (w / 2, -d / 2, 0), (w / 2, d / 2, 0), (-w / 2, d / 2, 0), (0, 0, h)]
        faces = [(0, 1, 4), (1, 2, 4), (2, 3, 4), (3, 0, 4), (0, 3, 2, 1)]
        self.convex(g, mat, v, faces, L, B, "local", tile)

    def cylinder(self, g, mat, r, h, L=I4, B=I4, seg=16, tile=1.0, caps=True, r2=None, smooth=True):
        r2 = r if r2 is None else r2
        M = B @ L
        R = M[:3, :3]
        ang = [2 * math.pi * i / seg for i in range(seg + 1)]
        bot = [(r * math.cos(a), r * math.sin(a), 0) for a in ang]
        top = [(r2 * math.cos(a), r2 * math.sin(a), h) for a in ang]
        slope = (r - r2) / h if h else 0
        circ = 2 * math.pi * max(r, r2)
        for i in range(seg):
            loc = np.array([bot[i], bot[i + 1], top[i + 1], top[i]])
            uvs = np.array([[circ * i / seg, 0], [circ * (i + 1) / seg, 0],
                            [circ * (i + 1) / seg, h], [circ * i / seg, h]]) / tile
            if smooth:
                ns = []
                for a in (ang[i], ang[i + 1], ang[i + 1], ang[i]):
                    nn = np.array([math.cos(a), math.sin(a), slope])
                    ns.append(R @ (nn / np.linalg.norm(nn)))
                self.poly(g, mat, apply(M, loc), uvs, np.array(ns))
            else:
                self.poly(g, mat, apply(M, loc), uvs)
        if caps:
            t = np.array(top[:-1])
            b = np.array(bot[:-1])[::-1]
            self.poly(g, mat, apply(M, t), t[:, :2] / tile)
            self.poly(g, mat, apply(M, b), b[:, :2] / tile)

    def rock(self, g, mat, radius, L, B=I4, rng=None, tile=1.5):
        t = (1 + 5 ** 0.5) / 2
        v = [(-1, t, 0), (1, t, 0), (-1, -t, 0), (1, -t, 0), (0, -1, t), (0, 1, t), (0, -1, -t), (0, 1, -t),
             (t, 0, -1), (t, 0, 1), (-t, 0, -1), (-t, 0, 1)]
        v = [np.array(p) / np.linalg.norm(p) for p in v]
        f = [(0, 11, 5), (0, 5, 1), (0, 1, 7), (0, 7, 10), (0, 10, 11), (1, 5, 9), (5, 11, 4), (11, 10, 2),
             (10, 7, 6), (7, 1, 8), (3, 9, 4), (3, 4, 2), (3, 2, 6), (3, 6, 8), (3, 8, 9), (4, 9, 5),
             (2, 4, 11), (6, 2, 10), (8, 6, 7), (9, 8, 1)]
        cache = {}

        def mid(a, b):
            k = (min(a, b), max(a, b))
            if k not in cache:
                m = v[a] + v[b]
                v.append(m / np.linalg.norm(m))
                cache[k] = len(v) - 1
            return cache[k]

        nf = []
        for a, b, c in f:
            ab, bc, ca = mid(a, b), mid(b, c), mid(c, a)
            nf += [(a, ab, ca), (b, bc, ab), (c, ca, bc), (ab, bc, ca)]
        rng = rng or random.Random(1)
        pts = np.array([p * radius * (0.75 + 0.35 * rng.random()) for p in v])
        pts[:, 2] *= 0.6                                    # bolovani turtiti
        pts[:, 2] = np.maximum(pts[:, 2], -0.2 * radius)    # baza dreapta, ingropata
        world = apply(B @ L, pts)
        center = apply(B @ L, [(0, 0, 0)])[0]
        for face in nf:
            face = list(face)
            fp = pts[face]
            n = newell(fp)
            if np.dot(n, fp.mean(axis=0)) < 0:
                face.reverse()
                fp = pts[face]
                n = -n
            self.poly(g, mat, world[face], uv_box(fp, n, tile))


geo = Geo()
rng = random.Random(SEED)
colliders = []     # (nume, xmin, xmax, ymin, ymax, zmin, zmax) in Blender
lights = []        # pozitiile felinarelor
pinwheels = []     # pozitiile capetelor de morisca


def add_collider(name, B, hx, hy, z0, z1):
    """AABB-ul (in lume) al unui dreptunghi local [-hx,hx] x [-hy,hy], rotit de B."""
    c = apply(B, [(-hx, -hy, 0), (hx, -hy, 0), (hx, hy, 0), (-hx, hy, 0)])
    colliders.append((name, c[:, 0].min(), c[:, 0].max(), c[:, 1].min(), c[:, 1].max(),
                      B[2, 3] + z0, B[2, 3] + z1))


# ============================================================================ piese
def gable_roof(B, L0, length, s, base_z, pitch, mat, ov=0.6, ovx=0.5, t=0.18, tile=2.0, cap=True):
    """Acoperis in doua ape, coama pe axa x locala. s = jumatate din deschidere."""
    a = D(pitch)
    rise = s * math.tan(a)
    slope_len = (s + ov) / math.cos(a)
    for side in (1, -1):
        th = -a if side > 0 else a
        ridge = np.array([0, 0, base_z + rise])
        eave = np.array([0, side * (s + ov), base_z + rise - (s + ov) * math.tan(a)])
        n = np.array([0, side * math.sin(a), math.cos(a)])
        c = (ridge + eave) / 2 + n * t / 2
        geo.box("static", mat, (length + 2 * ovx, slope_len, t), L0 @ T(*c) @ Rx(th), B, uv="local", tile=tile)
    if cap:
        geo.box("static", "wood_dark", (length + 2 * ovx + 0.1, 0.32, 0.22),
                L0 @ T(0, 0, base_z + rise + t * 0.95), B, tile=1.5)
    return rise


def window(B, Lw, zc):
    g = "static"
    geo.box(g, "window_glass", (0.9, 0.08, 0.9), Lw @ T(0, -0.02, zc), B, tile=1.0)
    geo.box(g, "wood_dark", (1.12, 0.12, 0.12), Lw @ T(0, -0.05, zc + 0.5), B)
    geo.box(g, "wood_dark", (1.12, 0.12, 0.12), Lw @ T(0, -0.05, zc - 0.5), B)
    geo.box(g, "wood_dark", (0.12, 0.12, 0.9), Lw @ T(-0.5, -0.05, zc), B)
    geo.box(g, "wood_dark", (0.12, 0.12, 0.9), Lw @ T(0.5, -0.05, zc), B)
    geo.box(g, "wood_dark", (0.06, 0.1, 0.9), Lw @ T(0, -0.06, zc), B)           # bara verticala
    geo.box(g, "wood_dark", (1.25, 0.24, 0.08), Lw @ T(0, -0.12, zc - 0.58), B)  # pervaz
    for sx in (-1, 1):                                                          # obloane deschise
        geo.box(g, "wood", (0.45, 0.05, 0.95), Lw @ T(sx * 0.82, -0.06, zc), B, tile=1.5)


def door(B, Lw, z0):
    g = "static"
    geo.box(g, "wood", (1.2, 0.12, 2.1), Lw @ T(0, -0.04, z0 + 1.05), B, tile=1.5)
    geo.box(g, "wood_dark", (1.6, 0.2, 0.22), Lw @ T(0, -0.07, z0 + 2.2), B)
    geo.box(g, "wood_dark", (0.16, 0.16, 2.1), Lw @ T(-0.68, -0.06, z0 + 1.05), B)
    geo.box(g, "wood_dark", (0.16, 0.16, 2.1), Lw @ T(0.68, -0.06, z0 + 1.05), B)
    geo.box(g, "metal_dark", (0.08, 0.06, 0.08), Lw @ T(0.4, -0.12, z0 + 1.0), B)  # clanta
    geo.box(g, "stone_wall", (1.8, 1.0, 0.3), Lw @ T(0, -0.5, 0.15), B, tile=1.5)
    geo.box(g, "stone_wall", (1.8, 0.6, 0.6), Lw @ T(0, -0.3, 0.3), B, tile=1.5)


def wall_frames(w, d):
    """Pentru fiecare perete: (matrice perete-local, lungime). In perete-local x merge de-a
    lungul peretelui, -y iese in afara, z in sus."""
    return [("front", T(0, -d / 2, 0) @ Rz(0), w), ("back", T(0, d / 2, 0) @ Rz(math.pi), w),
            ("right", T(w / 2, 0, 0) @ Rz(math.pi / 2), d), ("left", T(-w / 2, 0, 0) @ Rz(-math.pi / 2), d)]


def house(name, cx, cy, z0, w, d, h, rz, roof="roof_red", storeys=1, pitch=35, chimney=False,
          construction=False, door_wall="front"):
    g = "static"
    B = T(cx, cy, z0) @ Rz(D(rz))
    s = d / 2
    found = 0.6
    geo.box(g, "stone_wall", (w + 0.3, d + 0.3, found), T(0, 0, found / 2), B, tile=2.0)
    if not construction:
        geo.box(g, "plaster", (w, d, h), T(0, 0, h / 2), B, tile=3.0)
    else:
        geo.box(g, "plaster", (w, 0.2, h * 0.45), T(0, s - 0.1, found + h * 0.225), B, tile=3.0)

    # schelet de lemn (fachwerk)
    for sx in (-1, 1):
        for sy in (-1, 1):
            geo.box(g, "wood_dark", (0.28, 0.28, h), T(sx * w / 2, sy * s, h / 2), B, tile=1.5)
    levels = [found + 0.11, h - 0.11] + ([h / 2] if storeys == 2 else [])
    for z in levels:
        geo.box(g, "wood_dark", (w + 0.3, 0.22, 0.22), T(0, -s, z), B, tile=1.5)
        geo.box(g, "wood_dark", (w + 0.3, 0.22, 0.22), T(0, s, z), B, tile=1.5)
        geo.box(g, "wood_dark", (0.22, d + 0.3, 0.22), T(-w / 2, 0, z), B, tile=1.5)
        geo.box(g, "wood_dark", (0.22, d + 0.3, 0.22), T(w / 2, 0, z), B, tile=1.5)
    floors = [(found, h)] if storeys == 1 else [(found, h / 2), (h / 2, h)]

    for wname, Lw, length in wall_frames(w, d):
        nb = max(1, round(length / 2.6))
        bay = length / nb
        for i in range(1, nb):
            x = -length / 2 + i * bay
            geo.box(g, "wood_dark", (0.2, 0.2, h), Lw @ T(x, -0.02, h / 2), B, tile=1.5)
        if construction:
            continue
        door_bay = nb // 2
        for i in range(nb):
            xc = -length / 2 + (i + 0.5) * bay
            for fi, (fz0, fz1) in enumerate(floors):
                if wname == door_wall and i == door_bay and fi == 0:
                    door(B, Lw @ T(xc, 0, 0), found)
                    continue
                if bay < 2.2:
                    continue
                # cruce de lemn in loc de fereastra pe unele travee laterale
                if wname in ("left", "right") and (i + fi) % 2 == 1:
                    zc = (fz0 + fz1) / 2
                    hh = (fz1 - fz0) - 0.3
                    ln = math.hypot(bay - 0.3, hh)
                    a = math.atan2(hh, bay - 0.3)
                    for sgn in (1, -1):
                        geo.box(g, "wood_dark", (ln, 0.16, 0.16),
                                Lw @ T(xc, -0.03, zc) @ Ry(-sgn * a), B, uv="local", tile=1.5)
                    continue
                window(B, Lw @ T(xc, 0, 0), (fz0 + fz1) / 2 + 0.15)

    # frontoane
    rise = s * math.tan(D(pitch))
    for sx in (-1, 1):
        if not construction:
            geo.prism_tri(g, "plaster", d, rise, 0.2, T(sx * w / 2, 0, h) @ Rz(math.pi / 2), B, tile=3.0)
        geo.box(g, "wood_dark", (0.2, 0.2, rise), T(sx * (w / 2 + 0.06), 0, h + rise / 2), B, tile=1.5)
        geo.box(g, "wood_dark", (0.2, d * 0.6, 0.18), T(sx * (w / 2 + 0.06), 0, h + rise * 0.35), B, tile=1.5)

    if not construction:
        gable_roof(B, I4, w, s, h, pitch, roof)
        if chimney:
            ch = rise + 1.4
            geo.box(g, "stone_wall", (0.8, 0.8, ch), T(w * 0.25, s * 0.4, h + ch / 2), B, tile=1.5)
            geo.box(g, "stone_wall", (1.0, 1.0, 0.2), T(w * 0.25, s * 0.4, h + ch), B, tile=1.5)
    else:
        a = D(pitch)
        sl = s / math.cos(a)
        for x in np.arange(-w / 2, w / 2 + 0.01, 1.0):       # capriori
            for side in (1, -1):
                th = -a if side > 0 else a
                c = np.array([x, side * s / 2, h + rise / 2])
                geo.box(g, "wood", (0.14, sl, 0.16), T(*c) @ Rx(th), B, uv="local", tile=1.5)
        geo.box(g, "wood_dark", (w + 0.4, 0.22, 0.22), T(0, 0, h + rise), B, tile=1.5)
        yf = -s - 1.1                                         # schela pe fatada
        for x in np.arange(-w / 2 - 0.3, w / 2 + 0.4, 2.0):
            for yy in (yf, yf + 0.9):
                geo.box(g, "wood", (0.12, 0.12, h + 1.2), T(x, yy, (h + 1.2) / 2), B, uv="local", tile=1.5)
        for z in (h * 0.5, h):
            geo.box(g, "wood", (w + 1.0, 1.0, 0.07), T(0, yf + 0.45, z), B, tile=1.5)
            geo.box(g, "wood", (w + 1.0, 0.08, 0.08), T(0, yf, z + 0.9), B, tile=1.5)
        ln = math.hypot(4.0, h * 0.5)
        geo.box(g, "wood", (ln, 0.08, 0.08), T(-w / 2 + 2.0, yf - 0.05, h * 0.25) @ Ry(-math.atan2(h * 0.5, 4.0)),
                B, uv="local", tile=1.5)
        for k in range(6):                                    # gramada de scanduri
            geo.box(g, "wood", (3.0, 0.3, 0.06), T(w / 2 + 1.6, -s + 0.4 * (k % 3), 0.03 + 0.07 * (k // 3)),
                    B, uv="local", tile=1.5)
    add_collider(name, B, w / 2 + 0.2, s + 0.2, 0, h + rise)
    return B


def well(cx, cy):
    g = "static"
    B = T(cx, cy, 0)
    n = 14
    for k in range(n):
        a = 2 * math.pi * k / n
        geo.box(g, "stone_wall", (0.62, 0.42, 0.9), T(1.25 * math.cos(a), 1.25 * math.sin(a), 0.45) @ Rz(a + math.pi / 2),
                B, uv="local", tile=1.2)
        geo.box(g, "stone_wall", (0.66, 0.5, 0.12), T(1.25 * math.cos(a), 1.25 * math.sin(a), 0.96) @ Rz(a + math.pi / 2),
                B, uv="local", tile=1.2)
    geo.cylinder(g, "water", 1.1, 0.02, T(0, 0, 0.5), B, seg=24, tile=2.0)
    for sx in (-1, 1):
        geo.box(g, "wood_dark", (0.2, 0.2, 2.9), T(sx * 1.55, 0, 1.45), B, tile=1.5)
    geo.box(g, "wood_dark", (3.4, 0.16, 0.16), T(0, 0, 2.45), B, tile=1.5)
    geo.cylinder(g, "wood_dark", 0.12, 1.2, T(-0.6, 0, 2.45) @ Ry(math.pi / 2), B, seg=10, tile=1.0)  # vinciul
    geo.box(g, "metal_dark", (0.03, 0.03, 0.9), T(0.0, 0, 1.95), B)
    geo.cylinder(g, "wood", 0.18, 0.3, T(0.0, 0, 1.35), B, seg=12, tile=1.0)
    geo.cylinder(g, "metal_dark", 0.19, 0.05, T(0.0, 0, 1.5), B, seg=12, caps=False)
    gable_roof(B, I4, 3.4, 0.9, 2.9, 35, "roof_red", ov=0.35, ovx=0.25, t=0.12)
    add_collider("fantana", B, 1.6, 1.6, 0, 3.6)


def watchtower(cx, cy, rz=0):
    g = "static"
    B = T(cx, cy, 0) @ Rz(D(rz))
    hp, hw = 7.0, 1.5
    for sx in (-1, 1):
        for sy in (-1, 1):
            geo.box(g, "stone_wall", (0.6, 0.6, 0.4), T(sx * hw, sy * hw, 0.2), B, tile=1.0)
            geo.box(g, "wood_dark", (0.26, 0.26, hp + 2.6), T(sx * hw, sy * hw, (hp + 2.6) / 2), B, tile=1.5)
    for z0, z1 in ((0.6, 3.6), (3.6, 6.6)):                  # contravantuiri in X
        ln = math.hypot(2 * hw, z1 - z0)
        a = math.atan2(z1 - z0, 2 * hw)
        for wname, Lw, _ in wall_frames(2 * hw, 2 * hw):
            for sgn in (1, -1):
                geo.box(g, "wood", (ln, 0.1, 0.12), Lw @ T(0, -0.15, (z0 + z1) / 2) @ Ry(-sgn * a), B, uv="local", tile=1.5)
        for wname, Lw, _ in wall_frames(2 * hw, 2 * hw):
            geo.box(g, "wood_dark", (2 * hw, 0.16, 0.16), Lw @ T(0, -0.1, z1), B, tile=1.5)
    geo.box(g, "wood", (2 * hw + 1.0, 2 * hw + 1.0, 0.2), T(0, 0, hp), B, tile=1.5)
    for wname, Lw, length in wall_frames(2 * hw + 1.0, 2 * hw + 1.0):   # balustrada
        geo.box(g, "wood_dark", (length, 0.1, 0.12), Lw @ T(0, 0.05, hp + 1.0), B, tile=1.5)
        geo.box(g, "wood_dark", (length, 0.08, 0.1), Lw @ T(0, 0.05, hp + 0.5), B, tile=1.5)
        for x in np.linspace(-length / 2 + 0.05, length / 2 - 0.05, 5):
            geo.box(g, "wood_dark", (0.1, 0.1, 1.0), Lw @ T(x, 0.05, hp + 0.5), B, tile=1.5)
    geo.pyramid(g, "roof_red", 2 * hw + 1.6, 2 * hw + 1.6, 1.6, T(0, 0, hp + 2.6), B, tile=2.0)
    geo.box(g, "wood_dark", (2 * hw + 1.7, 2 * hw + 1.7, 0.12), T(0, 0, hp + 2.6), B, tile=1.5)
    for sx in (-1, 1):                                        # scara
        geo.box(g, "wood", (0.1, 0.1, hp + 0.8), T(sx * 0.3, -hw - 0.35, (hp + 0.8) / 2), B, uv="local", tile=1.5)
    for z in np.arange(0.4, hp, 0.4):
        geo.box(g, "wood", (0.7, 0.06, 0.06), T(0, -hw - 0.35, z), B, uv="local", tile=1.5)
    add_collider("turn_observatie", B, hw + 0.5, hw + 0.7, 0, hp + 4.2)


def lantern_post(cx, cy, rz, z0=0.0):
    g = "static"
    B = T(cx, cy, z0) @ Rz(D(rz))
    geo.box(g, "stone_wall", (0.6, 0.6, 0.4), T(0, 0, 0.2), B, tile=1.0)
    geo.box(g, "wood_dark", (0.24, 0.24, 3.9), T(0, 0, 1.95), B, tile=1.5)
    geo.box(g, "wood_dark", (1.55, 0.18, 0.18), T(0.65, 0, 3.6), B, tile=1.5)
    phi = math.atan2(0.6, 0.55)
    geo.box(g, "wood_dark", (0.1, 0.1, 0.81), T(0.4, 0, 3.27) @ Ry(phi), B, uv="local", tile=1.5)
    lx = 1.25
    geo.box(g, "metal_dark", (0.03, 0.03, 0.35), T(lx, 0, 3.33), B)
    geo.pyramid(g, "metal_dark", 0.5, 0.5, 0.18, T(lx, 0, 3.16), B)
    geo.box(g, "metal_dark", (0.5, 0.5, 0.06), T(lx, 0, 3.13), B)
    geo.box(g, "metal_dark", (0.42, 0.42, 0.06), T(lx, 0, 2.55), B)
    for sx in (-1, 1):
        for sy in (-1, 1):
            geo.box(g, "metal_dark", (0.04, 0.04, 0.56), T(lx + sx * 0.19, sy * 0.19, 2.84), B)
    geo.box("glow", "lantern_glass", (0.34, 0.34, 0.5), T(lx, 0, 2.84), B)
    lights.append(tuple(apply(B, [(lx, 0, 2.84)])[0]))
    add_collider("felinar", B, 0.35, 0.35, 0, 4.0)


def fence(p0, p1, z0=0.0, h=1.0, step=1.6, mat="wood"):
    g = "static"
    p0, p1 = np.array(p0, float), np.array(p1, float)
    dv = p1 - p0
    ln = float(np.linalg.norm(dv))
    B = T(p0[0], p0[1], z0) @ Rz(math.atan2(dv[1], dv[0]))
    n = max(1, round(ln / step))
    for i in range(n + 1):
        geo.box(g, mat, (0.14, 0.14, h + 0.1), T(ln * i / n, 0, (h + 0.1) / 2), B, uv="local", tile=1.5)
    for z in (0.4, h - 0.12):
        geo.box(g, mat, (ln, 0.06, 0.12), T(ln / 2, 0, z), B, tile=1.5)


def barrel(x, y, z0=0.0):
    B = T(x, y, z0)
    geo.cylinder("static", "wood", 0.34, 0.9, I4, B, seg=14, tile=1.0)
    for z in (0.15, 0.7):
        geo.cylinder("static", "metal_dark", 0.355, 0.06, T(0, 0, z), B, seg=14, caps=False)


def crate(x, y, z0=0.0, rz=0.0, s=0.7):
    geo.box("static", "wood", (s, s, s), T(x, y, z0 + s / 2) @ Rz(D(rz)), I4, uv="local", tile=1.0)
    geo.box("static", "wood_dark", (s + 0.04, s + 0.04, 0.08), T(x, y, z0 + s - 0.06) @ Rz(D(rz)), I4, uv="local")
    geo.box("static", "wood_dark", (s + 0.04, s + 0.04, 0.08), T(x, y, z0 + 0.06) @ Rz(D(rz)), I4, uv="local")


def hay(x, y, rz=0.0):
    geo.box("static", "hay", (1.2, 0.6, 0.55), T(x, y, 0.275) @ Rz(D(rz)), I4, uv="local", tile=1.0)


def disc(g, mat, cx, cy, r, z, seg=48, tile=4.0):
    pts = np.array([(cx + r * math.cos(2 * math.pi * i / seg), cy + r * math.sin(2 * math.pi * i / seg), z)
                    for i in range(seg)])
    geo.poly(g, mat, pts, pts[:, :2] / tile)


def strip(g, mat, p0, p1, width, z, tile=2.5):
    p0, p1 = np.array(p0, float), np.array(p1, float)
    dv = (p1 - p0) / np.linalg.norm(p1 - p0)
    nv = np.array([-dv[1], dv[0]]) * width / 2
    pts = np.array([[*(p0 - nv), z], [*(p1 - nv), z], [*(p1 + nv), z], [*(p0 + nv), z]])
    geo.poly(g, mat, pts, pts[:, :2] / tile)


# ============================================================================ satul
def build_village():
    g = "static"
    # --- teren
    step = 10.0                                            # sol 240 x 240 m, in placi de 10 m
    for x in np.arange(-120, 120, step):                    # (placile mici ajuta la precizia
        for y in np.arange(-120, 120, step):                #  interpolarii si la frustum culling)
            q = np.array([(x, y, 0), (x + step, y, 0), (x + step, y + step, 0), (x, y + step, 0)])
            geo.poly(g, "grass", q, q[:, :2] / 4.0)
    disc(g, "dirt", 0, 0, 15.5, 0.02)
    strip(g, "cobble", (0, -12), (0, -48), 3.2, 0.03)      # drumul de la intrare
    strip(g, "cobble", (12, -6), (35, -6), 2.6, 0.03)      # drumul spre cimitir
    strip(g, "cobble", (0, 3), (0, 10), 3.0, 0.03)         # fantana -> scari
    disc(g, "cobble", 0, 0, 3.2, 0.025, seg=32, tile=2.5)  # pavaj in jurul fantanii

    # --- terasa de nord (pe ea stau moara si o casa)
    t = TERRACE
    tw, td = t["x1"] - t["x0"], t["y1"] - t["y0"]
    tcx, tcy = (t["x0"] + t["x1"]) / 2, (t["y0"] + t["y1"]) / 2
    geo.box(g, "stone_wall", (tw, td, t["h"]), T(tcx, tcy, t["h"] / 2), I4, tile=2.5)
    geo.box(g, "grass", (tw - 0.3, td - 0.3, 0.06), T(tcx, tcy, t["h"]), I4, tile=4.0)
    geo.box(g, "stone_wall", (tw + 0.2, 0.5, 0.25), T(tcx, t["y0"], t["h"] + 0.05), I4, tile=2.0)  # coronament
    disc(g, "dirt", WINDMILL_POS[0], WINDMILL_POS[1], 6.5, t["h"] + 0.04)    # platforma morii
    strip(g, "cobble", (0, 16.2), (0, 23), 2.6, t["h"] + 0.045)
    strip(g, "cobble", (0, 23), (11.5, 26), 2.4, t["h"] + 0.045)
    strip(g, "cobble", (0, 23), (-20, 23), 2.4, t["h"] + 0.045)
    colliders.append(("terasa", t["x0"], t["x1"], t["y0"], t["y1"], 0, t["h"]))

    # scarile spre terasa (12 trepte x 25 cm)
    for i in range(12):
        hstep = (i + 1) * 0.25
        geo.box(g, "stone_wall", (4.0, 0.5, hstep), T(0, 10 + 0.25 + i * 0.5, hstep / 2), I4, tile=1.5)
    for sx in (-1, 1):                                    # parapete laterale in trepte
        for i in range(6):
            hh = (i + 1) * 0.5 + 0.6
            geo.box(g, "stone_wall", (0.4, 1.0, hh), T(sx * 2.2, 10.5 + i * 1.0, hh / 2), I4, tile=1.5)

    # balustrada pe marginea terasei
    fence((t["x0"] + 0.5, t["y0"] + 0.3), (-2.6, t["y0"] + 0.3), z0=t["h"])
    fence((2.6, t["y0"] + 0.3), (t["x1"] - 0.5, t["y0"] + 0.3), z0=t["h"])

    # --- cladiri
    house("casa_impa", -21, 6, 0, 12, 9, 6.0, 90, storeys=2, chimney=True)
    house("magazin_potiuni", -13, -14, 0, 8, 7, 4.2, 135, roof="roof_blue")
    house("bazar", 14, -16, 0, 9, 7, 4.5, -135, chimney=True)
    house("casa_skulltula", 21, 4, 0, 7, 7, 4.5, -90)
    house("santier", -24, -24, 0, 7, 6, 4.5, 90, construction=True)
    house("casa_terasa", -20, 28, t["h"], 9, 7, 4.5, 0, roof="roof_blue", chimney=True)
    house("casa_intrare", 8, -27, 0, 7, 6, 4.2, -90)

    well(0, 0)
    watchtower(-10, 7)

    # --- poarta de la intrare
    B = T(0, -38, 0)
    for sx in (-1, 1):
        geo.box(g, "stone_wall", (0.8, 0.8, 0.5), T(sx * 2.8, 0, 0.25), B, tile=1.0)
        geo.box(g, "wood_dark", (0.4, 0.4, 5.0), T(sx * 2.8, 0, 2.5), B, tile=1.5)
        add_collider("poarta_stalp", B @ T(sx * 2.8, 0, 0), 0.4, 0.4, 0, 5.0)
    geo.box(g, "wood_dark", (6.6, 0.35, 0.35), T(0, 0, 4.6), B, tile=1.5)
    geo.box(g, "wood_dark", (6.0, 0.25, 0.25), T(0, 0, 3.9), B, tile=1.5)
    geo.box(g, "wood", (2.2, 0.08, 0.6), T(0, -0.2, 4.25), B, tile=1.0)   # placa cu numele satului
    gable_roof(B, I4, 6.6, 0.6, 4.8, 30, "roof_red", ov=0.3, ovx=0.3, t=0.12)
    fence((-3.2, -38), (-14, -36))
    fence((3.2, -38), (14, -36))

    # --- felinarele (cele 2 lumini punctiforme calde)
    lantern_post(-3.0, -9.0, 0)        # pe drumul de la intrare, bratul spre drum
    lantern_post(3.6, 8.6, 180)        # langa baza scarilor
    # felinare de strada (noaptea satul e mai luminat); primele doua raman primele
    # in lista, ca indicii luminilor din C++ sa nu se schimbe
    lantern_post(3.0, -16.0, 180)      # drumul de la intrare, alternativ stanga / dreapta
    lantern_post(-3.0, -23.0, 0)       #   (intre straturile cu morisci, y = -19 si -27)
    lantern_post(3.0, -30.0, 180)      #   (langa casa_intrare, x >= 4.8)
    lantern_post(-3.0, -35.0, 0)       #   (inainte de poarta, y = -38)
    lantern_post(20.0, -8.2, 90)       # drumul spre cimitir (y = -6), bratul peste drum
    lantern_post(29.0, -3.8, -90)
    lantern_post(-13.0, -1.0, 0)       # marginea pietei, langa turnul de observatie
    lantern_post(12.5, 3.0, 180)       # marginea pietei, spre casa_skulltula
    lantern_post(-8.0, 24.6, -90, z0=TERRACE["h"])   # pe terasa, langa poteca spre casa_terasa
    lantern_post(6.0, 22.6, 90, z0=TERRACE["h"])     # pe terasa, langa poteca spre moara

    # --- tarcul cu gaini (Impa), fan, butoaie, lazi
    fence((-27, -7), (-19, -7)); fence((-19, -7), (-19, -4.5)); fence((-19, -2.5), (-19, -1))
    fence((-19, -1), (-27, -1)); fence((-27, -1), (-27, -7))
    hay(-25.5, -5.5, 10); hay(-25.4, -4.6, -5); hay(-24, -2.4, 80)
    Bc = T(-22.5, -5.6, 0)                                  # cotetul gainilor
    geo.box(g, "wood", (1.8, 1.4, 1.1), T(0, 0, 0.55), Bc, tile=1.5)
    geo.box(g, "wood_dark", (0.5, 0.06, 0.55), T(0, -0.72, 0.35), Bc)
    gable_roof(Bc, I4, 1.8, 0.7, 1.1, 35, "roof_red", ov=0.2, ovx=0.15, t=0.08, cap=False)
    add_collider("cotet", Bc, 1.0, 0.8, 0, 1.7)
    for x, y in ((9.5, -10.8), (10.3, -10.4), (9.9, -11.6)):
        barrel(x, y)
    crate(11.3, -10.2, 0, 15); crate(11.4, -10.3, 0.7, 40, 0.55)
    for x, y in ((-8.2, -9.5), (-8.9, -10.1)):
        barrel(x, y)
    crate(-20.5, -27.5, 0, 5); crate(-19.8, -28.3, 0, 30); crate(-20.1, -27.8, 0.7, 12, 0.6)
    barrel(16.5, 0.0); barrel(16.6, 0.8)

    # --- cimitirul de la est
    fence((34, -15), (45, -15)); fence((45, -15), (45, -1)); fence((45, -1), (34, -1))
    fence((34, -1), (34, -5)); fence((34, -7), (34, -15))
    for i, x in enumerate((37.0, 40.0, 43.0)):
        for j, y in enumerate((-12.5, -8.5, -4.0)):
            if (i, j) == (0, 1):
                continue
            Bt = T(x, y, 0) @ Rz(D(rng.uniform(-6, 6)) + math.pi / 2)
            geo.box(g, "stone_wall", (0.75, 0.2, 0.95), T(0, 0, 0.475) @ Ry(D(rng.uniform(-4, 4))), Bt, uv="local", tile=1.0)
            geo.box(g, "stone_wall", (1.0, 0.5, 0.15), T(0, 0, 0.075), Bt, uv="local", tile=1.0)
            geo.box(g, "dirt", (0.9, 1.6, 0.05), T(0, -0.95, 0.03), Bt, uv="local", tile=2.0)

    # --- straturi cu flori si morisci (paletele se rotesc din C++, in functie de vant)
    for fx, fy, n in ((-6.5, -27.0, 5), (-4.5, -19.0, 3)):
        geo.box(g, "stone_wall", (n * 0.9 + 0.6, 1.6, 0.3), T(fx, fy, 0.15), I4, tile=1.5)
        geo.box(g, "flowerbed", (n * 0.9 + 0.4, 1.4, 0.06), T(fx, fy, 0.3), I4, tile=1.5)
        for k in range(n):
            px = fx - (n - 1) * 0.45 + k * 0.9
            hh = 0.9 + 0.35 * ((k * 37) % 3) / 2
            geo.box(g, "wood", (0.04, 0.04, hh), T(px, fy + 0.2, 0.3 + hh / 2), I4, uv="local")
            pinwheels.append((px, fy + 0.2 - 0.04, 0.3 + hh))

    # --- bolovani pe marginea luminisului
    placed = 0
    tries = 0
    while placed < 18 and tries < 500:
        tries += 1
        ang = rng.uniform(0, 2 * math.pi)
        r = rng.uniform(36, 50)
        x, y = r * math.cos(ang), r * math.sin(ang)
        if abs(x) < 5 and y < 0:                              # drumul de intrare
            continue
        if -9 < y < -3 and x > 10:                            # drumul spre cimitir
            continue
        if t["x0"] - 2 < x < t["x1"] + 2 and t["y0"] - 2 < y < t["y1"] + 2:
            continue
        if any(c[1] - 2 < x < c[2] + 2 and c[3] - 2 < y < c[4] + 2 for c in colliders):
            continue
        rad = rng.uniform(0.7, 1.8)
        geo.rock(g, "rock", rad, T(x, y, 0) @ Rz(rng.uniform(0, 6.28)), I4, rng)
        colliders.append(("bolovan", x - rad, x + rad, y - rad, y + rad, 0, rad * 0.8))
        placed += 1


def build_pinwheel():
    """O singura morisca, pivot in origine, palele in planul XZ (fata spre -Y)."""
    g = "pinwheel"
    for k in range(4):
        L = Ry(k * math.pi / 2) @ T(0.02, 0, 0.16) @ Rz(D(20))
        geo.box(g, "paint_red" if k % 2 == 0 else "paint_white", (0.11, 0.012, 0.3), L, I4, uv="local", tile=0.5)
    geo.cylinder(g, "metal_dark", 0.025, 0.06, Rx(-math.pi / 2) @ T(0, 0, -0.03), I4, seg=8)


# ============================================================================ texturi
def tnoise(N, cells, r):
    grid = r.random((cells, cells))
    x = np.arange(N) * cells / N
    i0 = np.floor(x).astype(int)
    f = x - i0
    f = f * f * (3 - 2 * f)
    i1 = (i0 + 1) % cells
    a = grid[np.ix_(i0, i0)]
    b = grid[np.ix_(i0, i1)]
    c = grid[np.ix_(i1, i0)]
    d = grid[np.ix_(i1, i1)]
    fy, fx = f[:, None], f[None, :]
    return (a * (1 - fx) + b * fx) * (1 - fy) + (c * (1 - fx) + d * fx) * fy


def fbm(N, base, octaves, r, gain=0.5):
    out = np.zeros((N, N))
    amp, tot = 1.0, 0.0
    for o in range(octaves):
        out += amp * tnoise(N, base * 2 ** o, r)
        tot += amp
        amp *= gain
    return out / tot


def voronoi(N, cx, cy, r):
    jit = r.random((cy, cx, 2))
    ys, xs = np.mgrid[0:N, 0:N]
    px, py = xs * cx / N, ys * cy / N
    ix, iy = np.floor(px).astype(int), np.floor(py).astype(int)
    f1 = np.full((N, N), 9.0)
    f2 = np.full((N, N), 9.0)
    cid = np.zeros((N, N), int)
    for dy in (-1, 0, 1):
        for dx in (-1, 0, 1):
            nx, ny = ix + dx, iy + dy
            j = jit[ny % cy, nx % cx]
            dist = np.hypot(nx + j[..., 0] - px, ny + j[..., 1] - py)
            closer = dist < f1
            f2 = np.where(closer, f1, np.minimum(f2, dist))
            cid = np.where(closer, (ny % cy) * cx + (nx % cx), cid)
            f1 = np.where(closer, dist, f1)
    return f1, f2, cid


def lerp(a, b, t):
    return np.asarray(a) + (np.asarray(b) - np.asarray(a)) * t[..., None]


def make_textures():
    N = TEX
    r = np.random.default_rng(SEED)
    tex = {}

    n1, n2 = fbm(N, 4, 5, r), fbm(N, 32, 3, r)
    c = lerp((0.20, 0.36, 0.11), (0.40, 0.48, 0.17), n1)
    c *= (0.8 + 0.4 * n2)[..., None]
    tex["grass"] = (c, 0.04)

    n1, n2 = fbm(N, 4, 5, r), fbm(N, 64, 2, r)
    f1, f2, cid = voronoi(N, 24, 24, r)
    c = lerp((0.33, 0.25, 0.16), (0.50, 0.39, 0.26), n1) * (0.85 + 0.3 * n2)[..., None]
    pebble = (f1 < 0.18)[..., None]
    c = np.where(pebble, c * 1.25, c)
    tex["dirt"] = (c, 0.03)

    def stones(cx, cy, base, var, mortar, width, moss=None):
        f1, f2, cid = voronoi(N, cx, cy, r)
        tint = r.random(cx * cy)[cid]
        n = fbm(N, 16, 4, r)
        col = lerp(base, var, tint) * (0.8 + 0.35 * n)[..., None]
        edge = np.clip((f2 - f1) / width, 0, 1)
        col = col * (0.65 + 0.35 * edge)[..., None]
        col = np.where((f2 - f1 < width * 0.35)[..., None], np.array(mortar) * (0.8 + 0.3 * n)[..., None], col)
        if moss is not None:
            m = np.clip((fbm(N, 6, 4, r) - 0.55) * 4, 0, 1) * 0.6
            col = col * (1 - m[..., None]) + np.array(moss) * m[..., None]
        return col

    tex["cobble"] = (stones(8, 8, (0.48, 0.45, 0.40), (0.62, 0.58, 0.50), (0.25, 0.22, 0.18), 0.12), 0.15)
    tex["stone_wall"] = (stones(6, 10, (0.45, 0.43, 0.40), (0.62, 0.60, 0.55), (0.30, 0.28, 0.25), 0.10,
                               moss=(0.25, 0.33, 0.15)), 0.10)
    tex["rock"] = (stones(3, 3, (0.42, 0.41, 0.38), (0.55, 0.53, 0.48), (0.35, 0.34, 0.31), 0.04,
                         moss=(0.27, 0.34, 0.16)), 0.12)

    n1, n2 = fbm(N, 4, 6, r), fbm(N, 48, 2, r)
    c = lerp((0.80, 0.76, 0.68), (0.93, 0.90, 0.83), n1) * (0.95 + 0.08 * n2)[..., None]
    tex["plaster"] = (c, 0.06)

    def planks(base, var, rows, seam):
        ys, xs = np.mgrid[0:N, 0:N] / N
        row = np.floor(ys * rows).astype(int)
        tint = r.random(rows)[row]
        off = r.random(rows)[row]
        warp = fbm(N, 4, 4, r)
        grain = 0.5 + 0.5 * np.sin((ys * rows * 9 + warp * 6) * 2 * np.pi + xs * 3)
        col = lerp(base, var, 0.5 * tint + 0.5 * grain) * (0.85 + 0.25 * fbm(N, 32, 2, r))[..., None]
        fy = ys * rows - row
        ends = np.abs(((xs + off) * 2) % 1.0 - 0.5) > 0.495
        dark = (fy < seam) | (fy > 1 - seam) | ends
        return np.where(dark[..., None], col * 0.45, col)

    tex["wood"] = (planks((0.42, 0.29, 0.17), (0.58, 0.42, 0.26), 8, 0.03), 0.12)
    tex["wood_dark"] = (planks((0.20, 0.13, 0.08), (0.32, 0.21, 0.13), 4, 0.015), 0.12)

    def tiles(base, var, rows, cols):
        ys, xs = np.mgrid[0:N, 0:N] / N
        row = np.floor(ys * rows).astype(int)
        xo = xs * cols + 0.5 * (row % 2)
        col_i = np.floor(xo).astype(int) % cols
        fx = xo - np.floor(xo)
        fy = ys * rows - row
        tint = r.random((rows, cols))[row, col_i]
        c = lerp(base, var, tint)
        c *= (0.7 + 0.3 * np.sin(fx * np.pi))[..., None]        # tigla curbata
        c *= (0.75 + 0.25 * fy)[..., None]                      # umbra tiglei de deasupra
        c = np.where((fy < 0.06)[..., None], c * 0.45, c)
        return c * (0.9 + 0.2 * fbm(N, 16, 3, r))[..., None]

    tex["roof_red"] = (tiles((0.52, 0.16, 0.09), (0.70, 0.27, 0.14), 10, 8), 0.25)
    tex["roof_blue"] = (tiles((0.20, 0.25, 0.45), (0.30, 0.36, 0.58), 10, 8), 0.30)

    n = fbm(N, 16, 4, r)
    tex["metal_dark"] = (np.stack([0.13 + 0.06 * n] * 3, axis=-1), 0.6)
    tex["water"] = (lerp((0.03, 0.08, 0.10), (0.08, 0.16, 0.20), fbm(N, 4, 4, r)), 0.9)
    ys, xs = np.mgrid[0:N, 0:N] / N
    refl = np.clip(1 - np.abs(xs - ys - 0.1) * 6, 0, 1) * 0.25
    tex["window_glass"] = (np.array((0.10, 0.13, 0.18)) + refl[..., None], 0.9)
    glow = np.clip(1.2 - np.hypot(xs - 0.5, ys - 0.5) * 1.6, 0, 1)
    tex["lantern_glass"] = (lerp((1.0, 0.55, 0.20), (1.0, 0.92, 0.65), glow), 0.9)
    tex["paint_red"] = (lerp((0.62, 0.08, 0.06), (0.78, 0.14, 0.10), fbm(N, 8, 3, r)), 0.35)
    tex["paint_white"] = (lerp((0.82, 0.80, 0.75), (0.95, 0.93, 0.88), fbm(N, 8, 3, r)), 0.35)

    base = lerp((0.12, 0.25, 0.08), (0.25, 0.40, 0.12), fbm(N, 8, 4, r))
    f1, f2, cid = voronoi(N, 20, 20, r)
    palette = np.array([(0.62, 0.30, 0.75), (0.95, 0.85, 0.25), (0.95, 0.95, 0.92), (0.85, 0.20, 0.25)])
    pc = palette[r.integers(0, 4, 400)][cid]
    flower = (f1 < 0.22) & (r.random(400)[cid] < 0.7)
    tex["flowerbed"] = (np.where(flower[..., None], pc * (0.8 + 0.2 * (1 - f1 / 0.22))[..., None], base), 0.05)

    warp = fbm(N, 4, 3, r)
    straw = 0.5 + 0.5 * np.sin((ys * 60 + warp * 8) * 2 * np.pi)
    tex["hay"] = (lerp((0.62, 0.50, 0.22), (0.85, 0.74, 0.40), straw), 0.05)
    return tex


def write_png(path, rgb):
    a = (np.clip(rgb, 0, 1) * 255 + 0.5).astype(np.uint8)
    h, w = a.shape[:2]
    if a.ndim == 2:
        a = np.stack([a] * 3, axis=-1)
    raw = b"".join(b"\x00" + a[y].tobytes() for y in range(h))

    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)

    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n")
        f.write(chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)))
        f.write(chunk(b"IDAT", zlib.compress(raw, 9)))
        f.write(chunk(b"IEND", b""))


# ============================================================================ export
def gl(p):
    return (p[0], p[2], -p[1])


def write_obj(group, path, mats_used):
    lines = [f"# Kakariko - generat de generate_kakariko.py", f"mtllib {os.path.basename(path)[:-4]}.mtl"]
    vmap, tmap, nmap = {}, {}, {}
    vs, ts, ns, body = [], [], [], []

    def idx(m, lst, key):
        if key not in m:
            m[key] = len(lst) + 1
            lst.append(key)
        return m[key]

    for (g, mat), tris in sorted(geo.tris.items()):
        if g != group:
            continue
        mats_used.add(mat)
        body.append(f"o {group}_{mat}")
        body.append(f"usemtl {mat}")
        for P, N, UV in tris:
            face = []
            for k in range(3):
                pv = tuple(round(c, 4) for c in gl(P[k]))
                nv = tuple(round(c, 4) for c in gl(N[k]))
                tv = (round(float(UV[k][0]), 4), round(float(UV[k][1]), 4))
                face.append(f"{idx(vmap, vs, pv)}/{idx(tmap, ts, tv)}/{idx(nmap, ns, nv)}")
            body.append("f " + " ".join(face))
    lines += [f"v {a} {b} {c}" for a, b, c in vs]
    lines += [f"vt {a} {b}" for a, b in ts]
    lines += [f"vn {a} {b} {c}" for a, b, c in ns]
    lines += body
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")
    return len(body)


def write_mtl(path, mats, spec):
    out = []
    for m in sorted(mats):
        out += [f"newmtl {m}", "Ka 1.0 1.0 1.0", "Kd 1.0 1.0 1.0", f"Ks {spec[m]:.2f} {spec[m]:.2f} {spec[m]:.2f}",
                f"Ns {16 + 112 * spec[m]:.0f}", "d 1.0", "illum 2",
                f"map_Ka {m}_diffuse.png", f"map_Kd {m}_diffuse.png", f"map_Ks {m}_specular.png", ""]
    with open(path, "w") as f:
        f.write("\n".join(out))


def build_blender_scene(textures):
    """Creeaza obiectele si in scena Blender, ca sa poti vedea satul (Material Preview)."""
    coll = bpy.data.collections.get("Kakariko")
    if coll:
        for o in list(coll.objects):
            bpy.data.objects.remove(o, do_unlink=True)
    else:
        coll = bpy.data.collections.new("Kakariko")
        bpy.context.scene.collection.children.link(coll)
    mats = {}
    for name in textures:
        m = bpy.data.materials.get("kak_" + name) or bpy.data.materials.new("kak_" + name)
        m.use_nodes = True
        nt = m.node_tree
        bsdf = nt.nodes.get("Principled BSDF")
        img_path = os.path.join(OUT_DIR, f"{name}_diffuse.png")
        tex_node = next((n for n in nt.nodes if n.type == 'TEX_IMAGE'), None) or nt.nodes.new("ShaderNodeTexImage")
        tex_node.image = bpy.data.images.load(img_path, check_existing=True)
        tex_node.image.reload()
        if bsdf:
            nt.links.new(tex_node.outputs["Color"], bsdf.inputs["Base Color"])
            if name in ("lantern_glass",):
                bsdf.inputs["Emission"].default_value = (1.0, 0.75, 0.4, 1.0)
        mats[name] = m
    for (g, mat), tris in geo.tris.items():
        verts, faces, uvs = [], [], []
        for P, N, UV in tris:
            base = len(verts)
            verts += [tuple(p) for p in P]
            faces.append((base, base + 1, base + 2))
            uvs += [tuple(u) for u in UV]
        me = bpy.data.meshes.new(f"{g}_{mat}")
        me.from_pydata(verts, [], faces)
        uvl = me.uv_layers.new(name="UVMap")
        for i, loop in enumerate(me.loops):
            uvl.data[i].uv = uvs[loop.vertex_index]
        me.materials.append(mats[mat])
        me.update()
        ob = bpy.data.objects.new(f"{g}_{mat}", me)
        if g == "pinwheel":
            ob.location = pinwheels[0] if pinwheels else (0, 0, 0)
        coll.objects.link(ob)
    # contur pentru locul morii (doar vizual in Blender, nu se exporta)
    try:
        cm = bpy.data.meshes.new("LOC_MOARA")
        ring = [(WINDMILL_CLEAR_R * math.cos(2 * math.pi * i / 48), WINDMILL_CLEAR_R * math.sin(2 * math.pi * i / 48), 0)
                for i in range(48)]
        cm.from_pydata(ring, [(i, (i + 1) % 48) for i in range(48)], [])
        circ = bpy.data.objects.new("LOC_MOARA (nu se exporta)", cm)
        circ.location = WINDMILL_POS
        coll.objects.link(circ)
    except Exception as ex:
        print("Cercul pentru locul morii nu a putut fi creat:", ex)


def main():
    os.makedirs(OUT_DIR, exist_ok=True)
    build_village()
    build_pinwheel()

    textures = make_textures()
    spec = {}
    r = np.random.default_rng(SEED + 1)
    for name, (rgb, s) in textures.items():
        write_png(os.path.join(OUT_DIR, f"{name}_diffuse.png"), rgb)
        n = fbm(128, 8, 3, r)
        write_png(os.path.join(OUT_DIR, f"{name}_specular.png"), np.clip(s * (0.7 + 0.6 * n), 0, 1))
        spec[name] = s

    counts = {}
    for group, fname in (("static", "kakariko"), ("glow", "kakariko_glow"), ("pinwheel", "pinwheel_blades")):
        used = set()
        counts[fname] = write_obj(group, os.path.join(OUT_DIR, fname + ".obj"), used)
        write_mtl(os.path.join(OUT_DIR, fname + ".mtl"), used, spec)

    # --- info pentru C++
    def aabb_gl(c):
        n, x0, x1, y0, y1, z0, z1 = c
        return dict(name=n, min=[round(x0, 3), round(z0, 3), round(-y1, 3)], max=[round(x1, 3), round(z1, 3), round(-y0, 3)])

    wm = gl(WINDMILL_POS)
    to_plaza = np.array([-WINDMILL_POS[0], 0, WINDMILL_POS[1]])
    to_plaza /= np.linalg.norm(to_plaza)
    info = dict(
        windmill=dict(position=[round(c, 3) for c in wm], clear_radius=WINDMILL_CLEAR_R,
                      face_direction=[round(c, 4) for c in to_plaza]),
        lanterns=[[round(c, 3) for c in gl(p)] for p in lights],
        pinwheels=[[round(c, 3) for c in gl(p)] for p in pinwheels],
        camera_spawn=dict(position=[0.0, 1.7, 46.0], target=[0.0, 1.7, 0.0]),
        forest_clearing=dict(center=[0.0, 0.0, -6.0], radius=56.0,
                             note="padurea se genereaza in afara acestui cerc; terasa ajunge pana la z = -42"),
        colliders=[aabb_gl(c) for c in colliders],
        triangles=sum(len(v) for v in geo.tris.values()),
    )
    with open(os.path.join(OUT_DIR, "kakariko_info.json"), "w") as f:
        json.dump(info, f, indent=2)
    # aceleasi AABB-uri intr-un format simplu, citit din C++ cu ifstream (fara parser JSON):
    # o cutie pe linie: nume minX minY minZ maxX maxY maxZ (coordonate OpenGL, metri)
    with open(os.path.join(OUT_DIR, "kakariko_colliders.txt"), "w") as f:
        for c in info["colliders"]:
            f.write(f"{c['name']} {' '.join(str(v) for v in c['min'])} {' '.join(str(v) for v in c['max'])}\n")

    cpp = ["// ---- generat de generate_kakariko.py (coordonate OpenGL) ----",
           f"const glm::vec3 WINDMILL_POSITION({wm[0]:.2f}f, {wm[1]:.2f}f, {wm[2]:.2f}f);",
           f"// directia spre piata: palele morii ar trebui sa fie cu fata spre ea",
           f"const glm::vec3 WINDMILL_FACE_DIR({to_plaza[0]:.4f}f, 0.0f, {to_plaza[2]:.4f}f);",
           "// yaw moara = atan2(FACE_DIR.x, FACE_DIR.z) - atan2(BLADES_AXIS.x, BLADES_AXIS.z)  (axa din windmill_info.txt)",
           f"const glm::vec3 LANTERN_POSITIONS[{len(lights)}] = {{"]
    cpp += [f"    glm::vec3({p[0]:.3f}f, {p[1]:.3f}f, {p[2]:.3f}f)," for p in info["lanterns"]]
    cpp += ["};", f"const glm::vec3 PINWHEEL_POSITIONS[{len(pinwheels)}] = {{"]
    cpp += [f"    glm::vec3({p[0]:.3f}f, {p[1]:.3f}f, {p[2]:.3f}f)," for p in info["pinwheels"]]
    cpp += ["};", "// pinwheel_blades.obj: axa de rotatie = (0, 0, 1) in GL (palele sunt cu fata spre +Z, spre intrare)",
            "const glm::vec3 CAMERA_SPAWN(0.0f, 1.7f, 46.0f);",
            f"// {len(colliders)} AABB-uri pentru coliziuni: vezi kakariko_info.json -> colliders"]
    txt = (f"Kakariko generat in {OUT_DIR}\nTriunghiuri: {info['triangles']}  (fete pe fisier: {counts})\n"
           f"Texturi: {len(textures)} materiale (diffuse {TEX}x{TEX} + specular 128x128)\n\n" + "\n".join(cpp) + "\n")
    with open(os.path.join(OUT_DIR, "kakariko_info.txt"), "w", encoding="utf-8") as f:
        f.write(txt)
    print(txt)

    if HAVE_BPY:
        build_blender_scene(textures)


main()
