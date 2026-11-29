#version 410 core

// One raindrop per instance. Its position is a function of gl_InstanceID and time only,
// so the drops need no memory and no update on the CPU (see Rain.hpp).
layout(location=0) in vec2 vCorner;   // x: -1 / 1 across the streak, y: 0 head / 1 tail

out float fAlong;       // 0 at the head of the drop, 1 at the end of the tail
out float fDistance;    // distance from the camera (fog, fading at the edge of the box)
out float fWorldY;      // height in the world (drops below the ground are hidden)

uniform mat4 view;
uniform mat4 projection;
uniform vec3 cameraPos;      // world space
uniform float time;          // seconds
uniform float windStrength;  // 0 .. 4 (+ / - keys), the drops are blown sideways
uniform float boxSize;       // the rain fills a box of boxSize x boxHeight x boxSize
uniform float boxHeight;     // around the camera
uniform float fallSpeed;     // m/s

// pseudo-random number in [0, 1) for a given seed (the same seed -> the same number)
float hash(float n)
{
	return fract(sin(n) * 43758.5453f);
}

void main()
{
	float id = float(gl_InstanceID);
	// a random start position in the box and a random speed, fixed for every drop
	vec3 seed = vec3(hash(id * 1.17f), hash(id * 2.31f + 4.1f), hash(id * 3.73f + 9.7f));
	float speed = fallSpeed * (0.8f + 0.4f * hash(id * 5.9f));
	vec3 velocity = vec3(1.5f * windStrength, -speed, 0.8f * windStrength);

	// vertical: the drop falls and starts again at the top when it reaches the bottom
	// of the box (mod) -> an endless rain made of a fixed number of drops
	vec3 p;
	p.y = cameraPos.y + 0.5f * boxHeight - mod(time * speed + seed.y * boxHeight, boxHeight);

	// horizontal: the position in the world (start + wind) is wrapped into a box that
	// follows the camera. The drops stay in place in the world when the camera moves
	// (they do not "slide" with it), and the box is always full around the viewer
	vec2 world = seed.xz * boxSize + velocity.xz * time;
	p.xz = cameraPos.xz + mod(world - cameraPos.xz, boxSize) - 0.5f * boxSize;

	// the streak: along the direction of fall (motion blur of a fast drop), as wide as a
	// thin line, and turned to face the camera (otherwise it would be invisible edge-on)
	vec3 fallDir = normalize(velocity);
	vec3 side = normalize(cross(fallDir, cameraPos - p));
	const float LENGTH = 0.6f;
	const float WIDTH = 0.015f;
	vec3 pos = p + side * (vCorner.x * WIDTH) - fallDir * (vCorner.y * LENGTH);

	fAlong = vCorner.y;
	fDistance = length(cameraPos - pos);
	fWorldY = pos.y;
	gl_Position = projection * view * vec4(pos, 1.0f);
}
