#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;   // lab 9: position in the light's clip space

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;
uniform mat4 lightSpaceTrMatrix;  // the same matrix used to build the shadow map

void main() 
{
	//compute eye space coordinates (lighting is computed per pixel - Phong shading)
	fPosEye = view * model * vec4(vPosition, 1.0f);
	fNormal = normalize(normalMatrix * vNormal);
	fTexCoords = vTexCoords;

	// lab 9: the fragment must be compared with the shadow map in the light's
	// reference frame, so it is transformed exactly like in the depth pass
	fragPosLightSpace = lightSpaceTrMatrix * model * vec4(vPosition, 1.0f);

	gl_Position = projection * fPosEye;
}
