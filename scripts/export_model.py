# export_model.py
# Script generic: importa un model glTF (Sketchfab), il aduce la scara reala, il asaza
# (pe sol sau centrat in origine) si il exporta ca OBJ + MTL + texturi pentru OpenGL.
# Scrie si <nume>_info.txt cu lista de mesh-uri, dimensiuni si materiale.
#
# Rulare: Blender -> Scripting -> New -> lipesti -> modifici MODELS daca e nevoie -> Run Script
# Exporta toate modelele din lista MODELS, unul dupa altul.

import bpy
import os
import shutil
import traceback
import numpy as np

PROJECT_MODELS = r"C:\Facultate\An3sem1\PG\proiect\Zelda_PG\Zelda_PG\models"

# Verifica numele folderelor din D:\Modele 3D\ si corecteaza "src" daca difera.
#   height : inaltimea finala in metri
#   anchor : "ground" = talpile pe y = 0, centrat in XZ;  "center" = centrul modelului in origine
#   split  : optional, {"sufix": ["cuvant din numele mesh-ului", ...]} -> OBJ-uri separate
#            pentru parti animate; restul mesh-urilor merg in <nume>.obj
MODELS = [
    # "Courage" (Object_3) e transparent in glTF (alpha 0) -> OBJ separat, nu se incarca in OpenGL
    dict(name="link", src=r"D:\Modele 3D\ocarina_of_time_link\scene.gltf",
         height=1.75, anchor="ground", split={"courage": ["Object_3"]}),
    # aripile separate de corp (sfera), cate un OBJ pe parte, ca sa bata in sensuri opuse
    dict(name="navi", src=r"D:\Modele 3D\navi_fairy_of_link__zelda\scene.gltf",
         height=0.30, anchor="center",
         split={"wing_left": ["Cube.001", "Cube.002"], "wing_right": ["Cube_0", "Cube.003"]}),
]


def clear_scene():
    # fara read_factory_settings: rupe contextul cand rulezi din editorul Blender
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.materials, bpy.data.images, bpy.data.armatures):
        for block in list(coll):
            if block.users == 0:
                coll.remove(block)


def world_points(obj):
    deps = bpy.context.evaluated_depsgraph_get()
    ob_eval = obj.evaluated_get(deps)
    me = ob_eval.to_mesh()
    mw = ob_eval.matrix_world
    pts = np.array([tuple(mw @ v.co) for v in me.vertices]) if len(me.vertices) else np.zeros((0, 3))
    ob_eval.to_mesh_clear()
    return pts


def export_objs(objs, path):
    for o in bpy.data.objects:
        o.select_set(False)
    for o in objs:
        o.hide_set(False)
        o.select_set(True)
    bpy.context.view_layer.objects.active = objs[0]
    common = dict(filepath=path, export_selected_objects=True, apply_modifiers=True,
                  export_uv=True, export_normals=True, export_materials=True,
                  export_triangulated_mesh=True)
    last_err = None
    for fwd, up in (('NEGATIVE_Z', 'Y'), ('NEGATIVE_Z_FORWARD', 'Y_UP')):
        try:
            bpy.ops.wm.obj_export(forward_axis=fwd, up_axis=up, **common)
            return
        except (TypeError, ValueError) as ex:
            last_err = ex
    raise RuntimeError(f"Exportul OBJ a esuat: {last_err}")


def is_number(s):
    try:
        float(s)
        return True
    except ValueError:
        return False


def fix_tex_line(line):
    """'map_Kd -bm 1.0 D:/Modele 3D/x/tex.png' -> 'map_Kd -bm 1.0 tex.png'.
    Calea poate contine spatii ("Modele 3D"), deci nu e doar ultimul cuvant:
    sarim cuvantul cheie si optiunile (-bm 1.0, -s 1 1 1 ...), restul e calea."""
    parts = line.strip().split()
    i = 1
    while i < len(parts) and parts[i].startswith("-"):
        i += 1
        while i < len(parts) and is_number(parts[i]):
            i += 1
    path = " ".join(parts[i:]).replace("\\", "/")
    return " ".join(parts[:i] + [os.path.basename(path)]) + "\n"


def fix_mtl(mtl_path):
    """In .mtl lasam doar numele fisierelor de textura (cai relative fata de folderul modelului)."""
    if not os.path.isfile(mtl_path):
        return
    out = []
    with open(mtl_path, encoding="utf-8") as f:
        for line in f:
            parts = line.strip().split()
            if parts and (parts[0].startswith("map_") or parts[0] in ("bump", "disp", "refl")):
                line = fix_tex_line(line)
            out.append(line)
    with open(mtl_path, "w", encoding="utf-8") as f:
        f.writelines(out)


def to_gl(v):
    # forward -Z, up Y: Blender (x, y, z) -> OpenGL (x, z, -y)
    return (v[0], v[2], -v[1])


def process(cfg):
    name, src = cfg["name"], cfg["src"]
    out_dir = os.path.join(PROJECT_MODELS, name)
    os.makedirs(out_dir, exist_ok=True)

    clear_scene()
    try:
        bpy.ops.import_scene.gltf(filepath=src, import_pack_images=False)
    except TypeError:
        bpy.ops.import_scene.gltf(filepath=src)

    meshes = [o for o in bpy.data.objects if o.type == 'MESH']
    if not meshes:
        raise RuntimeError("Modelul nu contine niciun mesh")
    roots = [o for o in bpy.data.objects if o.parent is None]

    pts = np.vstack([world_points(o) for o in meshes])
    mn, mx = pts.min(axis=0), pts.max(axis=0)
    scale = cfg["height"] / (mx[2] - mn[2])
    cx, cy, cz = (mn + mx) / 2

    root = bpy.data.objects.new("EXPORT_ROOT", None)
    bpy.context.scene.collection.objects.link(root)
    for r in roots:
        r.parent = root
    root.scale = (scale, scale, scale)
    if cfg["anchor"] == "ground":
        root.location = (-cx * scale, -cy * scale, -mn[2] * scale)
    else:
        root.location = (-cx * scale, -cy * scale, -cz * scale)
    bpy.context.view_layer.update()

    # impartire pe parti (pentru animatii), daca e ceruta
    groups = {}
    rest = list(meshes)
    for suffix, keys in cfg.get("split", {}).items():
        sel = [o for o in rest if any(k.lower() in o.name.lower() for k in keys)]
        if sel:
            groups[f"{name}_{suffix}"] = sel
            rest = [o for o in rest if o not in sel]
    if rest:
        groups[name] = rest

    lines = [f"Model: {src}", f"Scara: {scale:.4f}  inaltime finala: {cfg['height']} m  ancorare: {cfg['anchor']}", ""]
    for fname, objs in groups.items():
        export_objs(objs, os.path.join(out_dir, fname + ".obj"))
        fix_mtl(os.path.join(out_dir, fname + ".mtl"))
        lines.append(f"{fname}.obj:")
        for o in objs:
            p = world_points(o)
            pmn, pmx = p.min(axis=0), p.max(axis=0)
            c = to_gl((pmn + pmx) / 2)
            mats = [s.material.name for s in o.material_slots if s.material]
            lines.append(f"  {o.name} | varfuri {len(p)} | centru GL ({c[0]:.3f}, {c[1]:.3f}, {c[2]:.3f})"
                         f" | marime {pmx[0]-pmn[0]:.3f} x {pmx[1]-pmn[1]:.3f} x {pmx[2]-pmn[2]:.3f}"
                         f" | materiale: {', '.join(mats) or '-'}")
        lines.append("")

    lines.append("Materiale si texturi:")
    for mat in bpy.data.materials:
        if not mat.users:
            continue
        texs = []
        if mat.use_nodes:
            for n in mat.node_tree.nodes:
                if n.type == 'TEX_IMAGE' and n.image:
                    targets = [l.to_socket.name for o in n.outputs for l in o.links]
                    texs.append(f"{n.image.name} -> {', '.join(targets) or '?'}")
        alpha = getattr(mat, "blend_method", "OPAQUE")
        lines.append(f"  {mat.name} [{alpha}]: {'; '.join(texs) or '(fara texturi)'}")

    copied = 0
    for img in bpy.data.images:
        s = bpy.path.abspath(img.filepath)
        if s and os.path.isfile(s):
            shutil.copy2(s, os.path.join(out_dir, os.path.basename(s)))
            copied += 1
    lines.append(f"\nTexturi copiate: {copied}")

    info = "\n".join(lines)
    with open(os.path.join(out_dir, f"{name}_info.txt"), "w", encoding="utf-8") as f:
        f.write(info)
    return info


log = []
for cfg in MODELS:
    try:
        log.append(f"===== {cfg['name']} =====\n" + process(cfg))
    except Exception:
        log.append(f"===== {cfg['name']} : EROARE =====\n" + traceback.format_exc())

msg = "\n\n".join(log)
print(msg)
os.makedirs(PROJECT_MODELS, exist_ok=True)
with open(os.path.join(PROJECT_MODELS, "export_log.txt"), "w", encoding="utf-8") as f:
    f.write(msg)
