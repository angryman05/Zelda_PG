#version 410 core

// Lab 9: in OpenGL 4 a fragment shader is required while rasterization is on.
// The color is thrown away (glDrawBuffer(GL_NONE)), the depth is written automatically.
out vec4 fColor;

void main()
{
	fColor = vec4(1.0f);
}
