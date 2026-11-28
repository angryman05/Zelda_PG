#version 410 core

// Lab 9 - first pass: the scene is rendered from the light's point of view.
// Only the depth matters, so we only need the position.
layout(location=0) in vec3 vPosition;

uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;

void main()
{
	gl_Position = lightSpaceTrMatrix * model * vec4(vPosition, 1.0f);
}
