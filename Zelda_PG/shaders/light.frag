#version 410 core

// draws the light sources (lantern flames, later Navi) with a constant color:
// they emit light, so they are not lit themselves
out vec4 fColor;

uniform vec3 cubeColor;

void main()
{
	fColor = vec4(cubeColor, 1.0f);
}
