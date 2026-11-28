#version 410 core

// Lab 9: in OpenGL 4 a fragment shader is required while rasterization is on.
// The color is thrown away (glDrawBuffer(GL_NONE)), the depth is written automatically.
in vec2 fTexCoords;

out vec4 fColor;

// set by Mesh::Draw, like for the lighting shader
uniform sampler2D diffuseTexture;
uniform int hasDiffuseMap;

void main()
{
	// alpha test, the same as in basic.frag: the transparent part of the leaf texture
	// writes no depth, so light passes between the leaves
	if (hasDiffuseMap == 1 && texture(diffuseTexture, fTexCoords).a < 0.5f)
		discard;
	fColor = vec4(1.0f);
}
