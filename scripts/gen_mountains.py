# gen_mountains.py
# Genereaza un inel de munti in jurul satului, ca satul sa stea intr-o vale
# (fara munti, terenul plat se termina brusc la marginea lumii).
#
# Rulare (Python simplu, fara Blender si fara numpy), din radacina proiectului:
#   python scripts\gen_mountains.py
#
# Produce in Zelda_PG\models\mountains:
#   mountains.obj / .mtl     - inelul de munti, in coordonate OpenGL (Y in sus), 1 unitate = 1 m
#   mountains_diffuse.png    - textura pe altitudine: iarba jos, stanca la mijloc, zapada pe varfuri
#
# Cum e construit:
#   - o retea polara (unghi x raza); fiecare varf are inaltimea
#       h(r, theta) = profil(r) * amplitudine(theta) * creste(x, z)
#   - profil(r): 0 la marginea vaii (r = R_IN), urca pana la creasta, apoi coboara usor
#   - amplitudine(theta): suma de sinusuri cu frecvente intregi -> varfuri mai inalte si
#     mai joase de jur imprejur, iar inelul se inchide fara cusatura (periodic in theta)
#   - creste(x, z): zgomot "ridged" (1 - |2n - 1|), da muchii ascutite ca la munti
#   - coordonata de textura v = altitudinea relativa, u = unghiul (repetat de cateva ori)
# Varfurile sunt tinute sub ~18 grade deasupra orizontului (vazute din centru), ca soarele
# de la apus (~27 grade) sa ramana vizibil pe cer.

import math
import os
import random
import struct
import zlib

OUT_DIR = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Zelda_PG", "models", "mountains")
SEED = 11

R_IN = 66.0        # aici incepe panta (satul + padurea raman in interior: luminisul are raza 56)
R_PEAK = 118.0     # distanta la care muntii sunt cei mai inalti
R_OUT = 210.0      # dincolo de colturile terenului (120 x 120 m) -> nu se vede marginea lui
N_THETA = 288      # segmente pe circumferinta
N_R = 52           # inele pe raza
H_MIN, H_MAX = 20.0, 38.0   # amplitudinea varfurilor (m)
U_REPEAT = 10.0    # de cate ori se repeta textura pe circumferinta

random.seed(SEED)


# ------------------------------------------------------------------ zgomot
def smoothstep(e0, e1, x):
    t = min(max((x - e0) / (e1 - e0), 0.0), 1.0)
    return t * t * (3 - 2 * t)


class ValueNoise2D:
    """value noise pe o grila de 64 x 64, periodica (se repeta la fiecare 64 de celule)."""
    def __init__(self, n=64):
        self.n = n
        self.g = [[random.random() for _ in range(n)] for _ in range(n)]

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


noise = ValueNoise2D()


def ridged(x, z):
    """zgomot cu creste: 3 octave de (1 - |2n - 1|)^2, rezultat in [0, 1]"""
    total, amp, freq, norm = 0.0, 1.0, 1.0 / 28.0, 0.0
    for _ in range(3):
        n = 1.0 - abs(2.0 * noise(x * freq, z * freq) - 1.0)
        total += amp * n * n
        norm += amp
        amp *= 0.5
        freq *= 2.1
    return total / norm


# amplitudinea pe unghi: sinusuri cu frecvente intregi (inelul se inchide fara cusatura)
ANG_TERMS = [(k, random.uniform(0, 2 * math.pi), random.uniform(0.4, 1.0) / k ** 0.6) for k in range(1, 9)]
ANG_NORM = sum(w for _, _, w in ANG_TERMS)


def amplitude(theta):
    s = sum(w * math.sin(k * theta + ph) for k, ph, w in ANG_TERMS) / ANG_NORM   # [-1, 1]
    return H_MIN + (H_MAX - H_MIN) * (0.5 + 0.5 * s)


def profile(r):
    rise = smoothstep(R_IN, R_PEAK, r)
    fall = 1.0 - 0.55 * smoothstep(R_PEAK + 25.0, R_OUT, r)
    return rise ** 1.4 * fall


def height(r, theta):
    x, z = r * math.cos(theta), r * math.sin(theta)
    return profile(r) * amplitude(theta) * (0.55 + 0.45 * ridged(x, z))


# ------------------------------------------------------------------ geometrie
def build_mesh():
    # razele inelelor: mai dese aproape de vale (acolo se vede detaliul)
    radii = [R_IN + (R_OUT - R_IN) * (i / (N_R - 1)) ** 1.6 for i in range(N_R)]
    verts, uvs = [], []
    for i, r in enumerate(radii):
        for j in range(N_THETA + 1):           # +1: coloana dublata pentru u = U_REPEAT (cusatura UV)
            th = 2 * math.pi * j / N_THETA
            h = height(r, th) if j < N_THETA else height(r, 0.0)
            verts.append((r * math.cos(th), h, r * math.sin(th)))
            v = min(max(h / H_MAX, 0.01), 0.99)
            uvs.append((U_REPEAT * j / N_THETA, v))

    W = N_THETA + 1
    tris = []
    for i in range(N_R - 1):
        for j in range(N_THETA):
            a, b = i * W + j, i * W + j + 1
            c, d = (i + 1) * W + j + 1, (i + 1) * W + j
            for t in ((a, b, c), (a, c, d)):
                # ordinea varfurilor: CCW vazut de sus (normala cu y > 0), altfel e eliminat de culling
                p0, p1, p2 = verts[t[0]], verts[t[1]], verts[t[2]]
                ux, uy, uz = p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2]
                vx, vy, vz = p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2]
                ny = uz * vx - ux * vz
                tris.append(t if ny > 0 else (t[0], t[2], t[1]))

    # normale netede: suma normalelor fetelor vecine (ponderate cu aria), apoi normalizare
    normals = [[0.0, 0.0, 0.0] for _ in verts]
    for t in tris:
        p0, p1, p2 = verts[t[0]], verts[t[1]], verts[t[2]]
        u = (p1[0] - p0[0], p1[1] - p0[1], p1[2] - p0[2])
        v = (p2[0] - p0[0], p2[1] - p0[1], p2[2] - p0[2])
        n = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
        for k in t:
            normals[k][0] += n[0]; normals[k][1] += n[1]; normals[k][2] += n[2]
    # varfurile de pe cusatura (j = 0 si j = N_THETA) sunt in acelasi loc: aceeasi normala
    for i in range(N_R):
        a, b = i * W, i * W + N_THETA
        s = [normals[a][k] + normals[b][k] for k in range(3)]
        normals[a] = list(s); normals[b] = list(s)
    for n in normals:
        l = math.sqrt(n[0] ** 2 + n[1] ** 2 + n[2] ** 2) or 1.0
        n[0] /= l; n[1] /= l; n[2] /= l
    return verts, uvs, normals, tris


def write_obj(path, verts, uvs, normals, tris):
    lines = ["# inel de munti - generat de scripts/gen_mountains.py", "mtllib mountains.mtl", "o mountains"]
    lines += [f"v {x:.3f} {y:.3f} {z:.3f}" for x, y, z in verts]
    lines += [f"vt {u:.4f} {v:.4f}" for u, v in uvs]
    lines += [f"vn {x:.4f} {y:.4f} {z:.4f}" for x, y, z in normals]
    lines.append("usemtl mountain")
    lines += ["f " + " ".join(f"{k + 1}/{k + 1}/{k + 1}" for k in t) for t in tris]
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")


def write_mtl(path):
    with open(path, "w") as f:
        f.write("# material pentru mountains.obj\n"
                "newmtl mountain\nKa 1.0 1.0 1.0\nKd 1.0 1.0 1.0\nKs 0.05 0.05 0.05\nNs 8\nd 1.0\nillum 2\n"
                "map_Kd mountains_diffuse.png\n")


# ------------------------------------------------------------------ textura
def write_png(path, w, h, rows):
    def chunk(tag, data):
        return struct.pack(">I", len(data)) + tag + data + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF)
    raw = b"".join(b"\x00" + r for r in rows)
    with open(path, "wb") as f:
        f.write(b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
                + chunk(b"IDAT", zlib.compress(raw, 9)) + chunk(b"IEND", b""))


def make_texture(path, w=256, h=512):
    """randul de sus = varful muntelui (v = 1): Model3D intoarce imaginea la incarcare.
    In u textura e periodica (zgomotul are perioada 64 = w / 4 pixeli * ...), deci se repeta
    fara cusatura de-a lungul inelului."""
    tex_noise = ValueNoise2D(32)
    grass, grass2 = (58, 84, 34), (86, 110, 46)          # culori sRGB
    rock, rock2 = (92, 84, 76), (132, 124, 112)
    snow = (232, 236, 242)
    rows = []
    for y in range(h):
        v = 1.0 - y / (h - 1)                            # altitudinea relativa
        row = bytearray()
        for x in range(w):
            # zgomot periodic pe orizontala: perioada 32 celule = w pixeli
            n = 0.6 * tex_noise(x * 32 / w, y * 32 / w) + 0.4 * tex_noise(x * 128 / w, y * 128 / w)
            vv = v + (n - 0.5) * 0.12                   # granite neregulate intre zone
            g = [a + (b - a) * n for a, b in zip(grass, grass2)]
            r = [a + (b - a) * n for a, b in zip(rock, rock2)]
            t_rock = smoothstep(0.25, 0.45, vv)
            t_snow = smoothstep(0.78, 0.86, vv)
            c = [gg + (rr - gg) * t_rock for gg, rr in zip(g, r)]
            c = [cc + (ss - cc) * t_snow for cc, ss in zip(c, snow)]
            row += bytes(int(min(max(cc + (random.random() - 0.5) * 10, 0), 255)) for cc in c)
        rows.append(bytes(row))
    write_png(path, w, h, rows)


if __name__ == "__main__":
    os.makedirs(OUT_DIR, exist_ok=True)
    verts, uvs, normals, tris = build_mesh()
    write_obj(os.path.join(OUT_DIR, "mountains.obj"), verts, uvs, normals, tris)
    write_mtl(os.path.join(OUT_DIR, "mountains.mtl"))
    make_texture(os.path.join(OUT_DIR, "mountains_diffuse.png"))
    top = max(v[1] for v in verts)
    print(f"mountains.obj: {len(verts)} varfuri, {len(tris)} triunghiuri, inaltime maxima {top:.1f} m")
