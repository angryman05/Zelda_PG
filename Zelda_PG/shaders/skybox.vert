#version 410 core

layout(location=0) in vec3 vPosition;

out vec3 skyDir;   // direction from the camera towards this point of the sky (world space)

uniform mat4 view;         // without translation (see SkyBox::Draw)
uniform mat4 projection;

void main()
{
	skyDir = vPosition;
	vec4 pos = projection * view * vec4(vPosition, 1.0f);
	// z = w -> after the perspective divide the depth is 1.0 (far plane),
	// so the sky is always behind all the objects
	gl_Position = pos.xyww;
}
