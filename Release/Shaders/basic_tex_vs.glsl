#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aUV;
layout (location = 3) in mat4 aInstance;

out vec2 uv;

layout(std140) uniform ProjectionView
{
	mat4 projection;
	mat4 view;
};

uniform mat4 model;

void main()
{
    uv = aUV;  
    gl_Position =  projection * view * aInstance * vec4(aPos, 1.0);
}
