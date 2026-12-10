# Satul din pădure – documentația proiectului

**Disciplina:** Prelucrare Grafică · UTCN, Calculatoare, anul 3
**Student:** [Nume Prenume], grupa [....]
**Data:** [....]

> DRAFT. Cifrele și numele de funcții sunt luate din codul de pe `presentation-branch`.
> Locurile marcate cu **[TODO]** se completează de mână. Referințele sunt notate în text cu [n] (lista e la capitolul 7).

---

## 1. Cuprins

1. Cuprins
2. Prezentarea temei
3. Scenariul
   3.1. Descrierea scenei și a obiectelor
   3.2. Funcționalități
4. Detalii de implementare
   4.1. Funcții și algoritmi (soluții posibile, motivarea abordării alese)
   4.2. Modelul grafic
   4.3. Structuri de date
   4.4. Ierarhia de clase
5. Prezentarea interfeței grafice / manual de utilizare
6. Concluzii și dezvoltări ulterioare
7. Referințe

---

## 2. Prezentarea temei

Scopul proiectului este realizarea unei aplicații grafice interactive care prezintă o scenă 3D fotorealistă, folosind OpenGL. Utilizatorul trebuie să poată explora scena cu tastatura și mouse-ul și să poată activa, pe rând, efectele implementate.

Tema aleasă este un **sat mic, într-un luminiș din mijlocul unei păduri, la amurg**, inspirat de satul Kakariko din *The Legend of Zelda: Ocarina of Time*. Soarele e jos, deci umbrele sunt lungi, cerul are tonuri portocalii și violet, iar felinarele sunt deja aprinse.

Aplicația e scrisă în **C++17**, direct peste **OpenGL 4.1 core profile** (shadere GLSL 410), fără motor grafic [3]. Bibliotecile folosite sunt cele din laborator:
- **GLFW**: fereastra și input-ul [4];
- **GLEW**: încărcarea funcțiilor OpenGL [4];
- **GLM**: vectori și matrici [4];
- **tinyobjloader**: citirea fișierelor OBJ [5];
- **stb_image**: citirea texturilor [5];
- **stb_easy_font**: textul de pe ecran [5].

Punctul de plecare au fost clasele din laborator (`gps::Shader`, `gps::Camera`, `gps::Mesh`, `gps::Model3D`) [1], extinse acolo unde a fost nevoie.

---

## 3. Scenariul

### 3.1. Descrierea scenei și a obiectelor

Scena se află într-o vale înconjurată de munți. De la margine spre centru:

- **Munții**: un inel de relief generat procedural (`scripts/gen_mountains.py`). Închid orizontul și ascund marginea lumii.
- **Pădurea**: aproximativ 420 de copaci de 5 tipuri, plasați procedural într-un inel între luminiș și munți.
- **Satul** (generat de `scripts/generate_kakariko.py`):
  - terenul, drumurile, o terasă înaltă și casele;
  - fântâna, turnul, poarta, cimitirul;
  - **12 felinare**, cu sticla desenată emisiv;
  - **8 morișci** de vânt.
- **Moara de vânt**, pe terasa de nord-est. Palele sunt un obiect separat, care se rotește în jurul axului propriu.
- **Piața**: tarabe (modele Sketchfab) și câteva personaje statice: Link, Sanae, Utsuho, Malon, Kris, Sabrina.
- **Lacul**: un disc de apă albastră cu luciu speculare puternic. Pe lac stă Makar, pe frunza lui, plutind ușor.
- **Navi**: zâna albastră. Zboară deasupra satului și este în același timp o sursă de lumină mobilă.
- **Cerul**: un gradient procedural cu soarele sau luna. Peste el plutesc **nori** semitransparenți, purtați de vânt.

**[TODO]** captură de ansamblu: `docs/screenshots/01_dusk_gate.png`

### 3.2. Funcționalități

| Categorie | Ce poate face utilizatorul |
|---|---|
| Cameră | se deplasează liber (WASD + mouse), sus / jos, cu viteză mare (Shift); nu trece prin case (coliziuni) |
| Animație de prezentare | turul automat (T): camera o urmărește pe Navi printr-un coridor din pădure până la moară |
| Transformări | selectează un obiect (O), apoi îl mută, îl rotește și îl scalează din taste |
| Lumini | amurg / noapte (L), lanterna (J), Navi on/off (N), Blinn-Phong / Phong (B) |
| Moduri de afișare | solid, wireframe, puncte, flat / smooth (1–4) |
| Umbre | on/off (H), PCF on/off (P) |
| Atmosferă | ceață on/off (F) cu densitate reglabilă (5 / 6); ploaie (R); fulgere (K) |
| Vânt | viteza vântului (+ / −) influențează moara, morișcile, copacii, norii și ploaia |
| Altele | lista comenzilor (Tab), ecran complet (F11), cutiile de coliziune (F2) |

---

## 4. Detalii de implementare

### 4.0. Pipeline-ul unui cadru (privire de ansamblu)

Bucla principală (`main()`) apelează la fiecare cadru, în ordine:

```
updateTiming → processMovement → updateAnimations → renderScene → drawOverlay → glfwPollEvents → glfwSwapBuffers
```

`renderScene()` desenează cadrul în mai multe treceri:

1. **Trecerea de umbre.** Scena e desenată din punctul de vedere al soarelui, într-un FBO care are doar o textură de adâncime de 4096 × 4096 (shaderul `depthMap`).
2. **Trecerea principală.** Scena e desenată din cameră cu shaderul `basic`: Blinn-Phong cu toate luminile, umbre, ceață, apă.
3. **Cerul** (`skybox`), apoi **norii** (cu blending, sortați de la spate la față), apoi **sursele emisive** (`light`: Navi, sticla felinarelor).
4. **Ploaia** (instanced, cu blending), apoi **textul 2D** (`text`).

### 4.1. Funcții și algoritmi

Pentru fiecare efect, structura e: ce face → soluții posibile → soluția aleasă și de ce.

#### 4.1.1. Camera și proiecția

- **Camera**: clasa `gps::Camera` [1] păstrează poziția și direcțiile *front / right / up*. Matricea de vedere se obține cu `glm::lookAt`.
- **Mouse-ul**: schimbă unghiurile *yaw* și *pitch*. Pitch-ul e limitat, ca să nu se întoarcă imaginea.
- **Proiecția**: perspectivă cu FOV 80°, near = 0.1, far = 1000. Se recalculează la redimensionarea ferestrei.
- **Viteza**: mișcarea e înmulțită cu `deltaTime`, deci viteza nu depinde de FPS.

#### 4.1.2. Transformări și ierarhia de transformări

Orice obiect selectabil are matricea model
**M = T · R · S** (`getObjectMatrix`).
Scalarea se aplică prima, în jurul originii obiectului, apoi rotația, apoi translația.

**Palele morii** se rotesc în jurul axului lor, nu în jurul originii lumii:
**M_pale = M_moară · T(pivot) · R(θ, axă) · T(−pivot)**.
Pivotul și axa sunt calculate de scriptul `export_windmill.py`. Unghiul θ crește cu viteza vântului. Pentru că palele sunt „copii” ai morii, mutarea morii le mută și pe ele. Aripile lui Navi folosesc același principiu.

**Soluții posibile:** animație scheletală, sau rotirea vârfurilor pe CPU.
**Ales:** obiect separat cu matrice proprie. Pentru o rotație rigidă e cea mai simplă soluție, iar costul pe CPU e o singură înmulțire de matrici.

#### 4.1.3. Iluminarea: modelul Blinn-Phong

Iluminarea se calculează **per pixel**, în **eye space** (camera e în origine) [1].
- Normalele sunt transformate cu **normalMatrix = (V·M)⁻ᵀ** (inversa transpusei), ca să rămână perpendiculare pe suprafață și după o scalare neuniformă.
- Pentru fiecare lumină, culoarea e suma a trei termeni (`blinnPhong()` în `basic.frag`) [9][10]:

| Termen | Formula | Semnificație |
|---|---|---|
| ambient | `0.2 · culoareLumină` | lumina „de fond”; zonele neluminate nu devin negre |
| difuz | `max(N·L, 0) · culoareLumină` | legea lui Lambert: lumina oblică luminează mai puțin |
| specular | `0.5 · max(N·H, 0)^shininess · culoareLumină`, cu `H = normalize(L + V)` | luciul (Blinn) |

Rezultatul final pentru o lumină este:
**culoare = ambient · Ka + umbră · (difuz · Kd + specular · Ks)**.
Ka, Kd și Ks vin din textură sau din materialul din fișierul `.mtl`.

**Soluții posibile:** Gouraud (calcul per vârf), Phong (cu vectorul reflectat R) sau Blinn-Phong.
**Ales:** Blinn-Phong per pixel. Arată corect pe suprafețe mari, cu puține vârfuri (terenul), iar vectorul H e mai ieftin de calculat decât R. Varianta Phong a rămas pentru comparație (tasta B).

#### 4.1.4. Sursele de lumină

1. **Lumina direcțională** (soarele, la noapte luna). Nu are atenuare și e singura lumină care face umbre.
   - Tasta L comută între amurg (portocaliu, soare jos) și noapte (albăstrui).
   - Ploaia întunecă lumina, iar fulgerul o întărește pentru o clipă.
2. **13 lumini punctiforme**: 12 felinare și Navi. Sunt stocate în array-uri de uniforme.
   - **Atenuarea** [2][6]: `att = 1 / (Kc + Kl·d + Kq·d²)`, cu Kc = 1, Kl = 0.14, Kq = 0.07 (o rază utilă de aproximativ 30 m).
   - **Pâlpâirea felinarelor**: `f = 0.85 + 0.10·sin(13t + 1.7i) + 0.05·sin(31t + 4.1i)`. Fiecare felinar are altă fază (i), ca să nu pâlpâie toate la fel.
   - **Navi** urmează o curbă **Lissajous**: `(7·sin 0.5t, 4.6 + 0.5·sin 1.3t, 1 + 6·sin 0.8t)`. Frecvențele sunt diferite pe fiecare axă, deci traiectoria nu se repetă vizibil.
3. **Spot** (lanterna, tasta J). E o lumină punctiformă care luminează doar într-un con:
   - lumină completă până la 12°, nimic după 24°;
   - între cele două unghiuri, trecerea e lină, cu `smoothstep` [2].

**[TODO]** capturi: `02_market.png` (felinarele), `03_night.png` (noaptea)

#### 4.1.5. Umbrele: shadow mapping

Algoritmul are două treceri [1][2][11]:

1. **Harta de adâncime.** Scena se desenează din poziția luminii într-un FBO, într-o textură de adâncime de 4096 × 4096.
   - Lumina e direcțională (razele sunt paralele), deci proiecția e **ortografică**: un pătrat cu latura de 2 × 55 m care cuprinde tot satul (`computeLightSpaceTrMatrix`).
2. **Testul de umbră.** În trecerea principală, fiecare fragment e transformat în spațiul luminii. Adâncimea lui se compară cu cea din hartă: dacă e mai mare, între el și soare se află alt obiect, deci fragmentul e în umbră.

Problemele rezolvate:
- **Shadow acne** (dungi de umbră pe suprafețele luminate): se folosește un **bias** care depinde de unghi,
  `bias = max(0.0015 · (1 − N·L), 0.0002)`.
- **Margini „în trepte”**: **PCF 3 × 3** [12]. Se fac 9 teste în jurul punctului și se calculează media, deci marginea umbrei devine moale (tasta P comută PCF).
- **Fragmentele dincolo de far plane** ale luminii nu sunt considerate în umbră.
- **Frunzele** cu transparență fac `discard` și în `depthMap.frag`, ca umbra să aibă forma frunzelor, nu a unor dreptunghiuri.
- În umbră se elimină doar termenii difuz și specular. Ambientul rămâne, ca zonele umbrite să nu fie complet negre.

**Soluții posibile:** umbre planare (doar pe sol), shadow volumes, shadow mapping (cu sau fără cascade).
**Ales:** shadow mapping cu o singură hartă de rezoluție mare. Funcționează pentru orice geometrie, e algoritmul din laboratorul 9, iar satul e suficient de mic pentru o singură hartă.

**[TODO]** captură: `05_terrace.png` (umbrele lungi la amurg)

#### 4.1.6. Texturi și materiale

- `Model3D` citește fișierul OBJ și fișierul MTL asociat (tinyobjloader), apoi încarcă hărțile **difuză** și **speculară** (stb_image) [1][5].
- Setările texturilor:
  - formatul **GL_SRGB_ALPHA**: culorile din imagini sunt în spațiul sRGB, iar placa video le convertește în valori liniare înainte de calculul luminii;
  - **mipmaps** cu filtrare `GL_LINEAR_MIPMAP_LINEAR`: fără pâlpâire la distanță;
  - **GL_REPEAT**: textura terenului se repetă (coordonate UV > 1).
- Un **cache** de texturi evită încărcarea de două ori a aceleiași imagini, de exemplu la copacii care folosesc aceleași texturi.
- Obiectele fără textură folosesc culorile Ka / Kd / Ks din `.mtl`.

#### 4.1.7. Moduri de afișare

- **Solid, wireframe, puncte**: `glPolygonMode` cu `GL_FILL`, `GL_LINE` sau `GL_POINT` (tastele 1–3).
- **Flat shading** (tasta 4): normala feței se calculează în fragment shader din derivatele poziției, `N = normalize(cross(dFdx(P), dFdy(P)))`. Așa nu trebuie duplicate vârfurile.

#### 4.1.8. Pădurea: plasare procedurală + instancing

- **Plasarea** (`Forest::Generate`, seed fix = 42, deci aceeași pădure la fiecare rulare):
  - un grid de celule de 4 × 4 m, între raza 57 m (luminișul) și raza 74 m;
  - în fiecare celulă, un copac pus într-un punct aleator (**jittered grid**): copacii nu se suprapun, dar nici nu par aliniați;
  - fiecare copac are tip, mărime și rotație aleatoare;
  - în jurul traseului turului se lasă liber un coridor de 3.5 m.
- **Desenarea:** fiecare tip de copac se desenează cu **un singur draw call** (`glDrawElementsInstanced`) [2]. Matricile model ale copacilor stau într-un VBO, citit ca atributul `mat4` de la locațiile 3–6, cu `glVertexAttribDivisor = 1`.
- **Vântul**, în vertex shader: `deplasare = vânt · 0.003 · h² · (sin(1.7t + φ) + 0.3·sin(4.1t + 2φ))`.
  - h este înălțimea vârfului: baza trunchiului nu se mișcă, iar coroana se mișcă cel mai mult.
  - φ depinde de poziția copacului, deci copacii nu se leagănă toți la fel.

**Soluții posibile:** câte un draw call pentru fiecare copac (≈ 420 de apeluri), sau geometria tuturor copacilor unită într-un singur mesh.
**Ales:** instancing. Rămân 5 apeluri în loc de ~420, iar vântul și pozițiile rămân separate pentru fiecare copac.

#### 4.1.9. Ceața

Ceața este **exponențial-pătratică** [7]:
`f = exp(−(d · densitate)²)`, iar `culoare = mix(culoareCeață, culoare, f)`.

- d este distanța de la cameră la fragment.
- Densitatea implicită este 0.0055. Tastele 5 / 6 o împart sau o înmulțesc cu 1.25, între 0.001 și 0.04.
- Culoarea ceții urmează cerul: alta la amurg, alta noaptea, alta în timpul fulgerului.

**Soluții posibile:** ceață liniară, exponențială, exponențial-pătratică.
**Ales:** exp², pentru că lasă zona apropiată aproape curată și estompează puternic doar departe, deci și marginea pădurii.

#### 4.1.10. Ploaia: particule calculate pe GPU

- **20 000 de picături** sunt desenate cu un singur `glDrawArraysInstanced`. Geometria unei picături e un dreptunghi cu 4 vârfuri.
- Poziția fiecărei picături e calculată **numai în vertex shader** (`rain.vert`), din `gl_InstanceID` și timp:
  - o funcție hash dă fiecărei picături o poziție de start și o viteză (între 0.8 și 1.2 × 9 m/s);
  - pe verticală, `mod(timp · viteză, înălțime)` readuce picătura sus după ce ajunge jos, deci ploaia nu se termină niciodată;
  - pe orizontală, poziția e „înfășurată” într-o cutie de 50 × 30 × 50 m care urmărește camera;
  - vântul înclină picăturile;
  - dreptunghiul e întors mereu spre cameră (billboard).
- **Fulgerul:** apare la momente aleatoare, doar când plouă tare. Intensitatea lui scade așa:
  `flash = exp(−6t) · (0.75 + 0.25·cos 50t)`, pe o durată de 0.6 s. În acest timp, flash-ul luminează lumina direcțională, cerul și ceața.

**Soluții posibile:** particule actualizate pe CPU și trimise la fiecare cadru în VBO, sau transform feedback.
**Ales:** poziții calculate pe GPU, fără nicio memorie pentru particule. CPU-ul nu lucrează deloc pentru ele, iar codul e scurt.

**[TODO]** captură: `04_rain.png`

#### 4.1.11. Blending: nori și transparență

- **Alpha test**: frunzele și firele de păr fac `discard` dacă `alpha < 0.5`. E o tăiere netă, care nu cere sortarea obiectelor.
- **Norii**: fiecare nor e format din 3 × 225 de felii semitransparente. Se desenează cu `glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA)`.
  - Norii sunt **sortați de la spate la față** după distanța față de cameră, pentru că amestecul alpha depinde de ordinea în care se desenează.
  - Vântul îi deplasează; când ies din zona de ±160 m, reapar pe partea opusă.

#### 4.1.12. Cerul

- Cerul este un cub în jurul camerei, desenat ultimul, cu adâncimea forțată la maxim.
- Culoarea fiecărui pixel se calculează în `skybox.frag`, din direcția privirii: un gradient de la orizont la zenit, plus discul soarelui sau al lunii.
- Discul e desenat **exact pe direcția luminii direcționale**, deci soarele de pe cer și umbrele se potrivesc mereu.

**Soluții posibile:** un cubemap cu 6 imagini (laboratorul 10), sau un cer procedural.
**Ales:** cerul procedural. Se poate schimba lin între amurg, noapte și ploaie, fără 3 seturi de imagini.

#### 4.1.13. Coliziuni (AABB)

- Obstacolele sunt cutii aliniate cu axele (AABB).
  - Cutiile fixe sunt scrise de scriptul satului.
  - Cutiile obiectelor mutabile se recalculează la fiecare cadru din cele 8 colțuri transformate cu matricea model.
- Camera e tratată ca un „corp”. Se testează **ochiul** și un punct cu **1.2 m mai jos**, fiecare cu o rază de 0.3 m.
- Când o mișcare intră într-o cutie, ea se reîncearcă separat pe fiecare axă (`Collision::Resolve`), deci camera **alunecă de-a lungul peretelui** în loc să se oprească brusc.

#### 4.1.14. Turul de prezentare

- **Traseul** (`CameraTour`) este o polilinie de 10 puncte. La inițializare se calculează, pentru fiecare punct, distanța parcursă de la start.
  - `PositionAt(d)` găsește segmentul pe care se află distanța d și interpolează liniar (`glm::mix`).
  - Așa, Navi zboară cu **viteză constantă** (5 m/s) pe tot traseul.
- **Camera** stă **în spatele** lui Navi (3.5 m în spate, 1.2 m mai sus) și privește înaintea ei.
  - Poziția camerei se apropie lin de poziția dorită: `k = 1 − exp(−3·dt)`. Așa colțurile poliliniei nu se simt.
  - La final, camera se uită 5 secunde spre moară.

**Soluții posibile:** spline Catmull-Rom sau Bézier, cu reparametrizare după lungime.
**Ales:** polilinie cu netezirea camerei. E mult mai simplu de explicat și de modificat, iar rezultatul vizual e aproape același.

#### 4.1.15. Lacul

- Apa e un model pătrat, aplatizat. În fragment shader se fac `discard` pixelii aflați mai departe de 6 m de centru, deci lacul apare ca un **disc**.
- Culoarea este albastră, cu `shininess = 128`: soarele face pe apă sclipiri mici și ascuțite.

### 4.2. Modelul grafic

**Modele generate procedural** (scripturi Python rulate în Blender 3.4, în mod headless) [8]:

| Script | Rezultat |
|---|---|
| `generate_kakariko.py` | satul: teren, case, terasă, fântână, felinare, morișci, texturi procedurale + `kakariko_info.json` (poziții, AABB-uri) |
| `gen_mountains.py` | munții din jurul văii |
| `gen_lake.py` | malul lacului |
| `export_windmill.py` | moara, separată în corp + pale, cu pivotul și axa palelor |
| `export_model.py` | export generic glTF → OBJ (scara, ancorarea, părțile animate separate) |

**Modele externe** (Sketchfab, licențe CC-BY / CC-BY-NC-SA / Sketchfab Standard): Link, Navi, moara, Makar, Sanae, Utsuho, Malon, Kris, Sabrina, tarabele, copacii, norul, apa. Lista completă, cu autorii și licențele, e în `docs/surse.md` [13].

**Cum ajunge un model în scenă:**
1. Se descarcă modelul în format glTF.
2. Scriptul îl importă în Blender, aplică scara (1 unitate = 1 m) și schimbă axele (Blender Z-up → OpenGL Y-up).
3. Exportă fișierele OBJ + MTL + texturi în `models/<nume>/`.
4. `Model3D::LoadModel` le încarcă în aplicație.

**Shaderele:**

| Program | Fișiere | Folosire |
|---|---|---|
| `myCustomShader` | basic.vert / .frag | tot ce e iluminat |
| `depthMapShader` | depthMap.vert / .frag | trecerea de umbre |
| `lightShader` | light.vert / .frag | surse emisive (Navi, sticla felinarelor) |
| `skyboxShader` | skybox.vert / .frag | cerul procedural |
| `rainShader` | rain.vert / .frag | ploaia |
| `textShader` | text.vert / .frag | textul 2D |

### 4.3. Structuri de date

| Structură | Unde | Conținut |
|---|---|---|
| `Vertex` | Mesh.hpp | poziție, normală, coordonate de textură |
| `Texture` | Mesh.hpp | id-ul OpenGL, tipul (difuză / speculară), calea |
| `Material` | Mesh.hpp | Ka, Kd, Ks din `.mtl` |
| `Buffers` | Mesh.hpp | VAO, VBO, EBO |
| `AABB` | Collision.hpp | colțurile min / max ale unei cutii |
| `std::vector<std::vector<glm::mat4>>` | Forest | matricile model ale copacilor, câte o listă pentru fiecare tip (pentru instancing) |
| array-uri de lumini | main.cpp / basic.frag | pozițiile și culorile celor 13 lumini punctiforme |
| `std::vector<glm::vec3>` + distanțe cumulate | CameraTour | punctele traseului și lungimea parcursă până la fiecare |

### 4.4. Ierarhia de clase

Toate clasele sunt în namespace-ul `gps`. Nu se folosește moștenire, ci **compoziție**: un obiect conține alte obiecte.

```
main.cpp (inițializare, bucla de randare, input, animații)
 ├── Shader         încarcă, compilează și leagă un program GLSL
 ├── Camera         poziția, direcțiile, matricea de vedere
 ├── Model3D        un model OBJ
 │    └── Mesh      o parte a modelului (VAO / VBO / EBO, texturi, material)
 ├── SkyBox         cubul cerului procedural
 ├── Forest         generează matricile copacilor
 ├── Rain           geometria unei picături + desenarea instanced
 ├── CameraTour     traseul turului
 ├── Collision      lista de AABB-uri, testul și alunecarea
 └── TextRenderer   text și panouri 2D
```

**[TODO]** opțional, aceeași diagramă desenată ca diagramă UML.

---

## 5. Manual de utilizare

**Pornire:** se deschide `Zelda_PG.sln` în Visual Studio 2022, se alege configurația x64 și se apasă F5. Working directory-ul este `Zelda_PG/Zelda_PG/`, de unde se încarcă `shaders/` și `models/`.

| Tastă | Acțiune | Tastă | Acțiune |
|---|---|---|---|
| W A S D + mouse | mișcare / privire | Space / Ctrl | sus / jos |
| Shift | viteză mare | M | eliberează cursorul |
| 1 / 2 / 3 | solid / wireframe / puncte | 4 | flat / smooth |
| T | turul de prezentare | I | poziția camerei |
| L | amurg / noapte | H / P | umbre / PCF |
| F | ceață | 5 / 6 | ceață mai rară / mai deasă |
| R | ploaie | K | fulgere |
| J | lanternă | N | Navi |
| + / − | viteza vântului | B | Blinn-Phong / Phong |
| O | selectează obiectul următor | săgeți, PgUp / PgDn | mută obiectul |
| Q / E | rotește obiectul | Z / X | scalează obiectul |
| Backspace | resetează obiectul | C / F2 | coliziuni / arată cutiile |
| F11 | ecran complet | Tab | lista de comenzi |
| Esc | ieșire | | |

**[TODO]** capturi, câte una pentru fiecare mod sau efect, cu o propoziție sub fiecare:
- `08_wireframe.png`: modul wireframe;
- `07_colliders.png`: cutiile de coliziune;
- `06_lake.png`: lacul;
- `09_tour_forest.png`, `10_tour_windmill.png`: turul;
- noaptea, ploaia, ceața deasă, lanterna;
- meniul afișat cu Tab.

---

## 6. Concluzii și dezvoltări ulterioare

**Concluzii** **[TODO: de scris cu cuvintele tale]**. Idei:
- ce ai învățat: pipeline-ul programabil, transformările de coordonate, iluminarea în eye space, randarea în două treceri;
- ce a fost cel mai greu (de exemplu shadow acne, ordinea la blending, scara modelelor importate);
- performanța: scena rulează la ≥ 60 FPS datorită instancing-ului, ploii calculate pe GPU și sărituri peste luminile îndepărtate în shader.

**Dezvoltări ulterioare:**
- cascaded shadow maps, pentru umbre clare și departe de sat;
- normal mapping (texturile modelelor au deja hărți de normale);
- reflexii pe lac (cubemap sau reflexie planară);
- animație scheletală pentru personaje (glTF în loc de OBJ);
- frustum culling pe CPU pentru pădure;
- sunet ambiental (ploaie, vânt).

---

## 7. Referințe

> OBS din cerințe: fiecare referință trebuie să fie citată în text. Acum sunt citate prin [n] în capitolele 2 și 4.

1. Îndrumătoarele de laborator, Prelucrare Grafică, UTCN, Departamentul de Calculatoare (lab. 1–11).
2. J. de Vries, *LearnOpenGL*, https://learnopengl.com (capitolele Lighting, Light casters, Shadow Mapping, Instancing, Blending).
3. *The OpenGL 4.1 Core Profile Specification* și *The OpenGL Shading Language 4.10*, Khronos Group.
4. Documentațiile GLFW (https://www.glfw.org), GLEW (https://glew.sourceforge.net) și GLM (https://github.com/g-truc/glm).
5. tinyobjloader (https://github.com/tinyobjloader/tinyobjloader); stb_image și stb_easy_font (https://github.com/nothings/stb).
6. Tabelul de valori pentru atenuarea luminilor punctiforme (Ogre3D wiki, „Point Light Attenuation”), folosit și în laboratorul 8.
7. Funcțiile de ceață OpenGL (liniară, exp, exp²), din specificația OpenGL și din laboratorul 11.
8. *Blender 3.4 Python API Documentation*, https://docs.blender.org/api/3.4/
9. B. T. Phong, „Illumination for computer generated pictures”, *Communications of the ACM*, 18(6), 1975.
10. J. F. Blinn, „Models of light reflection for computer synthesized pictures”, *SIGGRAPH ’77*, 1977.
11. L. Williams, „Casting curved shadows on curved surfaces”, *SIGGRAPH ’78*, 1978.
12. W. T. Reeves, D. H. Salesin, R. L. Cook, „Rendering antialiased shadows with depth maps”, *SIGGRAPH ’87*, 1987.
13. Modelele 3D de pe Sketchfab, cu autorii și licențele lor: lista din `docs/surse.md`.
