#ifndef Model3D_hpp
#define Model3D_hpp

#include "Mesh.hpp"

#include "tiny_obj_loader.h"
#include "stb_image.h"

#include <iostream>
#include <string>
#include <vector>
#include <cfloat>

namespace gps {

    class Model3D {

    public:
        ~Model3D();

		void LoadModel(std::string fileName);

		void LoadModel(std::string fileName, std::string basePath);

		void Draw(gps::Shader shaderProgram);

		// instancing: the same model drawn many times with one draw call, each copy
		// with its own model matrix. The matrices go into a VBO, read by the vertex
		// shader as attribute 3 (a mat4 = 4 vec4 attributes, locations 3..6) that
		// advances once per instance (glVertexAttribDivisor = 1), not once per vertex
		void SetupInstancing(const std::vector<glm::mat4>& modelMatrices);
		void DrawInstanced(gps::Shader shaderProgram);
		GLsizei getInstanceCount() { return instanceCount; }

		// Axis-aligned bounding box of the model (in object space)
		glm::vec3 getMinBounds() { return minBounds; }
		// false if the .obj file could not be read (the model has nothing to draw)
		bool IsLoaded() { return !meshes.empty(); }
		glm::vec3 getMaxBounds() { return maxBounds; }

    private:
		// Component meshes - group of objects
        std::vector<gps::Mesh> meshes;
		// Associated textures
        std::vector<gps::Texture> loadedTextures;
		// Bounding box
		glm::vec3 minBounds = glm::vec3(FLT_MAX);
		glm::vec3 maxBounds = glm::vec3(-FLT_MAX);
		// per-instance model matrices (see SetupInstancing)
		GLuint instanceVBO = 0;
		GLsizei instanceCount = 0;

		// Does the parsing of the .obj file and fills in the data structure
		void ReadOBJ(std::string fileName, std::string basePath);

		// Retrieves a texture associated with the object - by its name and type
		gps::Texture LoadTexture(std::string path, std::string type);

		// Reads the pixel data from an image file and loads it into the video memory
		GLuint ReadTextureFromFile(const char* file_name);
    };
}

#endif /* Model3D_hpp */
