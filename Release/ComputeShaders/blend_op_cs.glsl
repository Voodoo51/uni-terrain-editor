#version 430

layout(local_size_x = 16, local_size_y = 16) in;

// Read input texture
layout(rgba32f, binding = 0) readonly uniform image2D inputTex;

// Write output texture
layout(rgba32f, binding = 1) writeonly uniform image2D outputTex;

layout (location = 0) uniform vec4 blendLayer; 
layout (location = 1) uniform vec2 point; 
layout (location = 2) uniform float worldSize;
layout (location = 3) uniform float brushSize;
layout (location = 4) uniform float strength; 

void main()
{
    ivec2 pixel = ivec2(gl_GlobalInvocationID.xy);
    vec2 uv = vec2(pixel) / vec2(imageSize(inputTex));
    vec4 blendData = imageLoad(inputTex, pixel);

    //h = h + 1.0;
    float inPointT = clamp(smoothstep(0.0, 1.0, 1.0 - distance(uv * worldSize, point) / brushSize), 0, 1);
    blendData = mix(blendData, blendLayer, inPointT * strength);
    blendData /= dot(blendData, vec4(1.0)); // normalize weights
    //blendData = clamp(blendData, vec4(0.0), vec4(1.0)));
    //vec4(clamp(strength * inPointT, maxHeight.x, maxHeight.y)
    imageStore(outputTex, pixel, blendData);
    //imageStore(outputTex, pixel, vec4(clamp(h + strength * inPointT, maxHeight.x, maxHeight.y), 0.0, 0.0, 0.0));
}
