#version 430 core
layout (location = 0) in vec3 aPos;

out vec3 localPos;

layout(std140) uniform ProjectionView
{
	mat4 projection;
	mat4 view;
};

void main()
{
    localPos = aPos;  
    gl_Position =  projection * view * vec4(localPos, 1.0);
}