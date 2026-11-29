# Surse modele 3D

Modelele externe sunt descărcate de pe Sketchfab (glTF), importate în Blender și reexportate ca OBJ cu `scripts/export_model.py` (sau `scripts/export_windmill.py` pentru moară).

**Aceste modele nu sunt incluse în repository** (licențele autorilor, personaje care aparțin altor companii, mărimea fișierelor). În git rămân doar modelele generate de scripturile din `scripts/` (satul, munții, malul lacului). Fără modelele de mai jos aplicația pornește, dar obiectele respective lipsesc (în consolă apare câte un avertisment).

## Cum se obțin modelele
1. Se descarcă fiecare model de mai jos de pe Sketchfab, în format **glTF**, și se dezarhivează într-un folder comun, câte un subfolder pentru fiecare model, cu numele din coloana „Folder sursă” (ex. `D:\Modele 3D\makar\scene.gltf`).
2. Dacă folderul comun nu este `D:\Modele 3D`, se setează variabila de mediu `ZELDA_MODELS_SRC` cu calea lui.
3. Din rădăcina proiectului, cu Blender 3.4 (sau mai nou):
   ```
   blender --background --python scripts/export_model.py
   blender --background --python scripts/export_windmill.py
   ```
   Modelele exportate ajung în `Zelda_PG/models/<folder în proiect>/`. Se poate exporta și doar o parte, după nume: `blender --background --python scripts/export_model.py -- makar kris`.

## Lista modelelor

| Model | Folder sursă | Folder în proiect | Autor | Sursă | Licență |
|---|---|---|---|---|---|
| Ocarina of Time Link | `ocarina_of_time_link` | `models/link/` | projectmgame | https://sketchfab.com/3d-models/ocarina-of-time-link-c62717add333410987482d44959e56c7 | CC-BY-4.0 |
| Navi Fairy of Link \| Zelda | `navi_fairy_of_link__zelda` | `models/navi/` | darkewne | https://sketchfab.com/3d-models/navi-fairy-of-link-zelda-724f7dbdbc8440edb7cfddb1abfd0a71 | CC-BY-4.0 |
| Windmill (game ready) | `windmill_game_ready` | `models/windmill/` | LamedeFeu | https://sketchfab.com/3d-models/windmill-game-ready-6a006afce57a447baa60c7a6791f0086 | CC-BY-NC-SA-4.0 |
| Makar | `makar` | `models/makar/` | Funnycom | https://sketchfab.com/3d-models/makar-dba9a25ed2a64ed7af7a68c915b3a552 | CC-BY-4.0 |
| Updated Sanae Kochiya (Touhou Project) | `updated_sanae_kochiya_touhou_project` | `models/sanae/` | chained_tan | https://sketchfab.com/3d-models/updated-sanae-kochiya-touhou-project-5957ea296d654e40ab043404fc229f8b | CC-BY-4.0 |
| Reiuji Utsuho (Touhou Project) | `reiuji_utsuho__touhou_project` | `models/utsuho/` | chained_tan | https://sketchfab.com/3d-models/reiuji-utsuho-touhou-project-c58933fabec54ebab767f2acf8556e75 | CC-BY-4.0 |
| Water waves | `water_waves` | `models/water/` | UJWAL | https://sketchfab.com/3d-models/water-waves-142c2596d1944cd0bf4fc1f490c4c248 | CC-BY-4.0 |
| Fluffy Cloud | `fluffy_cloud` | `models/cloud/` | Loïc Norgeot | https://sketchfab.com/3d-models/fluffy-cloud-2c887a28840f47cfae6b5dee0d11b842 | CC-BY-4.0 |
| Low Poly Trees Free | `low_poly_trees_free` | `models/trees_free/` (tree_a, tree_b, tree_c) | Nicholas-3D | https://sketchfab.com/3d-models/low-poly-trees-free-6a2952e0ebdd41fa93cefda6ae0a4102 | CC-BY-4.0 |
| Tree low poly lowpoly | `tree_low_poly_lowpoly` | `models/trees_lowpoly/` (tree_d, tree_e) | 00amza | https://sketchfab.com/3d-models/tree-low-poly-lowpoly-73201f05280d48dcb10ed4ca362d69f8 | CC-BY-4.0 |
| Stylized Low Poly Fantasy Tree | `stylized_low_poly_fantasy_tree` | `models/fantasy_tree/` | Varvara | https://sketchfab.com/3d-models/stylized-low-poly-fantasy-tree-7e79cd8f8a794481b0924cda2db50204 | CC-BY-4.0 |
| Potion Stall - Legend of Zelda | `potion_stall_-_legend_of_zelda` | `models/potion_stall/` | Citron Legacy | https://sketchfab.com/3d-models/potion-stall-legend-of-zelda-1f5516c73928421cbc0ba1d7e1ff24d6 | CC-BY-4.0 |
| Low poly Market Stall 1 | `low_poly_market_stall_1` | `models/stall_1/` | assetfactory | https://sketchfab.com/3d-models/low-poly-market-stall-1-8993a3ecf3d54e608eaa61b233893584 | Sketchfab Standard |
| Low poly Market Stall 3 | `low_poly_market_stall_3` | `models/stall_3/` | assetfactory | https://sketchfab.com/3d-models/low-poly-market-stall-3-b6b6f6fbee3143d9a5598f709c43940e | Sketchfab Standard |
| kris Dremmurr (dark world sprite Accurate) e | `kris_dremmurr_dark_world_sprite_accurate_e` | `models/kris/` | Berdly | https://sketchfab.com/3d-models/kris-dremmurr-dark-world-sprite-accurate-e-c3f512641c9642a6b474273355e30f87 | CC-BY-4.0 |
| Adult Malon/Cremia - OoT3D/MM3D | `adult_maloncremia_-_oot3dmm3d` | `models/malon/` | DesertYoshi | https://sketchfab.com/3d-models/adult-maloncremia-oot3dmm3d-b162908822ad47a7921f30a7e4688a71 | CC-BY-4.0 |
| Sabrina, pleased to meet you! | `sabrina_pleased_to_meet_you` | `models/sabrina/` | Placidone | https://sketchfab.com/3d-models/sabrina-pleased-to-meet-you-1fc9bb9498a1401a83e9d701f42ff683 | CC-BY-4.0 |

## Modificări față de original
- Sanae și Utsuho au schelet și animații în glTF; în OBJ sunt statice (poza din primul cadru).
- Water waves: animația (shape keys) nu se păstrează în OBJ; din cele 4 planuri suprapuse se folosește doar cel mare, aplatizat și animat în vertex shader, tăiat la un cerc în fragment shader.
- Makar: fără diorama de apă din model (cilindru, valuri, spumă, o piatră); stă pe lacul din scenă.
- Fluffy Cloud: e făcut din 3 × 225 de felii semitransparente; se desenează cu blending.
- Low Poly Trees Free / Tree low poly: fiecare copac din fișier e exportat ca model separat, cu baza în origine (pentru instancing); copacii din același fișier stau în același folder și folosesc aceleași texturi.
- Market Stall 1 / 3: fără cutia invizibilă de coliziune („COLLIDER”) din model.
- Licența Sketchfab Standard (tarabele 1 și 3) permite folosirea în proiecte, dar nu redistribuirea modelului ca fișier de sine stătător (vezi https://sketchfab.com/licenses); nu necesită credit, autorul e trecut aici din politețe.

## Generate în proiect (în repository)
Scripturi Python, fără modele externe:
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
- This work is based on "Potion Stall - Legend of Zelda" (https://sketchfab.com/3d-models/potion-stall-legend-of-zelda-1f5516c73928421cbc0ba1d7e1ff24d6) by Citron Legacy (https://sketchfab.com/CitronLegacy) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "kris Dremmurr (dark world sprite Accurate) e" (https://sketchfab.com/3d-models/kris-dremmurr-dark-world-sprite-accurate-e-c3f512641c9642a6b474273355e30f87) by Berdly (https://sketchfab.com/mememememr) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Adult Malon/Cremia - OoT3D/MM3D" (https://sketchfab.com/3d-models/adult-maloncremia-oot3dmm3d-b162908822ad47a7921f30a7e4688a71) by DesertYoshi (https://sketchfab.com/DesertYoshi) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- This work is based on "Sabrina, pleased to meet you!" (https://sketchfab.com/3d-models/sabrina-pleased-to-meet-you-1fc9bb9498a1401a83e9d701f42ff683) by Placidone (https://sketchfab.com/placidone) licensed under CC-BY-4.0 (http://creativecommons.org/licenses/by/4.0/)
- "Low poly Market Stall 1" and "Low poly Market Stall 3" by assetfactory (https://sketchfab.com/assetfactory), Sketchfab Standard license (https://sketchfab.com/licenses)
