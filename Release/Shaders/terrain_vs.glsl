#version 430 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec2 aUv;

layout(std140) uniform ProjectionView
{
	mat4 projection;
	mat4 view;
};

uniform mat4 lightSpaceMatrix;
uniform mat4 model; 
uniform vec3 point;
uniform float size;
uniform float strength;
uniform sampler2D heightMap;
uniform int heightPreview;
uniform int heightOperation;

out vec3 color;
out vec3 normal;
out vec2 uv;
out vec4 fragPosLightSpace;
out vec3 fragPosLightSpaceWorldPos;
out vec3 viewPos;
out float inPointT;

/*
float smoothingKernel[25] = {
1, 1, 1, 1, 1,
1, 2, 2, 2, 1,
1, 2, 4, 2, 1,
1, 2, 2, 2, 1,
1, 1, 1, 1, 1};
*/

float smoothingKernel[25] = {
1, 4,  6,  4,  1,
4, 16, 24, 16, 4,
6, 24, 36, 24, 6,
4, 16, 24, 16, 4,
1, 4,  6,  4,  1};

void main()
{
    float height = texture(heightMap, aUv).r;
    vec4 worldPos = model * vec4(aPos + vec3(0, height, 0), 1.0);
    //inPointT = clamp(smoothstep(0.0, 1.0, 1.0 - distance(point, worldPos.xyz)/size), 0, 1);
    inPointT = clamp(smoothstep(0.0, 1.0, 1.0 - distance(point.xz, worldPos.xz)/size), 0, 1);
    if(heightPreview == 1)
    {
        if(heightOperation == 0)
        {
            height += inPointT * strength;
            worldPos = model * vec4(aPos + vec3(0, height, 0), 1.0);
        }
        else if(heightOperation == 1)
        {
            float sum = 0.0f;
            ivec2 texRes = textureSize(heightMap, 0);
            float texelSize = 1.0f / texRes.r;
            ivec2 p = ivec2(aUv * texRes);
            float weightSum = 0.0;
            for(int x = -2; x <= 2; x++)
            {
                for(int y = -2; y <= 2; y++)
                {
                    int k = (x + 2) * 5 + (y + 2);
                    sum += texelFetch(heightMap, p + ivec2(x,y), 0).r * smoothingKernel[k];
                    weightSum += smoothingKernel[k];
                    //sum += texture(heightMap, uv + vec2(x,y) * texelSize).r;
                }
            }
          
            sum /= weightSum;
            float alpha = 1.0 - exp(-strength * inPointT);
            //float alpha = strength / (1.0 + strength);
            height = mix(height, sum, alpha);
            //height = mix(height, sum, inPointT * strength);
            //float diff = sum - height;
            //height = height + diff * inPointT * (1.0 - exp(-strength)); 
            //height = height - (height - sum) * inPointT * strength;
            //height = mix(height, sum, strength * inPointT);
            worldPos = model * vec4(aPos + vec3(0, height, 0), 1.0);
        }
    }

    uv = aUv;
    fragPosLightSpaceWorldPos = vec3(worldPos);
    fragPosLightSpace = lightSpaceMatrix * worldPos;
    gl_Position =  projection * view * worldPos;
}
