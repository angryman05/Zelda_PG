# Surse modele 3D

Toate modelele externe sunt descărcate de pe Sketchfab (glTF), importate în Blender și reexportate ca OBJ cu `scripts/export_model.py` (sau `scripts/export_windmill.py` pentru moară).

| Model | Folder în proiect | Autor | Sursă | Licență |
|---|---|---|---|---|
| Ocarina of Time Link | `models/link/` | projectmgame | https://sketchfab.com/3d-models/ocarina-of-time-link-c62717add333410987482d44959e56c7 | CC-BY-4.0 |
| Navi Fairy of Link \| Zelda | `models/navi/` | darkewne | https://sketchfab.com/3d-models/navi-fairy-of-link-zelda-724f7dbdbc8440edb7cfddb1abfd0a71 | CC-BY-4.0 |
| Windmill (game ready) | `models/windmill/` | LamedeFeu | https://sketchfab.com/3d-models/windmill-game-ready-6a006afce57a447baa60c7a6791f0086 | CC-BY-NC-SA-4.0 |
| Makar | `models/makar/` | Funnycom | https://sketchfab.com/3d-models/makar-dba9a25ed2a64ed7af7a68c915b3a552 | CC-BY-4.0 |
| Updated Sanae Kochiya (Touhou Project) | `models/sanae/` | chained_tan | https://sketchfab.com/3d-models/updated-sanae-kochiya-touhou-project-5957ea296d654e40ab043404fc229f8b | CC-BY-4.0 |
| Reiuji Utsuho (Touhou Project) | `models/utsuho/` | chained_tan | https://sketchfab.com/3d-models/reiuji-utsuho-touhou-project-c58933fabec54ebab767f2acf8556e75 | CC-BY-4.0 |
| Water waves | `models/water/` | UJWAL | https://sketchfab.com/3d-models/water-waves-142c2596d1944cd0bf4fc1f490c4c248 | CC-BY-4.0 |
| Fluffy Cloud | `models/cloud/` | Loïc Norgeot | https://sketchfab.com/3d-models/fluffy-cloud-2c887a28840f47cfae6b5dee0d11b842 | CC-BY-4.0 |
| Low Poly Trees Free | `models/tree_a/`, `tree_b/`, `tree_c/` | Nicholas-3D | https://sketchfab.com/3d-models/low-poly-trees-free-6a2952e0ebdd41fa93cefda6ae0a4102 | CC-BY-4.0 |
| Tree low poly lowpoly | `models/tree_d/`, `tree_e/` | 00amza | https://sketchfab.com/3d-models/tree-low-poly-lowpoly-73201f05280d48dcb10ed4ca362d69f8 | CC-BY-4.0 |
| Stylized Low Poly Fantasy Tree | `models/fantasy_tree/` | Varvara | https://sketchfab.com/3d-models/stylized-low-poly-fantasy-tree-7e79cd8f8a794481b0924cda2db50204 | CC-BY-4.0 |

Modificări față de original:
- Sanae și Utsuho au schelet și animații în glTF; în OBJ sunt statice (poza din primul cadru).
- Water waves: animația (shape keys) nu se păstrează în OBJ; din cele 4 planuri suprapuse se folosește doar cel mare, aplatizat și animat în vertex shader, tăiat la un cerc în fragment shader.
- Makar: fără diorama de apă din model (cilindru, valuri, spumă, o piatră); stă pe lacul din scenă.
- Fluffy Cloud: e făcut din 3 × 225 de felii semitransparente; se desenează cu blending.
- Low Poly Trees Free / Tree low poly: fiecare copac din fișier e exportat ca model separat, cu baza în origine (pentru instancing).

Generate în proiect (scripturi Python, fără modele externe):
- `models/kakariko/` (satul, felinarele, morișcile): `scripts/generate_kakariko.py`
- `models/mountains/` (munții din jurul văii): `scripts/gen_mountains.py`
- `models/lake/` (malul lacului): `scripts/gen_lake.py`

## Credite (cerute de licențele CC-BY / CC-BY-NC-SA)
- This work is based on "Ocarina of Time Link" (https://sketchfab.com/3d-models/ocarina-of-time-link-c62717add333410987482d44959e56c7) by projectmgame (https://sketchfab.com/projectmgame) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Navi Fairy of Link | Zelda" (https://sketchfab.com/3d-models/navi-fairy-of-link-zelda-724f7dbdbc8440edb7cfddb1abfd0a71) by darkewne (https://sketchfab.com/darkewne) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Windmill (game ready)" (https://sketchfab.com/3d-models/windmill-game-ready-6a006afce57a447baa60c7a6791f0086) by LamedeFeu (https://sketchfab.com/lamedefeu) licensed under CC-BY-NC-SA-4.0 (http://creativecommons.org/licenses/by-nc-sa/4.0/)
- This work is based on "Makar" (https://sketchfab.com/3d-models/makar-dba9a25ed2a64ed7af7a68c915b3a552) by Funnycom (https://sketchfab.com/funnycom) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Updated sanae kochiya (touhou project)" (https://sketchfab.com/3d-models/updated-sanae-kochiya-touhou-project-5957ea296d654e40ab043404fc229f8b) by chained_tan (https://sketchfab.com/ch_fren) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Reiuji utsuho (touhou project)" (https://sketchfab.com/3d-models/reiuji-utsuho-touhou-project-c58933fabec54ebab767f2acf8556e75) by chained_tan (https://sketchfab.com/ch_fren) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "water waves" (https://sketchfab.com/3d-models/water-waves-142c2596d1944cd0bf4fc1f490c4c248) by UJWAL (https://sketchfab.com/Ujwal-Chauhan) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Fluffy Cloud" (https://sketchfab.com/3d-models/fluffy-cloud-2c887a28840f47cfae6b5dee0d11b842) by Loïc Norgeot (https://sketchfab.com/norgeotloic) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Low Poly Trees Free" (https://sketchfab.com/3d-models/low-poly-trees-free-6a2952e0ebdd41fa93cefda6ae0a4102) by Nicholas-3D (https://sketchfab.com/Nicholas01) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Tree low poly lowpoly" (https://sketchfab.com/3d-models/tree-low-poly-lowpoly-73201f05280d48dcb10ed4ca362d69f8) by 00amza (https://sketchfab.com/00amza) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Stylized Low Poly Fantasy Tree" (https://sketchfab.com/3d-models/stylized-low-poly-fantasy-tree-7e79cd8f8a794481b0924cda2db50204) by Varvara (https://sketchfab.com/krauchankavarvara) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
