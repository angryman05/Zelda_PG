#version 410 core

layout(location=0) in vec3 vPosition;
layout(location=1) in vec3 vNormal;
layout(location=2) in vec2 vTexCoords;
layout(location=3) in mat4 instanceModel;   // per-instance model matrix (trees, locations 3..6)

out vec3 fNormal;
out vec4 fPosEye;
out vec2 fTexCoords;
out vec4 fragPosLightSpace;   // lab 9: position in the light's clip space
out vec3 fPosWorld;           // world position (the lake is cut out as a circle in world space)

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform	mat3 normalMatrix;
uniform mat4 lightSpaceTrMatrix;  // the same matrix used to build the shadow map
uniform int useInstancing;        // 1 = take the model matrix from instanceModel
uniform float time;               // seconds, for the wind
uniform float windStrength;       // 0 .. 4 (+ / - keys)
uniform int waterMode;            // 1 = the lake: animated waves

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
		// the trees only have uniform scale, so mat3(view * model) keeps the normals
		// perpendicular (it can change their length -> normalize)
		fNormal = normalize(mat3(view * instanceModel) * vNormal);
	} else {
		worldPos = model * vec4(vPosition, 1.0f);
		fNormal = normalize(normalMatrix * vNormal);
	}

	if (waterMode == 1) {
		// waves: the height is a sum of two travelling sine waves, h(x, z, t).
		// The surface normal of y = h(x, z) is (-dh/dx, 1, -dh/dz), so the analytic
		// derivatives tilt the mesh normal and the highlights move with the waves
		float x = worldPos.x, z = worldPos.z;
		const float A = 0.035f;
		float p1 = 1.3f * x + 1.6f * time;
		float p2 = 1.7f * z + 1.1f * time + 0.5f * x;
		worldPos.y += A * (sin(p1) + sin(p2));
		float dhdx = A * (1.3f * cos(p1) + 0.5f * cos(p2));
		float dhdz = A * 1.7f * cos(p2);
		vec3 nWorld = normalize(transpose(inverse(mat3(model))) * vNormal);
		nWorld = normalize(nWorld + vec3(-dhdx, 0.0f, -dhdz) * 4.0f);
		fNormal = normalize(mat3(view) * nWorld);
	}
	fPosWorld = worldPos.xyz;

	//compute eye space coordinates (lighting is computed per pixel - Phong shading)
	fPosEye = view * worldPos;
	fTexCoords = vTexCoords;

	// lab 9: the fragment must be compared with the shadow map in the light's
	// reference frame, so it is transformed exactly like in the depth pass
	fragPosLightSpace = lightSpaceTrMatrix * worldPos;

	gl_Position = projection * fPosEye;
}
