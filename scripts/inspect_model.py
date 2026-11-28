# inspect_model.py
# Importa un model glTF si scrie un raport (obiecte, dimensiuni, materiale, texturi)
# intr-un fisier raport.txt langa model.
#
# Rulare din linia de comanda (fara sa deschizi Blender):
#   "C:\Program Files\Blender Foundation\Blender 4.2\blender.exe" --background --python inspect_model.py -- "D:\Modele 3D\windmill_game_ready\scene.gltf"
# Sau din Blender: tab-ul Scripting -> New -> lipesti codul -> Run Script (foloseste calea implicita de mai jos).

import bpy
import os
import sys
from mathutils import Vector

DEFAULT_PATH = r"D:\Modele 3D\windmill_game_ready\scene.gltf"

argv = sys.argv
path = argv[argv.index("--") + 1] if "--" in argv and len(argv) > argv.index("--") + 1 else DEFAULT_PATH

# scena goala: stergem obiectele existente (cubul, camera, lumina, importuri anterioare).
# NU folosim read_factory_settings: rulat din editorul de text al Blender, distruge
# fereastra curenta si importul glTF crapa (context.window devine None).
for o in list(bpy.data.objects):
    bpy.data.objects.remove(o, do_unlink=True)
for coll in (bpy.data.meshes, bpy.data.materials, bpy.data.images, bpy.data.armatures):
    for block in list(coll):
        if block.users == 0:
            coll.remove(block)

try:
    bpy.ops.import_scene.gltf(filepath=path, import_pack_images=False)
except TypeError:
    bpy.ops.import_scene.gltf(filepath=path)

lines = []
lines.append(f"Model: {path}")
lines.append(f"Blender: {bpy.app.version_string}")
lines.append("")

# bounding box global pentru toate mesh-urile
mins = Vector((1e18, 1e18, 1e18))
maxs = Vector((-1e18, -1e18, -1e18))

lines.append("=== OBIECTE ===")
for obj in bpy.data.objects:
    parent = obj.parent.name if obj.parent else "-"
    loc = obj.matrix_world.translation
    line = f"[{obj.type}] {obj.name} | parinte: {parent} | pozitie: ({loc.x:.3f}, {loc.y:.3f}, {loc.z:.3f})"
    if obj.type == 'MESH':
        corners = [obj.matrix_world @ Vector(c) for c in obj.bound_box]
        omin = Vector((min(c.x for c in corners), min(c.y for c in corners), min(c.z for c in corners)))
        omax = Vector((max(c.x for c in corners), max(c.y for c in corners), max(c.z for c in corners)))
        size = omax - omin
        for i in range(3):
            mins[i] = min(mins[i], omin[i])
            maxs[i] = max(maxs[i], omax[i])
        mats = [s.material.name for s in obj.material_slots if s.material]
        line += (f"\n    varfuri: {len(obj.data.vertices)}, fete: {len(obj.data.polygons)}"
                 f"\n    marime (lume): {size.x:.3f} x {size.y:.3f} x {size.z:.3f}"
                 f"\n    centru: ({(omin.x+omax.x)/2:.3f}, {(omin.y+omax.y)/2:.3f}, {(omin.z+omax.z)/2:.3f})"
                 f"\n    materiale: {', '.join(mats) if mats else '-'}")
        # bucati separate (loose parts) - palele morii pot fi o bucata separata
        try:
            import bmesh
            bm = bmesh.new()
            bm.from_mesh(obj.data)
            bm.verts.ensure_lookup_table()
            seen = set()
            parts = 0
            for v in bm.verts:
                if v.index in seen:
                    continue
                parts += 1
                stack = [v]
                seen.add(v.index)
                while stack:
                    cur = stack.pop()
                    for e in cur.link_edges:
                        o = e.other_vert(cur)
                        if o.index not in seen:
                            seen.add(o.index)
                            stack.append(o)
            bm.free()
            line += f"\n    bucati separate (loose parts): {parts}"
        except Exception as ex:
            line += f"\n    bucati separate: eroare {ex}"
    lines.append(line)

lines.append("")
if mins.x < 1e17:
    total = maxs - mins
    lines.append(f"=== MARIME TOTALA (lume, unitati Blender) ===")
    lines.append(f"{total.x:.3f} x {total.y:.3f} x {total.z:.3f}  (min {tuple(round(v,3) for v in mins)}, max {tuple(round(v,3) for v in maxs)})")
lines.append("")

lines.append("=== MATERIALE SI TEXTURI ===")
for mat in bpy.data.materials:
    texs = []
    if mat.use_nodes:
        for n in mat.node_tree.nodes:
            if n.type == 'TEX_IMAGE' and n.image:
                # catre ce intrare a shaderului merge textura (Base Color, Normal, Roughness...)
                targets = [l.to_socket.name for out in n.outputs for l in out.links]
                texs.append(f"{n.image.name} -> {', '.join(targets) if targets else '?'}")
    lines.append(f"{mat.name}: {'; '.join(texs) if texs else '(fara texturi)'}")
lines.append("")

lines.append("=== IMAGINI ===")
for img in bpy.data.images:
    lines.append(f"{img.name} | {img.filepath} | {img.size[0]}x{img.size[1]}")

report = "\n".join(lines)
print(report)

out_path = os.path.join(os.path.dirname(path), "raport.txt")
with open(out_path, "w", encoding="utf-8") as f:
    f.write(report)
print(f"\nRaport scris in: {out_path}")
