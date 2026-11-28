//
//  SkyBox.hpp
//  Zelda_PG
//
//  Procedural sky: a cube around the camera whose color is computed in the
//  fragment shader from the view direction (gradient horizon -> zenith, sun / moon,
//  stars). No cubemap images are needed and the sun is always drawn exactly in the
//  direction of the directional light that casts the shadows.
//

#ifndef SkyBox_hpp
#define SkyBox_hpp

#if defined (__APPLE__)
    #define GL_SILENCE_DEPRECATION
    #include <OpenGL/gl3.h>
#else
    #define GLEW_STATIC
    #include <GL/glew.h>
#endif

#include <glm/glm.hpp>

#include "Shader.hpp"

namespace gps {

    class SkyBox {

    public:
        // creates the cube (VAO + VBO); call it after the OpenGL context exists
        void Load();
        // draws the sky behind everything that is already in the depth buffer
        void Draw(gps::Shader shader, glm::mat4 viewMatrix, glm::mat4 projectionMatrix);
        ~SkyBox();

    private:
        GLuint skyboxVAO = 0;
        GLuint skyboxVBO = 0;
    };
}

#endif /* SkyBox_hpp */
