#version 410 core

in float fAlong;
in float fDistance;
in float fWorldY;

out vec4 fColor;

uniform vec3 rainColor;      // lit by the sun / moon (set from C++)
uniform float rainOpacity;   // 0 .. 1, the rain starts and stops gradually
uniform float boxSize;
uniform int fogEnabled;
uniform float fogDensity;
uniform vec3 fogColor;

void main()
{
	// no rain below the ground
	if (fWorldY < 0.0f)
		discard;

	// the head of the drop is the most visible, the tail fades out; the drops near the
	// edge of the rain box fade out too, so the box itself is never visible
	float alpha = (1.0f - fAlong) * (1.0f - smoothstep(0.3f * boxSize, 0.5f * boxSize, fDistance));
	//drops right in front of the camera would be huge bright stripes: fade them out too
	alpha *= smoothstep(0.5f, 3.0f, fDistance);
	alpha *= 0.35f * rainOpacity;
	if (alpha < 0.005f)
		discard;

	// the same fog as the rest of the scene
	vec3 color = rainColor;
	if (fogEnabled == 1) {
		float fogFactor = clamp(exp(-pow(fDistance * fogDensity, 2.0f)), 0.0f, 1.0f);
		color = mix(fogColor, color, fogFactor);
	}

	fColor = vec4(color, alpha);
}
