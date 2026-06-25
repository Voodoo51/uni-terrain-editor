#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in vec2 aUV;

out vec2 uv;
out vec3 WorldPos;
out vec3 Normal;
out vec3 color;
out vec3 camPos;

layout(std140) uniform ProjectionView
{
	mat4 projection;
	mat4 view;
};

uniform mat4 model;
uniform mat3 normalMatrix;

void main()
{
    uv = aUV;
    color = aColor;
    WorldPos = vec3(model * vec4(aPos, 1.0));
    Normal = transpose(inverse(mat3(model))) * aNormal;   
    mat3 R = mat3(view);
    vec3 t = view[3].xyz;
    camPos = -transpose(R) * t;    
    gl_Position =  projection * view * vec4(WorldPos, 1.0);
}