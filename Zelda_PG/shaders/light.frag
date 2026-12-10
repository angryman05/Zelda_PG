#version 410 core

out vec4 fColor;

uniform vec3 cubeColor;

void main()
{
	fColor = vec4(cubeColor, 1.0f);
}
