#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aUv;

layout(std140) uniform ProjectionView
{
	mat4 projection;
	mat4 view;
};

uniform mat4 model;
uniform float maxHeight;
uniform sampler2D heightMap;

//out vec4 clipPos;
out vec3 worldPos;

void main()
{
    //vec4 _clipPos = projection * view * model * vec4(aPos, 1.0); 
    //clipPos = _clipPos;
    float height = texture(heightMap, aUv).r;
    vec4 _worldPos = model * vec4(aPos + vec3(0, height, 0), 1.0);
    worldPos = _worldPos.xyz;
    gl_Position = projection * view * _worldPos;
}
