<div align="center">

# 🏡 Zelda_PG – Satul din pădure

**Un sat inspirat din Kakariko (Ocarina of Time), la amurg, randat în OpenGL 4.1 de la zero**

![Language](https://img.shields.io/badge/language-C%2B%2B17-00599C?style=for-the-badge&logo=cplusplus&logoColor=white)
![OpenGL](https://img.shields.io/badge/OpenGL-4.1_core-5586A4?style=for-the-badge&logo=opengl&logoColor=white)
![GLSL](https://img.shields.io/badge/GLSL-410-7E57C2?style=for-the-badge)
![IDE](https://img.shields.io/badge/Visual_Studio-2022-5C2D91?style=for-the-badge&logo=visualstudio&logoColor=white)
![Platform](https://img.shields.io/badge/platform-Windows_x64-0078D6?style=for-the-badge&logo=windows&logoColor=white)
![Blender](https://img.shields.io/badge/Blender-3.4_(scripturi)-E87D0D?style=for-the-badge&logo=blender&logoColor=white)
![Python](https://img.shields.io/badge/Python-generare_procedurală-3776AB?style=for-the-badge&logo=python&logoColor=white)
[![License: MIT](https://img.shields.io/badge/license-MIT-2E7D32?style=for-the-badge)](LICENSE)

**[🇷🇴 Română](#-română)** · **[🇬🇧 English](#-english)**

<img src="docs/screenshots/01_dusk_gate.png" alt="Intrarea în sat la amurg" width="850">

<sub>Intrarea în sat la amurg: umbre lungi (shadow mapping), ceață, felinare, cer procedural</sub>

</div>

---

# 🇷🇴 Română

> Proiect la **Prelucrare Grafică**, UTCN – Calculatoare, anul 3.

Un luminiș cu un sat mic, în mijlocul unei păduri, la **amurg**: soarele e jos, cerul portocaliu-violet, felinarele sunt deja aprinse. O zână (**Navi**) zboară prin sat ca o lumină albastră mobilă, palele morii se învârt în vânt, iar la apăsarea unei taste începe să plouă, cu fulgere.

Totul e scris direct peste **OpenGL 4.1 core** (fără engine), pornind de la clasele din laborator (`gps::Shader`, `gps::Camera`, `gps::Mesh`, `gps::Model3D`). Satul, munții, malul lacului și texturile lor sunt **generate procedural** cu scripturi Python.

<div align="center">

## 📸 Capturi

<table>
  <tr>
    <td align="center" width="50%"><img src="docs/screenshots/02_market.png" width="100%"><br><b>Piața</b><br><sub>tarabe, personaje, 12 felinare (lumini punctiforme)</sub></td>
    <td align="center" width="50%"><img src="docs/screenshots/03_night.png" width="100%"><br><b>Noaptea (L)</b><br><sub>lumina lunii, stele, felinare care pâlpâie</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/04_rain.png" width="100%"><br><b>Ploaie (R) + fulger (K)</b><br><sub>20.000 de picături într-un singur draw call instanced</sub></td>
    <td align="center"><img src="docs/screenshots/05_terrace.png" width="100%"><br><b>Terasa cu moara</b><br><sub>pale animate în jurul pivotului, copac fantasy, umbre</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/06_lake.png" width="100%"><br><b>Lacul</b><br><sub>valuri în vertex shader, reflexie Fresnel, nori semitransparenți</sub></td>
    <td align="center"><img src="docs/screenshots/09_tour_forest.png" width="100%"><br><b>Turul de prezentare (T)</b><br><sub>din perspectiva lui Navi, pe un spline Catmull-Rom</sub></td>
  </tr>
  <tr>
    <td align="center"><img src="docs/screenshots/07_colliders.png" width="100%"><br><b>Coliziuni (C, F2)</b><br><sub>AABB-uri: roșu fixe, portocaliu obiecte mutabile</sub></td>
    <td align="center"><img src="docs/screenshots/08_wireframe.png" width="100%"><br><b>Wireframe (2)</b><br><sub>moduri solid / wireframe / puncte / flat</sub></td>
  </tr>
</table>

</div>

## ✨ Ce conține

| Categorie | Implementare |
|---|---|
| 🎥 **Cameră** | freecam (WASD + mouse, limită de pitch), coliziuni AABB cu alunecare pe pereți, **tur de prezentare** pe spline Catmull-Rom parcurs cu viteză constantă (tabel de lungime de arc), cameră din perspectiva lui Navi sau laterală |
| 🔁 **Transformări** | orice obiect selectabil (personaje, moară, tarabe): translație, rotație, scalare din taste, cu cutie de încadrare; palele morii = ierarhie de transformări |
| 💡 **Lumini** | **direcțională** (soare / lună, cu umbre) · **13 punctiforme** (12 felinare care pâlpâie + Navi mobilă) · **spot** (lanternă, J) · Blinn-Phong per pixel, în eye space |
| 🌑 **Umbre** | shadow mapping (2 treceri, hartă 4096²), bias după unghi, **PCF 3×3**, frunze cu alpha test și în harta de umbre |
| 🎨 **Texturi** | hărți difuze + speculare din MTL, sRGB, mipmaps, cache comun de texturi între modele |
| 🌲 **Pădure** | ~420 de copaci plasați procedural (grilă cu jitter, seed fix) și desenați cu **instancing** (un draw call per tip); copacii se leagănă în vânt în vertex shader |
| 🌫️ **Atmosferă** | cer procedural (gradient, soare / lună, stele), **ceață** exponențial-pătratică (densitate reglabilă), munți generați, nori semitransparenți care plutesc în vânt |
| 🌧️ **Vreme** | **ploaie pe GPU** (pozițiile din `gl_InstanceID` + timp, zero muncă pe CPU), cer și lumină mai întunecate, **fulgere** cu umbre |
| 🌀 **Animații** | pale de moară și morișci după viteza vântului, aripile lui Navi, Makar care plutește, valurile lacului, felinare care pâlpâie |
| 🖥️ **Moduri** | solid · wireframe · puncte · flat shading (normale din `dFdx`/`dFdy`) · Blinn-Phong / Phong |
| ⚡ **Performanță** | mod eco (60 FPS + umbre la fiecare al 2-lea cadru: ~25 W în loc de ~86 W pe GPU), lumini îndepărtate sărite în shader, biblioteci optimizate în Debug |
| 🧩 **Extra** | text pe ecran (stb_easy_font), meniu de comenzi pe Tab, borderless fullscreen (F11), muzică de fundal (mp3 prin Windows MCI) |

## 🎮 Comenzi

| Tastă | Acțiune | Tastă | Acțiune |
|---|---|---|---|
| `W A S D` + mouse | mișcare / privire | `Space` / `Ctrl` | sus / jos |
| `Shift` | viteză mare | `M` | eliberează cursorul |
| `1` `2` `3` | solid / wireframe / puncte | `4` | flat / smooth |
| `T` | turul de prezentare | `G` | camera turului: Navi / laterală |
| `L` | amurg / noapte | `H` / `P` | umbre / PCF |
| `F` | ceață | `5` / `6` | ceață mai rară / mai deasă |
| `R` | ploaie | `K` | fulgere |
| `J` | lanternă (spot) | `N` | Navi |
| `+` / `-` | viteza vântului | `B` | Blinn-Phong / Phong |
| `O` | selectează obiectul următor | săgeți, `PgUp` / `PgDn` | mută obiectul |
| `Q` / `E` | rotește obiectul | `Z` / `X` | scalează obiectul |
| `Backspace` | resetează obiectul | `C` / `F2` | coliziuni / arată cutiile |
| `9` / `0` | piesa anterioară / următoare | `F1` | muzică on / off |
| `V` | mod eco | `I` | poziția camerei |
| `F11` | ecran complet | `Tab` | lista de comenzi |

## 🚀 Setup

**Cerințe:** Windows 10/11 x64, **Visual Studio 2022** cu workload-ul *Desktop development with C++*, placă video cu **OpenGL 4.1**.
GLFW 3.4, GLEW și GLM sunt incluse în [`external/`](external/), cu căi relative: nu trebuie instalat nimic separat.

```bash
git clone https://github.com/angryman05/Zelda_PG.git
```

1. Se deschide `Zelda_PG.sln` în Visual Studio 2022.
2. Se alege configurația **x64** (`Debug` sau `Release`).
3. `F5`. Working directory-ul este folderul proiectului (`Zelda_PG/Zelda_PG/`), de unde se încarcă `shaders/`, `models/` și `music/`.

> ▶️ Dacă rulezi direct `x64/Release/Zelda_PG.exe`, pornește-l din folderul `Zelda_PG/Zelda_PG/`, altfel nu găsește shaderele.

### 🧱 Modelele 3D

În repository sunt doar modelele **generate de scripturile proiectului** (satul, munții, malul lacului). Modelele descărcate de pe Sketchfab (Link, Navi, moara, copacii, personajele, tarabele, norii, apa) **nu sunt incluse**, din cauza licențelor autorilor. Fără ele aplicația pornește normal, doar că obiectele respective lipsesc.

Pentru scena completă:
1. Descarcă modelele din [`docs/surse.md`](docs/surse.md) în format **glTF**, câte unul pe folder (ex. `D:\Modele 3D\makar\scene.gltf`).
2. Exportă-le cu Blender 3.4+ (calea sursă se poate schimba cu variabila `ZELDA_MODELS_SRC`):
   ```bash
   blender --background --python scripts/export_model.py
   blender --background --python scripts/export_windmill.py
   ```

### 🎵 Muzica

Pune fișiere `.mp3` în `Zelda_PG/music/`: se redau în ordine alfabetică. Fișierele audio nu sunt în repository.

## 🗂️ Structura proiectului

```text
Zelda_PG/
├── Zelda_PG.sln
├── external/                 GLFW, GLEW, GLM (include + lib, x64)
├── scripts/                  Python / Blender: generarea satului, munților, lacului, exportul modelelor
├── docs/                     surse.md (modele + licențe), screenshots/
└── Zelda_PG/                 proiectul Visual Studio (working directory)
    ├── main.cpp              init, bucla de randare, input, tur, animații, vreme
    ├── Shader / Camera / Mesh / Model3D    clasele din laborator (extinse: instancing, cache de texturi)
    ├── SkyBox                cer procedural
    ├── Forest                plasarea procedurală a copacilor
    ├── CameraTour            spline Catmull-Rom cu parametrizare după lungimea arcului
    ├── Rain                  ploaie instanced, calculată pe GPU
    ├── Collision             AABB-uri, testul cameră–obstacol, alunecare
    ├── TextRenderer          text 2D (stb_easy_font)
    ├── MusicPlayer           playlist mp3 (Windows MCI)
    ├── shaders/              basic, depthMap, skybox, rain, light, text (GLSL 410)
    ├── models/               OBJ + MTL + texturi
    └── music/                mp3 (nu sunt în git)
```

## 🔧 Pipeline-ul unui cadru

```text
input + animații (Navi, pale, vânt, ploaie, fulger)
        │
        ▼
1. Trecerea de umbre   ── scena văzută din soare → textură de adâncime 4096² (FBO)
        │                 (în modul eco doar la fiecare al 2-lea cadru)
        ▼
2. Trecerea principală ── scena din cameră: Blinn-Phong cu 1 + 13 + 1 lumini, umbre (PCF),
        │                 ceață, apă, munți
        ▼
3. Cer procedural  →  nori (blending, sortați spate→față)  →  surse de lumină emisive
        │
        ▼
4. Ploaie (instanced, blending)  →  text 2D  →  swap
```

## 📄 Licență

Codul proiectului e distribuit sub licența **MIT**, vezi [LICENSE](LICENSE). Clasele de bază din laborator aparțin autorilor lor (CGIS, UTCN). Modelele de pe Sketchfab își păstrează licențele (CC-BY / CC-BY-NC-SA / Sketchfab Standard), listate cu credite în [`docs/surse.md`](docs/surse.md).

Proiect educațional, necomercial. *The Legend of Zelda* aparține Nintendo, *Touhou Project* aparține Team Shanghai Alice, *Deltarune* aparține lui Toby Fox, *Pokémon* aparține Nintendo / Game Freak. Proiectul nu este afiliat cu acestea.

**Autor:** [angryman05](https://github.com/angryman05)

---

# 🇬🇧 English

> **Computer Graphics** project, Technical University of Cluj-Napoca – Computer Science, 3rd year.

A small village in a forest clearing at **dusk**: a low sun, an orange-violet sky, lanterns already lit. A fairy (**Navi**) flies through the village as a moving blue light, the windmill turns in the wind, and at the press of a key a rainstorm with lightning starts.

Everything is written directly on **OpenGL 4.1 core** (no engine), starting from the lab classes (`gps::Shader`, `gps::Camera`, `gps::Mesh`, `gps::Model3D`). The village, the mountains, the lake shore and their textures are **generated procedurally** with Python scripts.

## ✨ Features

| Category | Implementation |
|---|---|
| 🎥 **Camera** | free camera (WASD + mouse), AABB collisions with wall sliding, **presentation tour** on a Catmull-Rom spline at constant speed (arc-length table), first-person (Navi) or side view |
| 🔁 **Transforms** | every selectable object: translate, rotate, scale from the keyboard, with a bounding box; the windmill blades use a transform hierarchy |
| 💡 **Lights** | **directional** (sun / moon, casts shadows) · **13 point lights** (12 flickering lanterns + moving Navi) · **spot** (flashlight) · per-pixel Blinn-Phong in eye space |
| 🌑 **Shadows** | two-pass shadow mapping (4096² map), slope-scaled bias, **3×3 PCF**, alpha-tested leaves in the shadow pass |
| 🌲 **Forest** | ~420 procedurally placed trees (jittered grid, fixed seed) drawn with **instancing**; wind sway in the vertex shader |
| 🌫️ **Atmosphere** | procedural sky, adjustable exp² **fog**, generated mountains, drifting semi-transparent clouds |
| 🌧️ **Weather** | **GPU rain** (positions from `gl_InstanceID` + time, no CPU work), darker sky and light, **lightning** with shadows |
| ⚡ **Performance** | eco mode (60 FPS + shadow map every other frame: ~25 W instead of ~86 W GPU power), distant lights skipped in the shader |
| 🧩 **Extras** | on-screen text, Tab help menu, borderless fullscreen (F11), background music (mp3 via Windows MCI) |

The full list of controls is shown in the app with **Tab** (and in the table above).

## 🚀 Setup

**Requirements:** Windows 10/11 x64, **Visual Studio 2022** (*Desktop development with C++*), a GPU with **OpenGL 4.1**. GLFW, GLEW and GLM are bundled in [`external/`](external/) with relative paths.

1. `git clone https://github.com/angryman05/Zelda_PG.git`
2. Open `Zelda_PG.sln`, select **x64**, press `F5` (the working directory is `Zelda_PG/Zelda_PG/`).

The third-party Sketchfab models are **not included** (author licenses). The app runs without them, just with those objects missing. To get the full scene, download them as glTF from the links in [`docs/surse.md`](docs/surse.md) and export them with `blender --background --python scripts/export_model.py` (and `export_windmill.py`). Background music: put `.mp3` files in `Zelda_PG/music/`.

## 📄 License

The project's code is released under the **MIT** license, see [LICENSE](LICENSE). The lab base classes belong to their authors (CGIS, UTCN). The Sketchfab models keep their own licenses (credits in [`docs/surse.md`](docs/surse.md)).

Educational, non-commercial fan project. Not affiliated with Nintendo, Team Shanghai Alice, Toby Fox or Game Freak.

**Author:** [angryman05](https://github.com/angryman05)
