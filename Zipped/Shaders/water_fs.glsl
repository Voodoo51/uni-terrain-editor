#version 430 core

out vec4 FragColor;

#define MAX_NUMBER_OF_POINT_LIGHTS 25

in vec3 normal;
in vec3 color;
in vec2 uv;
in vec3 fragPos;
in vec4 fragPosLightSpace;
in vec3 viewPos;

struct Material
{
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    vec3 emmision;
    float shininess;
};

struct DirectionalLight
{
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;

    vec3 direction;
};

struct PointLight
{
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    
    vec3 position;
};

uniform sampler2D shadowMap;
uniform vec3 lightPos;

uniform int currentLightCount;
uniform PointLight pointLights[MAX_NUMBER_OF_POINT_LIGHTS];
uniform DirectionalLight directionalLight;
uniform Material material;

uniform float constant;
uniform float linear;
uniform float quadratic;

uniform float lacunarity;
uniform float persistence;
uniform float scale;
uniform int octaves;
uniform float heightScale;
uniform float foamMin;
uniform float foamMax;
uniform float time;

uniform vec3 dirs[100];

float random (vec2 st) {
    return fract(sin(dot(st.xy,
                         vec2(12.9898,78.233)))*
        43758.5453123);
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

float ShadowCalculation()
{
    
    // perform perspective divide
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    // transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;

    // get closest depth value from light's perspective (using [0,1] range fragPosLight as coords)
    float closestDepth = texture(shadowMap, projCoords.xy).r; 
    // get depth of current fragment from light's perspective
    float currentDepth = projCoords.z;
    //float currentDepth = linearDepth;
    // calculate bias (based on depth map resolution and slope)
    vec3 normal = normalize(normal);
    vec3 lightDir = normalize(lightPos - fragPos);
    //float bias = max(0.0005 * (1.0 - dot(normal, lightDir)), 0.00005);
    float slopeScale = 0.01; // tweak this
    float minBias = 0.001;
    float bias = max(slopeScale * (1.0 - dot(normal, lightDir)), minBias);    //float bias = 0.001;
    // check whether current frag pos is in shadow
    //float shadow = currentDepth - bias > closestDepth  ? 1.0 : 0.0;
    //return shadow;
    // PCF
    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    //float bias = max(1.0 * (texelSize.x) * (1.0 - dot(normal, lightDir)), 0.00005);
    for(int x = -1; x <= 1; ++x)
    {
        for(int y = -1; y <= 1; ++y)
        {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r; 
            shadow += currentDepth - bias > pcfDepth  ? 1.0 : 0.0;        
        }    
    }
    shadow /= 9.0;
    
    // keep the shadow at 0.0 when outside the far_plane region of the light's frustum.
    if(projCoords.z > 1.0)
    {
        shadow = 0.0;
    }

    /*
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords.z = clamp(projCoords.z, 0.0, 1.0);
    // transform to [0,1] range
    projCoords = projCoords * 0.5 + 0.5;
    vec2 moments = texture(shadowMap, projCoords.xy).rg;
    float mean = moments.x;
    float meanSq = moments.y;
    float variance = max(meanSq - mean * mean, 0.00002);

    float z = projCoords.z;
    float linearDepth = (2.0 * near * far) / (far + near - (2.0 * z - 1.0) * (far - near));
    float d = linearDepth - mean;
    float p = variance / (variance + d * d);
    float shadow = clamp(p, 0.0, 1.0);
    */

    return shadow;
}

vec3 CalculateDirLight(vec3 normal, vec3 color)
{
    vec3 lightDir = normalize(directionalLight.direction);
    vec3 viewDir = normalize(viewPos - fragPos);   
    vec3 halfway = normalize(lightDir + viewDir);

    float diffuseIntensity  = max(dot(normal, lightDir), 0);
    float specularIntensity = max(dot(normal, halfway), 0);
    specularIntensity = max(specularIntensity*diffuseIntensity, 0);

    float fresnelPower = 5;
    float fresnelFactor = max(dot(halfway, viewDir), 0);
    fresnelFactor = 1.0 - fresnelFactor;
    fresnelFactor = pow(fresnelFactor, fresnelPower);
    
    float rimLightPower = 16;
    float rimLightFactor = max(dot(normal, viewDir), 0);
    rimLightFactor = 1.0 - rimLightFactor;
    rimLightFactor = pow(rimLightFactor, rimLightPower); 

    vec3 ambient = material.ambient * directionalLight.ambient;
    vec3 diffuse = material.diffuse * directionalLight.diffuse * diffuseIntensity;
    vec3 specularFresnel = mix(material.specular, vec3(1.0), fresnelFactor);
    //vec3 specular = specularFresnel * directionalLight.specular * pow(specularIntensity, material.shininess);
    vec3 specular = directionalLight.specular * pow(specularIntensity, material.shininess);

    float shadow = 1.0 - ShadowCalculation();
    
    return (ambient + diffuse + specular) * color;// * shadow; 
}

vec3 CalculatePointLight(PointLight pointLight, vec3 normal, vec3 color)
{
    vec3 lightDir = normalize(pointLight.position - fragPos);
    vec3 viewDir = normalize(viewPos - fragPos);   
    vec3 halfway = normalize(lightDir + viewDir);

    float diffuseIntensity  = max(dot(normal, lightDir), 0.0);
    float specularIntensity = max(dot(normal, halfway), 0.0);
    specularIntensity = max(specularIntensity*diffuseIntensity, 0);

    float fresnelPower = 5;
    float fresnelFactor = max(dot(halfway, viewDir), 0);
    fresnelFactor = 1.0 - fresnelFactor;
    fresnelFactor = pow(fresnelFactor, fresnelPower);

    float rimLightPower = 16;
    float rimLightFactor = max(dot(normal, viewDir), 0);
    rimLightFactor = 1.0 - rimLightFactor;
    rimLightFactor = pow(rimLightFactor, rimLightPower);
    vec3 ambient = material.ambient * pointLight.ambient;
    vec3 diffuse = material.diffuse * pointLight.diffuse * diffuseIntensity;
    vec3 specularFresnel = mix(material.specular, vec3(1.0), fresnelFactor);
    vec3 specular = specularFresnel * pointLight.specular * pow(specularIntensity, material.shininess);
    vec3 rim = rimLightFactor * material.diffuse;
    float distance    = length(pointLight.position - fragPos);
    float attenuation = 1.0 / (constant + linear * distance + quadratic * (distance));  

    ambient  *= attenuation; 
    diffuse  *= attenuation;
    specular *= attenuation; 

    rim = vec3(0);
    return (ambient + diffuse + specular + rim) * color;
}

void main()
{
    /*
    vec3 pos1 = fragPos;
    pos1.x += 0.001;
    vec3 v1 = vec3(pos1.x, EvalSines(pos1), pos1.z);
    vec3 pos2 = fragPos;
    pos2.z += 0.001;
    vec3 v2 = vec3(pos2.x, EvalSines(pos2), pos2.z);
    vec3 us = fragPos;
    us.y = EvalSines(fragPos);
    vec3 ourNormal = normalize(cross(v1 - us, v2 - us));
    */

    float delta = 0.005; // or match your mesh spacing (e.g. 0.005)

    vec3 dx = vec3(delta, EvalSines(fragPos + vec3(delta, 0, 0)) - EvalSines(fragPos - vec3(delta, 0, 0)), 0);
    vec3 dz = vec3(0, EvalSines(fragPos + vec3(0, 0, delta)) - EvalSines(fragPos - vec3(0, 0, delta)), delta);

    
    vec3 ourNormal = normalize(cross(dz, dx));
    vec3 ourColor = mix(color, vec3(1.0), smoothstep(foamMin, foamMax, dot(ourNormal, vec3(0,1,0))));
    vec3 result = CalculateDirLight(ourNormal, ourColor);

    for(int i = 0; i < currentLightCount; i++)
    {
        result += CalculatePointLight(pointLights[i], ourNormal, ourColor);
    }


    

    float gamma = 2.2;
    FragColor = vec4(pow(result, vec3(1.0/gamma)), 1.0);
    //FragColor = vec4(pow(dirs[0], vec3(1.0/gamma)), 1.0);

}