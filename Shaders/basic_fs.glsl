#version 430 core

out vec4 FragColor;

in vec3 normal;
in vec3 color;
in vec2 uv;
in vec3 fragPos;
in vec3 viewPos;

uniform vec3 uColor;

void main()
{
    FragColor = vec4(uColor, 1.0);
}
