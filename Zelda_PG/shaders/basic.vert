#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;
layout(location=3) in mat4 instanceModel;   

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;   
out vec3 fPosWorld;           // world position 

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;
uniform mat4 lightSpaceTrMatrix;  // the same matrix used to build the shadow map
uniform int useInstancing;        // 1 = take the model matrix from instanceModel
uniform float time;               // seconds, for the wind
uniform float windStrength;       // 0 .. 4 (+ / - keys)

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
		fNormal = normalize(mat3(view * instanceModel) * vNormal);
	} else {
		worldPos = model * vec4(vPosition, 1.0f);
		fNormal = normalize(normalMatrix * vNormal);
	}
	fPosWorld = worldPos.xyz;

	fPosEye = view * worldPos;
	fTexCoords = vTexCoords;

	fragPosLightSpace = lightSpaceTrMatrix * worldPos;

	gl_Position = projection * fPosEye;
}
