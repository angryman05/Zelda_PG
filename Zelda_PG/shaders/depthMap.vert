#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=2) in vec2 vTexCoords;
layout(location=3) in mat4 instanceModel;   

out vec2 fTexCoords;

uniform mat4 lightSpaceTrMatrix;
uniform mat4 model;
uniform int useInstancing;
uniform float time;
uniform float windStrength;

// wind: the tree bends more the higher the vertex is (h^2, the trunk base does not
// move); the phase depends on the tree position, so the trees do not move together.
// The same function is in depthMap.vert, so the shadows move with the trees
vec3 windSway(float h, vec3 treePos)
{
	float phase = dot(treePos.xz, vec2(0.37f, 0.23f));
	float s = windStrength * 0.003f * h * h * (sin(time * 1.7f + phase) + 0.3f * sin(time * 4.1f + 2.0f * phase));
	return vec3(s, 0.0f, 0.6f * s);
}

void main()
{
	vec4 worldPos;
	if (useInstancing == 1) {
		worldPos = instanceModel * vec4(vPosition, 1.0f);
		worldPos.xyz += windSway(vPosition.y, instanceModel[3].xyz);
	} else {
		worldPos = model * vec4(vPosition, 1.0f);
	}
	fTexCoords = vTexCoords;
	gl_Position = lightSpaceTrMatrix * worldPos;
}
