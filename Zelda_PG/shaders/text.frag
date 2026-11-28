#version 410 core

out vec4 fColor;

uniform vec4 textColor;    // alpha < 1 for the semi-transparent panels

void main()
{
	fColor = textColor;
}
