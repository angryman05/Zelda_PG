#version 410 core

in vec3 skyDir;

out vec4 fColor;

uniform vec3 sunDir;      // direction TOWARDS the sun / moon (world space) = lightDir from C++
uniform vec3 sunColor;    // color of the directional light
uniform int isNight;
uniform int fogEnabled;
uniform vec3 fogColor;    // the same as in basic.frag
uniform float fogDensity;
uniform float skyDim;     // 0 = clear sky, > 0 = darker sky while it rains
uniform float lightningFlash;   // 0 .. 1, the sky lights up for a moment

// pseudo-random number in [0,1) for a 3D cell - used for the stars
float hash(vec3 p)
{
	return fract(sin(dot(p, vec3(12.9898f, 78.233f, 45.164f))) * 43758.5453f);
}

void main()
{
	vec3 d = normalize(skyDir);
	vec3 s = normalize(sunDir);
	float h = d.y;                        // height above the horizon: -1 .. 1
	float sunAmount = max(dot(d, s), 0.0f);   // 1 when looking straight at the sun

	// colors in linear space (GL_FRAMEBUFFER_SRGB converts them when writing)
	vec3 zenith, horizon, below;
	if (isNight == 0) {
		zenith  = vec3(0.07f, 0.04f, 0.18f);    // violet
		horizon = vec3(0.85f, 0.32f, 0.12f);    // orange
		below   = vec3(0.12f, 0.06f, 0.08f);
		// the horizon is more intense (yellow-orange) on the sun's side
		horizon = mix(horizon, vec3(1.0f, 0.55f, 0.2f), pow(sunAmount, 4.0f));
	} else {
		zenith  = vec3(0.003f, 0.004f, 0.015f);
		horizon = vec3(0.02f, 0.03f, 0.07f);
		below   = vec3(0.005f);
	}

	// vertical gradient: pow < 1 keeps the warm color only in a band near the horizon
	vec3 color;
	if (h >= 0.0f)
		color = mix(horizon, zenith, pow(h, 0.45f));
	else
		color = mix(horizon, below, clamp(-h * 4.0f, 0.0f, 1.0f));

	// glow around the sun / moon + the disc itself (smoothstep = soft edge)
	float glow = pow(sunAmount, isNight == 0 ? 12.0f : 60.0f) * 0.5f;
	float discSize = isNight == 0 ? 0.9993f : 0.9996f;
	float disc = smoothstep(discSize, discSize + 0.0002f, sunAmount);
	vec3 discColor = isNight == 0 ? vec3(1.0f, 0.85f, 0.6f) : vec3(0.85f, 0.9f, 1.0f);
	color += sunColor * glow + discColor * disc;

	// stars at night: the sphere of directions is divided in small cells and a few
	// of them (random) are lit; they fade towards the horizon
	if (isNight == 1 && h > 0.0f) {
		vec3 cell = floor(d * 600.0f);
		float n = hash(cell);
		if (n > 0.997f)
			color += vec3(0.6f) * ((n - 0.997f) / 0.003f) * smoothstep(0.0f, 0.3f, h);
	}

	// with fog, the sky near the horizon fades to the fog color, so the far
	// (completely fogged) mountains blend into the sky instead of ending in a hard line
	if (fogEnabled == 1) {
		float haze = 1.0f - smoothstep(-0.02f, 0.25f, h);
		// thick fog (5 / 6 keys) hides the whole sky, not only the horizon:
		// at the default density (0.0055) this term is 0, at 0.035 and above it is 1
		float thick = clamp((fogDensity - 0.0055f) / 0.03f, 0.0f, 1.0f);
		color = mix(color, fogColor, max(0.9f * haze, thick));
	}

	// rain: the sky is covered by clouds, so it is darker
	color *= 1.0f - skyDim;
	// lightning: for a moment the whole sky (the clouds) is lit, bluish white
	color = mix(color, vec3(0.75f, 0.8f, 0.95f), 0.6f * lightningFlash);

	fColor = vec4(min(color, 1.0f), 1.0f);
}
