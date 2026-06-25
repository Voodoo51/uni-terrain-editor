#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aUv;

layout(std140) uniform ProjectionView
{
	mat4 projection;
	mat4 view;
};

out vec3 fragPos;
uniform mat4 model; 
uniform mat4 lightSpaceMatrix;
uniform sampler2D heightMap;

void main()
{
    float height = texture(heightMap, aUv).r;
    vec4 worldPos = model * vec4(aPos + vec3(0, height, 0), 1.0);
    fragPos = vec3(worldPos);
    gl_Position = lightSpaceMatrix * worldPos;
    //gl_Position = projection * view * worldPos;
}
