//
//  TextRenderer.hpp
//  Zelda_PG
//
//  Text and semi-transparent panels drawn over the scene (the list of controls
//  shown with Tab, the selected object, the music, the camera position).
//
//  The letters come from stb_easy_font.h (public domain, same author as stb_image):
//  it turns a string into small rectangles (quads), one for every segment of every
//  letter - no font texture is needed. We put the quads into a VBO and draw them as
//  triangles, with an orthographic projection in pixels (origin top-left, y down).
//

#ifndef TextRenderer_hpp
#define TextRenderer_hpp

#if defined (__APPLE__)
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <glm/glm.hpp>
#include <string>
#include <vector>

#include "Shader.hpp"

namespace gps {

    class TextRenderer {

    public:
        void Init();
        // sets the projection (in pixels) and the OpenGL state for 2D drawing
        void Begin(gps::Shader shader, int screenWidth, int screenHeight);
        // restores the state for the 3D scene
        void End();

        // (x, y) = top-left corner in pixels; scale = size of one font pixel
        // (the font is ~12 units tall). A dark copy shifted by one font pixel is
        // drawn first, so the text is readable on any background
        void DrawText(const std::string& text, float x, float y, float scale, glm::vec4 color);
        void DrawRect(float x, float y, float width, float height, glm::vec4 color);
        float TextWidth(const std::string& text, float scale);
        float TextHeight(const std::string& text, float scale);

        ~TextRenderer();

    private:
        void DrawQuads(int quadCount, glm::vec2 offset, float scale, glm::vec4 color);

        static const int MAX_QUADS = 10000;
        GLuint vao = 0, vbo = 0, ebo = 0;
        GLuint program = 0;
        std::vector<char> vertexData;      // filled by stb_easy_font_print
    };
}

#endif /* TextRenderer_hpp */
