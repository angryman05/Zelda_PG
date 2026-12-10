#version 410 core

layout(location=0) in vec2 vCorner;   

out float fAlong;       
out float fDistance;    
out float fWorldY;      

uniform mat4 view;
uniform mat4 projection;
uniform vec3 cameraPos;      
uniform float time;          
uniform float windStrength;  
uniform float boxSize;       
uniform float boxHeight;     
uniform float fallSpeed;     

float hash(float n)
{
	return fract(sin(n) * 43758.5453f);
}

void main()
{
	float id = float(gl_InstanceID);
	vec3 seed = vec3(hash(id * 1.17f), hash(id * 2.31f + 4.1f), hash(id * 3.73f + 9.7f));
	float speed = fallSpeed * (0.8f + 0.4f * hash(id * 5.9f));
	vec3 velocity = vec3(1.5f * windStrength, -speed, 0.8f * windStrength);

	vec3 p;
	p.y = cameraPos.y + 0.5f * boxHeight - mod(time * speed + seed.y * boxHeight, boxHeight);

	vec2 world = seed.xz * boxSize + velocity.xz * time;
	p.xz = cameraPos.xz + mod(world - cameraPos.xz, boxSize) - 0.5f * boxSize;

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
