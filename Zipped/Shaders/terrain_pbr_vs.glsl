#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform vec3 cameraPosition;
uniform mat4 lightSpaceMatrix;

uniform vec3 rockColor;
uniform vec3 grassColor;
uniform float a;
uniform float b;

out vec3 color;
out vec3 Normal;
out vec3 WorldPos;

void main()
{
	Normal = mat3(transpose(inverse(model))) * normalize(aNormal);

    float t = max(dot(vec3(0, 1, 0), Normal), 0.0f);
    float evaluedT = pow(t, a)/(pow(t, a) + pow(b - b * t, a)); 
    color = mix(rockColor, grassColor, evaluedT);

    WorldPos = vec3(model * vec4(aPos, 1.0));
    gl_Position =  projection * view * vec4(WorldPos, 1.0);
}