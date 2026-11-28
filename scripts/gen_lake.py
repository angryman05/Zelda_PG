# gen_lake.py
# Genereaza malul lacului (Python simplu, fara Blender):
#   python scripts\gen_lake.py
#
# Produce in Zelda_PG\models\lake (coordonate locale: centrul lacului in origine, Y in sus):
#   lake_rim.obj / .mtl   - o fasie de pamant pe marginea apei + un inel de pietre neregulate
#   rock.png, dirt.png    - copiate din models\kakariko (aceleasi texturi ca in sat)
#
# Apa propriu-zisa e modelul "water waves" (models\water\water_main.obj), taiat in shader
# la un cerc de raza LAKE_RADIUS (discard), deci malul trebuie sa acopere exact cercul.

import math
import os
import random
import shutil

HERE = os.path.dirname(os.path.abspath(__file__))
MODELS = os.path.join(HERE, "..", "Zelda_PG", "models")
OUT_DIR = os.path.join(MODELS, "lake")
LAKE_RADIUS = 6.0          # trebuie sa fie egal cu LAKE_RADIUS din main.cpp
SEED = 4


def write_obj(path, groups):
    """groups: lista de (nume, material, triunghiuri); triunghi = ((p,n,uv) x 3)"""
    lines = ["# generat de scripts/gen_lake.py", "mtllib lake_rim.mtl"]
    vi = 1
    for name, mat, tris in groups:
        lines += [f"o {name}", f"usemtl {mat}"]
        for tri in tris:
            for p, n, uv in tri:
                lines.append(f"v {p[0]:.4f} {p[1]:.4f} {p[2]:.4f}")
                lines.append(f"vt {uv[0]:.4f} {uv[1]:.4f}")
                lines.append(f"vn {n[0]:.4f} {n[1]:.4f} {n[2]:.4f}")
            lines.append(f"f {vi}/{vi}/{vi} {vi + 1}/{vi + 1}/{vi + 1} {vi + 2}/{vi + 2}/{vi + 2}")
            vi += 3
    with open(path, "w") as f:
        f.write("\n".join(lines) + "\n")


def shore(seg=72, r0=LAKE_RADIUS - 0.4, r1=LAKE_RADIUS + 1.2, y=0.03):
    """inel plat de pamant intre r0 si r1 (sub pietre), normala in sus; ordinea CCW vazut de sus"""
    tris = []
    up = (0.0, 1.0, 0.0)
    for i in range(seg):
        a0, a1 = 2 * math.pi * i / seg, 2 * math.pi * (i + 1) / seg
        p = [(r0 * math.cos(a0), y, r0 * math.sin(a0)), (r1 * math.cos(a0), y, r1 * math.sin(a0)),
             (r1 * math.cos(a1), y, r1 * math.sin(a1)), (r0 * math.cos(a1), y, r0 * math.sin(a1))]
        uv = [(q[0] / 2.5, q[2] / 2.5) for q in p]
        # (a0,r0) -> (a0,r1) -> (a1,r1) e in sens orar vazut de sus (unghiul creste spre +Z):
        # inversam ordinea ca fata sa fie spre +Y
        tris.append(((p[0], up, uv[0]), (p[2], up, uv[2]), (p[1], up, uv[1])))
        tris.append(((p[0], up, uv[0]), (p[3], up, uv[3]), (p[2], up, uv[2])))
    return tris


def stone(cx, cz, rad, height, rng, nu=7, nv=4):
    """piatra = jumatate de sfera deformata, turtita, cu baza putin sub sol"""
    tris = []
    jit = {(i, j): rng.uniform(0.8, 1.15) for i in range(nu) for j in range(nv + 1)}
    def pt(i, j):
        th, ph = 2 * math.pi * (i % nu) / nu, (math.pi / 2) * j / nv     # ph: 0 = varf, pi/2 = baza
        k = jit[(i % nu, j)] if j < nv else 1.0
        d = (math.sin(ph) * math.cos(th), math.cos(ph), math.sin(ph) * math.sin(th))
        p = (cx + d[0] * rad * k, d[1] * height * k - 0.05, cz + d[2] * rad * k)
        return p, d, ((i % nu) / nu, j / nv)
    for i in range(nu):
        for j in range(nv):
            a, b, c, d = pt(i, j), pt(i + 1, j), pt(i + 1, j + 1), pt(i, j + 1)
            # fata trebuie sa fie CCW vazuta din afara: normala fetei (produsul vectorial)
            # trebuie sa aiba acelasi sens ca directia de la un punct din interiorul
            # pietrei (centrul, putin sub sol) spre triunghi; altfel inversam ordinea
            inside = (cx, -0.5, cz)
            for t in ((a, b, c), (a, c, d)):
                p0, p1, p2 = t[0][0], t[1][0], t[2][0]
                u = [p1[k] - p0[k] for k in range(3)]
                v = [p2[k] - p0[k] for k in range(3)]
                fn = (u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0])
                out = [p0[k] - inside[k] for k in range(3)]
                if fn[0] * out[0] + fn[1] * out[1] + fn[2] * out[2] < 0:
                    t = (t[0], t[2], t[1])
                tris.append(t)
    return tris


if __name__ == "__main__":
    os.makedirs(OUT_DIR, exist_ok=True)
    rng = random.Random(SEED)
    shutil.copy(os.path.join(MODELS, "kakariko", "rock_diffuse.png"), os.path.join(OUT_DIR, "rock.png"))
    shutil.copy(os.path.join(MODELS, "kakariko", "dirt_diffuse.png"), os.path.join(OUT_DIR, "dirt.png"))

    stones = []
    n = 30
    for i in range(n):
        a = 2 * math.pi * (i + rng.uniform(-0.3, 0.3)) / n
        r = LAKE_RADIUS + rng.uniform(-0.05, 0.25)
        stones += stone(r * math.cos(a), r * math.sin(a), rng.uniform(0.45, 0.75), rng.uniform(0.25, 0.5), rng)

    write_obj(os.path.join(OUT_DIR, "lake_rim.obj"), [("shore", "dirt", shore()), ("stones", "rock", stones)])
    with open(os.path.join(OUT_DIR, "lake_rim.mtl"), "w") as f:
        f.write("newmtl dirt\nKa 1 1 1\nKd 1 1 1\nKs 0.03 0.03 0.03\nNs 8\nd 1\nillum 2\nmap_Kd dirt.png\n\n"
                "newmtl rock\nKa 1 1 1\nKd 1 1 1\nKs 0.15 0.15 0.15\nNs 24\nd 1\nillum 2\nmap_Kd rock.png\n")
    print(f"lake_rim.obj: {n} pietre, raza {LAKE_RADIUS} m")
