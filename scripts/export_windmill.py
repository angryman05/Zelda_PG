# export_windmill.py
# Importa moara (glTF de pe Sketchfab), o aduce la scara reala, o asaza pe sol (y = 0),
# o centreaza in origine si exporta doua OBJ-uri pentru OpenGL:
#   windmill_body.obj   - casa, turnul, inelul (statice)
#   windmill_blades.obj - palele (se rotesc in OpenGL)
# Calculeaza si pivotul + axa de rotatie a palelor, in coordonate OpenGL,
# si le scrie in windmill_info.txt (gata de copiat in C++).
#
# Rulare: Blender -> tab Scripting -> New -> lipesti -> Run Script
# sau:    blender.exe --background --python export_windmill.py

import bpy
import os
import shutil
import numpy as np
from mathutils import Vector

# ------------------------------------------------------------------ setari
# folderul cu modelele descarcate (variabila de mediu ZELDA_MODELS_SRC, ca in export_model.py)
SOURCE_DIR = os.environ.get("ZELDA_MODELS_SRC", r"D:\Modele 3D")
SRC_GLTF = os.path.join(SOURCE_DIR, "windmill_game_ready", "scene.gltf")
if "__file__" in globals() and os.path.isdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Zelda_PG")):
    OUT_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Zelda_PG", "models", "windmill"))
else:   # rulat din editorul de text al Blender (fara __file__)
    OUT_DIR = r"C:\Facultate\An3sem1\PG\proiect\Zelda_PG\Zelda_PG\models\windmill"
TARGET_HEIGHT = 12.0          # inaltimea morii in metri (1 unitate OpenGL = 1 m)
BLADES_KEY = "polySurface142"  # mesh-ul palelor (din raport: 86 bucati, sus pe moara)
# --------------------------------------------------------------------------

import traceback


def main():
    os.makedirs(OUT_DIR, exist_ok=True)

    # 1. scena goala (fara read_factory_settings: rupe contextul cand rulezi din Blender)
    for o in list(bpy.data.objects):
        bpy.data.objects.remove(o, do_unlink=True)
    for coll in (bpy.data.meshes, bpy.data.materials, bpy.data.images, bpy.data.armatures):
        for block in list(coll):
            if block.users == 0:
                coll.remove(block)

    try:
        bpy.ops.import_scene.gltf(filepath=SRC_GLTF, import_pack_images=False)
    except TypeError:
        bpy.ops.import_scene.gltf(filepath=SRC_GLTF)

    meshes = [o for o in bpy.data.objects if o.type == 'MESH']
    roots = [o for o in bpy.data.objects if o.parent is None]


    def world_points(obj):
        """Varfurile mesh-ului dupa toate transformarile (inclusiv armatura), in coordonate lume."""
        deps = bpy.context.evaluated_depsgraph_get()
        ob_eval = obj.evaluated_get(deps)
        me = ob_eval.to_mesh()
        mw = ob_eval.matrix_world
        pts = np.array([tuple(mw @ v.co) for v in me.vertices])
        ob_eval.to_mesh_clear()
        return pts


    # 2. bounding box total -> scara si deplasare
    all_pts = np.vstack([world_points(o) for o in meshes])
    mn, mx = all_pts.min(axis=0), all_pts.max(axis=0)
    height = mx[2] - mn[2]           # in Blender, Z e "sus"
    scale = TARGET_HEIGHT / height
    cx, cy = (mn[0] + mx[0]) / 2, (mn[1] + mx[1]) / 2

    # un empty parinte peste tot modelul: scaleaza si muta fara sa atingem geometria
    root = bpy.data.objects.new("EXPORT_ROOT", None)
    bpy.context.scene.collection.objects.link(root)
    for r in roots:
        r.parent = root
    root.scale = (scale, scale, scale)
    root.location = (-cx * scale, -cy * scale, -mn[2] * scale)
    bpy.context.view_layer.update()

    # 3. pivotul si axa palelor (PCA): palele stau intr-un plan, axa de rotatie e normala
    #    planului (directia cu varianta minima). Centroidul unor pale simetrice e pe axa,
    #    iar orice punct de pe axa e un pivot valid.
    blades = [o for o in meshes if BLADES_KEY in o.name]
    body = [o for o in meshes if o not in blades]
    if not blades:
        raise RuntimeError(f"Nu gasesc mesh-ul palelor ('{BLADES_KEY}')")

    bp = np.vstack([world_points(o) for o in blades])
    centroid = bp.mean(axis=0)
    cov = np.cov((bp - centroid).T)
    evals, evecs = np.linalg.eigh(cov)      # sortate crescator
    axis = evecs[:, 0]
    if axis[1] > 0:                          # orientare consecventa
        axis = -axis
    symmetry = evals[1] / evals[2]           # ~1 daca palele sunt simetrice in X


    def to_gl(v):
        # export cu forward -Z, up Y: Blender (x, y, z) -> OpenGL (x, z, -y)
        return (v[0], v[2], -v[1])


    pivot_gl = to_gl(centroid)
    axis_gl = to_gl(axis)

    # 4. export OBJ
    def export(objs, name):
        for o in bpy.data.objects:
            o.select_set(False)
        for o in objs:
            o.select_set(True)
        bpy.context.view_layer.objects.active = objs[0]
        path = os.path.join(OUT_DIR, name)
        common = dict(
            filepath=path,
            export_selected_objects=True,
            apply_modifiers=True,
            export_uv=True,
            export_normals=True,
            export_materials=True,
            export_triangulated_mesh=True,
        )
        # numele axelor difera intre versiunile de Blender (3.2/3.3 vs 3.4+)
        last_err = None
        for fwd, up in (('NEGATIVE_Z', 'Y'), ('NEGATIVE_Z_FORWARD', 'Y_UP')):
            try:
                bpy.ops.wm.obj_export(forward_axis=fwd, up_axis=up, **common)
                return path
            except (TypeError, ValueError) as ex:
                last_err = ex
        raise RuntimeError(f"Exportul OBJ a esuat: {last_err}")


    body_path = export(body, "windmill_body.obj")
    blades_path = export(blades, "windmill_blades.obj")

    # 5. texturile langa OBJ, iar in .mtl raman doar numele fisierelor (cai relative)
    for img in bpy.data.images:
        src = bpy.path.abspath(img.filepath)
        if src and os.path.isfile(src):
            shutil.copy2(src, os.path.join(OUT_DIR, os.path.basename(src)))

    for objpath in (body_path, blades_path):
        mtl = os.path.splitext(objpath)[0] + ".mtl"
        if not os.path.isfile(mtl):
            continue
        out = []
        with open(mtl, encoding="utf-8") as f:
            for line in f:
                parts = line.strip().split()
                if parts and (parts[0].startswith("map_") or parts[0] in ("bump", "disp", "refl")):
                    # pastreaza optiunile (-bm 1.0 etc.), inlocuieste calea cu numele fisierului.
                    # Calea poate contine spatii ("Modele 3D"), deci nu e doar ultimul cuvant:
                    # sarim cuvantul cheie si optiunile, tot restul e calea.
                    i = 1
                    while i < len(parts) and parts[i].startswith("-"):
                        i += 1
                        while i < len(parts) and parts[i].replace(".", "", 1).lstrip("-").isdigit():
                            i += 1
                    path = " ".join(parts[i:]).replace("\\", "/")
                    line = " ".join(parts[:i] + [os.path.basename(path)]) + "\n"
                out.append(line)
        with open(mtl, "w", encoding="utf-8") as f:
            f.writelines(out)

    # 6. raport + cod C++
    info = f"""Moara exportata in: {OUT_DIR}
    Scara aplicata: {scale:.3f}  (inaltime finala {TARGET_HEIGHT} m)
    Corp:  {', '.join(o.name for o in body)}
    Pale:  {', '.join(o.name for o in blades)}
    Simetrie pale (1.0 = perfect simetric in X): {symmetry:.2f}

    Pivot pale (OpenGL): ({pivot_gl[0]:.4f}, {pivot_gl[1]:.4f}, {pivot_gl[2]:.4f})
    Axa rotatie (OpenGL): ({axis_gl[0]:.4f}, {axis_gl[1]:.4f}, {axis_gl[2]:.4f})

    // ---- C++ ----
    const glm::vec3 WINDMILL_BLADES_PIVOT({pivot_gl[0]:.4f}f, {pivot_gl[1]:.4f}f, {pivot_gl[2]:.4f}f);
    const glm::vec3 WINDMILL_BLADES_AXIS({axis_gl[0]:.4f}f, {axis_gl[1]:.4f}f, {axis_gl[2]:.4f}f);

    // modelul palelor, relativ la modelul morii (windmillModel = pozitia morii in scena):
    glm::mat4 bladesModel = windmillModel
        * glm::translate(glm::mat4(1.0f), WINDMILL_BLADES_PIVOT)
        * glm::rotate(glm::mat4(1.0f), bladesAngle, WINDMILL_BLADES_AXIS)
        * glm::translate(glm::mat4(1.0f), -WINDMILL_BLADES_PIVOT);
    """
    print(info)
    with open(os.path.join(OUT_DIR, "windmill_info.txt"), "w", encoding="utf-8") as f:
        f.write(info)


LOG_PATHS = [os.path.join(OUT_DIR, "export_log.txt"),
             os.path.join(os.path.dirname(SRC_GLTF), "export_log.txt")]
try:
    main()
    msg = "OK - vezi windmill_info.txt in " + OUT_DIR
except Exception:
    msg = "EROARE:\n" + traceback.format_exc()
print(msg)
for p in LOG_PATHS:
    try:
        os.makedirs(os.path.dirname(p), exist_ok=True)
        with open(p, "w", encoding="utf-8") as f:
            f.write(msg)
    except Exception:
        pass
