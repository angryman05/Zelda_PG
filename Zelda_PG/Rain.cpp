#include "Rain.hpp"

namespace gps {

    void Rain::Init() {
        // the 4 corners of a rain streak, as a triangle strip:
        //   x = -1 / +1 : the two sides (across the streak)
        //   y =  0 / 1  : the head of the drop (0) and the end of its tail (1)
        // the real size and orientation are computed in rain.vert
        float corners[] = {
            -1.0f, 0.0f,
             1.0f, 0.0f,
            -1.0f, 1.0f,
             1.0f, 1.0f,
        };
        glGenVertexArrays(1, &vao);
        glGenBuffers(1, &vbo);
        glBindVertexArray(vao);
        glBindBuffer(GL_ARRAY_BUFFER, vbo);
        glBufferData(GL_ARRAY_BUFFER, sizeof(corners), corners, GL_STATIC_DRAW);
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), (GLvoid*)0);
        glBindVertexArray(0);
    }

    void Rain::Draw(gps::Shader shader, int dropCount) {
        shader.useShaderProgram();
        glBindVertexArray(vao);
        // one draw call for all the drops: the same 4 vertices, dropCount times
        glDrawArraysInstanced(GL_TRIANGLE_STRIP, 0, 4, dropCount);
        glBindVertexArray(0);
    }

    Rain::~Rain() {
        glDeleteBuffers(1, &vbo);
        glDeleteVertexArrays(1, &vao);
    }
}
