//
//  Rain.hpp
//  Zelda_PG
//
//  Rain as a particle system computed entirely on the GPU.
//  The only geometry is ONE small rectangle (a rain streak, 4 vertices); it is drawn
//  thousands of times with glDrawArraysInstanced. Every copy (instance) is one raindrop:
//  the vertex shader (rain.vert) computes where the drop is from its number
//  (gl_InstanceID) and from the current time - nothing is stored or updated on the CPU,
//  so the cost does not depend on the number of drops on the CPU side and all the drops
//  are processed in parallel by the GPU.
//

#ifndef Rain_hpp
#define Rain_hpp

#if defined (__APPLE__)
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include "Shader.hpp"

namespace gps {

    class Rain {

    public:
        // creates the VAO / VBO of the rain streak
        void Init();
        // draws dropCount raindrops (the uniforms of the rain shader are set by the caller)
        void Draw(gps::Shader shader, int dropCount);
        ~Rain();

    private:
        GLuint vao = 0;
        GLuint vbo = 0;
    };
}

#endif /* Rain_hpp */
