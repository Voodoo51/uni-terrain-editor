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

uniform float lacunarity;
uniform float persistence;
uniform float scale;
uniform int octaves;
uniform float heightScale;
uniform float time;

out vec3 color;
out vec3 normal;
out vec2 uv;
out vec3 fragPos;
out vec3 viewPos;
out vec4 fragPosLightSpace;

const vec4 magic = vec4(1111.1111, 3141.5926, 2718.2818, 0);

float rand(float n){return fract(sin(n) * 43758.5453123);}
/*
vec2 dirs[10] = vec2[10](
    vec2(1, 0),
    vec2(-1, 0),
    vec2(0, 1),
    vec2(0, -1),
    vec2(1, 1),
    vec2(-1, 1),
    vec2(1, -1),
    vec2(-1, -1),
    vec2(1, 0.5),
    vec2(0.5, 1)
);
*/

uniform vec3 dirs[100];

float random (vec2 st) {
    return fract(sin(dot(st.xy,
                         vec2(12.9898,78.233)))*
        43758.5453123);
}

vec2 randomDirection2D() {
    // Use iTime for animation. Replace with a different seed for static randomness.
    float angle = fract(sin(dot((aPos.xz * 1000) ,vec2(12.9898,78.233))) * 43758.5453);
    return normalize(vec2(cos(angle * 6.28318530718), sin(angle * 6.28318530718)));
}

float EvalSines(vec3 pos)
{
    float sum = 0;
    float frequency = 1;
    float amplitude = 1;
    for(int o = 0; o < octaves; o++)
    {
        float rand1 = random(vec2((o + 1) * 1000)) * 2 - 1;
        float rand2 = random(vec2((o + 1) * 1000 + 100000)) * 2 - 1;
        vec2 dir = vec2(dirs[o].xy);//vec2(rand1, rand2);
        //vec2 dir = normalize(dirs[o]);
        //vec2 dir = normalize(vec2(rand((o+1) * 5000 + 100000), rand((o+1) * 5000 + 150000)));
        float sinSample = sin((dot(dir, vec2(pos.x, pos.z)) + time)/scale * frequency) * amplitude * heightScale;
        float expValue = pow(2.71828, sinSample);
        sum += expValue;
        amplitude *= persistence;
        frequency *= lacunarity;
    }

    return sum;
}
/*
float EvalCosines(vec3 pos)
{
    float sum = 0;
    float frequency = 1;
    float amplitude = 1;
    for(int o = 0; o < octaves; o++)
    {
        float cosSample = cos(dot(dir, vec2(pos.x, pos.z))/scale * frequency) * amplitude * heightScale;
        sum += cosSample;
        amplitude *= persistence;
        frequency *= lacunarity;
    }

    return sum;
}
*/

void main()
{
	//normal = mat3(transpose(inverse(model))) * normalize(aNormal);
    float ourWaveY = EvalSines(aPos);
    /*
    vec3 pos1 = aPos;
    pos1.x += 0.005;
    vec3 v1 = vec3(pos1.x, EvalSines(pos1), pos1.z);
    vec3 pos2 = aPos;
    pos2.z += 0.005;
    vec3 v2 = vec3(pos2.x, EvalSines(pos2), pos2.z);
    */
    //vec3 us = aPos;
    //us.y = ourWaveY;
    //normal = normalize(cross(v1 - us, v2 - us));

    //vec3 tangent = vec3(1, dX, 0);
    //vec3 biTangent = vec3(0, dZ, 1);
    //normal = -normalize(cross(tangent, biTangent));
	color = aColor;
    uv = aUV;
	fragPos = vec3(model * vec4(aPos, 1.0));
	fragPosLightSpace = lightSpaceMatrix * vec4(fragPos, 1.0);
	//viewPos = -view[3].xyz * mat3(view);
	viewPos = cameraPosition;
	gl_Position = projection * view * model * (vec4(aPos, 1.0) + vec4(0, ourWaveY, 0 , 0));
}