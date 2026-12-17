#version 430

layout(local_size_x = 16, local_size_y = 16) in;

// Read input texture
layout(r32f, binding = 0) readonly uniform image2D inputTex;
//layout(binding = 0) uniform sampler2D inputTex;

// Write output texture
layout(r32f, binding = 1) writeonly uniform image2D outputTex;

layout (location = 0) uniform vec2 point;
layout (location = 1) uniform vec2 maxHeight;
layout (location = 2) uniform float worldSize;
layout (location = 3) uniform float brushSize;
layout (location = 4) uniform float strength;
layout (location = 5) uniform int heightOperation;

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
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    ivec2 texRes = imageSize(inputTex);
    //ivec2 texRes = textureSize(inputTex, 0);
    vec2 uv = vec2(pixel) / vec2(texRes);
    float h = imageLoad(inputTex, pixel).r;
    //float h = texture(inputTex, uv).r;

    //h = h + 1.0;
    float inPointT = clamp(smoothstep(0.0, 1.0, 1.0 - distance(uv * worldSize, point) / brushSize), 0, 1);
    float data = 0;
    if(heightOperation == 0)//height add/subtract
    {
        data = h + strength * inPointT;
    }
    else if(heightOperation == 1)//smooth
    {
        float sum = 0.0f;
        float weightSum = 0.0f; 
        for(int x = -2; x <= 2; x++)
        {
            for(int y = -2; y <= 2; y++)
            {
                int k = (x + 2) * 5 + (y + 2);
                ivec2 p = clamp(pixel + ivec2(x,y), ivec2(0), texRes-1);
                sum += imageLoad(inputTex, p).r * smoothingKernel[k];
                weightSum += smoothingKernel[k];
                //sum += texelFetch(inputTex, p, 0).r;
            }
        }

        sum /= weightSum;
        float alpha = 1.0 - exp(-strength * inPointT);
        //float alpha = strength / (1.0 + strength);
        //data = mix(h, sum, alpha + mix(0.0f, 0.2f, strength));
        data = mix(h, sum, strength * inPointT);
        //data = mix(h, sum, inPointT * strength);
        //float diff = sum - h;
        //data = h + diff * inPointT * (1.0 - exp(-strength));//h - (h - sum) * inPointT * strength;
        //data = mix(h, sum, inPointT * strength);//strength * inPointT);
    } 
    
    data = clamp(data, maxHeight.x, maxHeight.y);
    imageStore(outputTex, pixel, vec4(data, 0.0, 0.0, 0.0));
}
