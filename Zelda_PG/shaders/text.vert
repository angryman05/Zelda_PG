#version 410 core

// 2D text / panels over the scene (TextRenderer)
layout(location=0) in vec2 vPosition;   // in font units, from stb_easy_font

uniform mat4 projection;   // orthographic, in pixels (origin top-left)
uniform vec2 offset;       // where the text starts, in pixels
uniform float scale;       // pixels per font unit

void main()
{
	gl_Position = projection * vec4(offset + vPosition * scale, 0.0f, 1.0f);
}
