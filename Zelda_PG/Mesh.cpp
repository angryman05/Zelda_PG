#include "Mesh.hpp"
namespace gps {

	/* Mesh Constructor */
	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures) {

		this->vertices = vertices;
		this->indices = indices;
		this->textures = textures;
		//default material (used when the .mtl file is missing)
		this->material.ambient = glm::vec3(0.2f);
		this->material.diffuse = glm::vec3(0.8f);
		this->material.specular = glm::vec3(0.5f);

		this->setupMesh();
	}

	Mesh::Mesh(std::vector<Vertex> vertices, std::vector<GLuint> indices, std::vector<Texture> textures, Material material) {

		this->vertices = vertices;
		this->indices = indices;
		this->textures = textures;
		this->material = material;

		this->setupMesh();
	}

	Buffers Mesh::getBuffers() {
	    return this->buffers;
	}

	/* Mesh drawing function - also applies associated textures */
	void Mesh::Draw(gps::Shader shader, GLsizei instanceCount)	{

		shader.useShaderProgram();

		//material properties (used when the mesh has no lighting maps)
		glUniform3fv(glGetUniformLocation(shader.shaderProgram, "materialAmbient"), 1, &this->material.ambient[0]);
		glUniform3fv(glGetUniformLocation(shader.shaderProgram, "materialDiffuse"), 1, &this->material.diffuse[0]);
		glUniform3fv(glGetUniformLocation(shader.shaderProgram, "materialSpecular"), 1, &this->material.specular[0]);

		//set textures (lighting maps)
		int hasDiffuseMap = 0;
		int hasSpecularMap = 0;
		for (GLuint i = 0; i < textures.size(); i++) {

			glActiveTexture(GL_TEXTURE0 + i);
			glUniform1i(glGetUniformLocation(shader.shaderProgram, this->textures[i].type.c_str()), i);
			glBindTexture(GL_TEXTURE_2D, this->textures[i].id);

			if (this->textures[i].type == "diffuseTexture") hasDiffuseMap = 1;
			if (this->textures[i].type == "specularTexture") hasSpecularMap = 1;
		}
		glUniform1i(glGetUniformLocation(shader.shaderProgram, "hasDiffuseMap"), hasDiffuseMap);
		glUniform1i(glGetUniformLocation(shader.shaderProgram, "hasSpecularMap"), hasSpecularMap);

		glBindVertexArray(this->buffers.VAO);
		if (instanceCount > 0)
			glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)this->indices.size(), GL_UNSIGNED_INT, 0, instanceCount);
		else
			glDrawElements(GL_TRIANGLES, (GLsizei)this->indices.size(), GL_UNSIGNED_INT, 0);
		glBindVertexArray(0);

        for(GLuint i = 0; i < this->textures.size(); i++) {

            glActiveTexture(GL_TEXTURE0 + i);
            glBindTexture(GL_TEXTURE_2D, 0);
        }

    }

	// Initializes all the buffer objects/arrays
	void Mesh::setupMesh() {

		// Create buffers/arrays
		glGenVertexArrays(1, &this->buffers.VAO);
		glGenBuffers(1, &this->buffers.VBO);
		glGenBuffers(1, &this->buffers.EBO);

		glBindVertexArray(this->buffers.VAO);
		// Load data into vertex buffers
		glBindBuffer(GL_ARRAY_BUFFER, this->buffers.VBO);
		glBufferData(GL_ARRAY_BUFFER, this->vertices.size() * sizeof(Vertex), &this->vertices[0], GL_STATIC_DRAW);

		glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, this->buffers.EBO);
		glBufferData(GL_ELEMENT_ARRAY_BUFFER, this->indices.size() * sizeof(GLuint), &this->indices[0], GL_STATIC_DRAW);

		// Set the vertex attribute pointers
		// Vertex Positions
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)0);
		// Vertex Normals
		glEnableVertexAttribArray(1);
		glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, Normal));
		// Vertex Texture Coords
		glEnableVertexAttribArray(2);
		glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(Vertex), (GLvoid*)offsetof(Vertex, TexCoords));

		glBindVertexArray(0);
	}
}
