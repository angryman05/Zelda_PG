#include "TextRenderer.hpp"

#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/type_ptr.hpp>

#include "stb_easy_font.h"

namespace gps {

    // stb_easy_font writes 4 vertices per quad, each: x, y, z (floats) + color (4 bytes)
    static const int VERTEX_SIZE = 16;

    void TextRenderer::Init() {
        vertexData.resize(MAX_QUADS * 4 * VERTEX_SIZE);

        // OpenGL core profile has no GL_QUADS: every quad (v0 v1 v2 v3) is drawn as two
        // triangles (v0 v1 v2) and (v0 v2 v3). The indices are always the same, so the
        // index buffer is filled only once
        std::vector<GLuint> indices;
        indices.reserve(MAX_QUADS * 6);
        for (GLuint q = 0; q < MAX_QUADS; q++) {
            GLuint b = q * 4;
            indices.insert(indices.end(), { b, b + 1, b + 2, b, b + 2, b + 3 });
        }

        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glGenBuffers(1, &ebo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, vertexData.size(), NULL, GL_DYNAMIC_DRAW);   // new text every frame
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(GLuint), &indices[0], GL_STATIC_DRAW);
        // only x and y are used (the color is a uniform)
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, VERTEX_SIZE, (GLvoid*)0);
        glBindVertexArray(0);
    }

    void TextRenderer::Begin(gps::Shader shader, int screenWidth, int screenHeight) {
        program = shader.shaderProgram;
        shader.useShaderProgram();
        // pixels, origin in the top-left corner, y downwards (like stb_easy_font)
        glm::mat4 projection = glm::ortho(0.0f, (float)screenWidth, (float)screenHeight, 0.0f);
        glUniformMatrix4fv(glGetUniformLocation(program, "projection"), 1, GL_FALSE, glm::value_ptr(projection));

        glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
        glDisable(GL_DEPTH_TEST);            // the text is always on top
        glDisable(GL_CULL_FACE);             // the y flip of the projection reverses the winding
        glEnable(GL_BLEND);                  // semi-transparent panels
        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
    }

    void TextRenderer::End() {
        glDisable(GL_BLEND);
        glEnable(GL_CULL_FACE);
        glEnable(GL_DEPTH_TEST);
    }

    void TextRenderer::DrawQuads(int quadCount, glm::vec2 offset, float scale, glm::vec4 color) {
        if (quadCount <= 0)
            return;
        glUniform2fv(glGetUniformLocation(program, "offset"), 1, glm::value_ptr(offset));
        glUniform1f(glGetUniformLocation(program, "scale"), scale);
        glUniform4fv(glGetUniformLocation(program, "textColor"), 1, glm::value_ptr(color));

        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferSubData(GL_ARRAY_BUFFER, 0, quadCount * 4 * VERTEX_SIZE, &vertexData[0]);
        glDrawElements(GL_TRIANGLES, quadCount * 6, GL_UNSIGNED_INT, 0);
        glBindVertexArray(0);
    }

    void TextRenderer::DrawText(const std::string& text, float x, float y, float scale, glm::vec4 color) {
        // stb_easy_font wants a modifiable char*, so it gets a copy of the text
        std::vector<char> str(text.begin(), text.end());
        str.push_back('\0');
        int quads = stb_easy_font_print(0.0f, 0.0f, &str[0], NULL, &vertexData[0], (int)vertexData.size());

        DrawQuads(quads, glm::vec2(x + scale, y + scale), scale, glm::vec4(0.0f, 0.0f, 0.0f, color.a * 0.8f));
        DrawQuads(quads, glm::vec2(x, y), scale, color);
    }

    void TextRenderer::DrawRect(float x, float y, float width, float height, glm::vec4 color) {
        // one quad in the same vertex format as stb_easy_font
        float corners[4][2] = { { 0, 0 }, { width, 0 }, { width, height }, { 0, height } };
        for (int i = 0; i < 4; i++) {
            float* v = (float*)&vertexData[i * VERTEX_SIZE];
            v[0] = corners[i][0];
            v[1] = corners[i][1];
            v[2] = 0.0f;
        }
        DrawQuads(1, glm::vec2(x, y), 1.0f, color);
    }

    float TextRenderer::TextWidth(const std::string& text, float scale) {
        std::vector<char> str(text.begin(), text.end());
        str.push_back('\0');
        return stb_easy_font_width(&str[0]) * scale;
    }

    float TextRenderer::TextHeight(const std::string& text, float scale) {
        std::vector<char> str(text.begin(), text.end());
        str.push_back('\0');
        return stb_easy_font_height(&str[0]) * scale;
    }

    TextRenderer::~TextRenderer() {
        glDeleteBuffers(1, &vbo);
        glDeleteBuffers(1, &ebo);
        glDeleteVertexArrays(1, &vao);
    }
}
