#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec3 aColor;
layout (location = 3) in vec2 aUV;

uniform mat4 projection;
uniform mat4 view;
uniform mat4 model;
uniform vec3 cameraPosition;
uniform mat4 lightSpaceMatrix;

out vec3 color;
out vec3 normal;
out vec2 uv;
out vec3 fragPos;
out vec3 viewPos;
out vec4 fragPosLightSpace;

void main()
{
	normal = mat3(transpose(inverse(model))) * normalize(aNormal);
	color = aColor;
    uv = aUV;
	fragPos = vec3(model * vec4(aPos, 1.0));
	fragPosLightSpace = lightSpaceMatrix * vec4(fragPos, 1.0);
	//viewPos = -view[3].xyz * mat3(view);
	viewPos = cameraPosition;
	gl_Position = projection * view * model * vec4(aPos, 1.0);
}