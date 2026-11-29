# Biblioteci externe

Copiate din pachetul `OpenGL_dev_libs - Visual Studio 2022` folosit la laborator, ca proiectul să compileze imediat după clonare (`Zelda_PG.vcxproj` le caută relativ, în `$(ProjectDir)..\external\`). Sunt construite pentru **Visual Studio 2022, x64**.

| Bibliotecă | Versiune | Fișiere | Licență |
|---|---|---|---|
| GLFW | 3.4 | `include/GLFW/`, `lib/glfw3.lib` | zlib/libpng — https://www.glfw.org/license.html |
| GLEW | 2.x (static) | `include/GL/`, `lib/glew32s.lib` | Modified BSD + MIT — https://github.com/nigels-com/glew#copyright-and-licensing |
| GLM | 0.9.9 | `include/glm/` | MIT (sau Happy Bunny License) — https://github.com/g-truc/glm/blob/master/copying.txt |

Toate trei permit redistribuirea, cu păstrarea mențiunii de copyright a autorilor (vezi linkurile de mai sus).
