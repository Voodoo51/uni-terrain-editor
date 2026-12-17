#version 430 core

out vec4 FragColor;

in vec3 normal;
in vec3 color;
in vec2 uv;
in vec4 fragPosLightSpace;
in vec3 fragPosLightSpaceWorldPos;
in vec3 viewPos;
in float inPointT;
uniform int colorPreview;
uniform float bias;
uniform float paintStrength;
uniform float tilingFrequency;
uniform float tilingVariation;
uniform float selectionCircleStrokeMin;
uniform float selectionCircleStrokeMax;
uniform vec3 selectionCircleColor;
uniform vec3 selectionColor;
uniform vec3 lightPos;
uniform vec4 blendLayer;
uniform sampler2D shadowMap;
uniform sampler2D blendMap;
uniform sampler2D whiteNoise;
uniform sampler2D layer1;
uniform sampler2D layer2;
uniform sampler2D layer3;
uniform sampler2D layer4;

float sum(vec3 v) { return v.x+v.y+v.z; }

vec3 textureNoTile(vec2 x, float v)
{
    float k = texture(whiteNoise, 0.005*x).x; // cheap (cache friendly) lookup
    
    vec2 duvdx = dFdx(x);
    vec2 duvdy = dFdy(x);
    
    float l = k*16.0;
    float f = fract(l);
    
    float ia = floor(l);
    float ib = ia + 1.0;
    
    vec2 offa = sin(vec2(3.0,7.0)*ia); // can replace with any other hash
    vec2 offb = sin(vec2(3.0,7.0)*ib); // can replace with any other hash
    vec4 blendData = texture(blendMap, uv);

    if(colorPreview == 1)
    {
        blendData = mix(blendData, blendLayer, inPointT * paintStrength);
        blendData /= dot(blendData, vec4(1.0)); // normalize weights
    }

    vec2 tiledCoords = vec2((x + v * offa) + (x + v * offb))/2; 
    vec3 layerCol1 = texture(layer1, tiledCoords).rgb * blendData.r;
    vec3 layerCol2 = texture(layer2, tiledCoords).rgb * blendData.g;
    vec3 layerCol3 = texture(layer3, tiledCoords).rgb * blendData.b;
    vec3 layerCol4 = texture(layer4, tiledCoords).rgb * blendData.a;
    
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w; 
    projCoords = projCoords * 0.5 + 0.5; 
     
    float shadow = 0.0f;
    float shadowWeight = 0.3f;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);

    float currentDepth = distance(fragPosLightSpaceWorldPos, lightPos);
    if(projCoords.z <= 1.0)
    {
      for(int x = -1; x <= 1; ++x)
      {
          for(int y = -1; y <= 1; ++y)
          {
              //float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x,y) * texelSize).r;
              float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x,y) * texelSize).r;
              shadow += projCoords.z - bias > pcfDepth ? 1.0 * shadowWeight : 0.0;
          }
      }
      shadow /= 9.0;
      //if(texture(shadowMap, projCoords.xy).r < projCoords.z - bias) shadow = 0.3;
      //if(texture(shadowMap, projCoords.xy).r < distance(fragPosLightSpaceWorldPos, lightPos) - bias) shadow = 0.3;
    }

    return (layerCol1 + layerCol2 + layerCol3 + layerCol4) * (1.0 - shadow);
    //vec3 cola = texture(albedo, x + v*offa).rgb; 
    //vec3 colb = texture(albedo, x + v*offb).rgb;
    //vec3 cola = textureGrad(blendMap, x + v*offa, duvdx, duvdy).xyz;
    //vec3 colb = textureGrad(blendMap, x + v*offb, duvdx, duvdy).xyz;
    
    //return mix(cola, colb, smoothstep(0.2,0.8,f-0.1*sum(cola-colb)));
}

void main()
{
    //vec3 data = vec3(texture(tex, uv));
    //FragColor = vec4(data.xy, (data.z+1)/2, 1.0);
    //float depth = (data.z+1)/2;
    //FragColor = vec4(texture(albedo, uv).rgb, 1.0);

    //FragColor = vec4(textureNoTile(uv * tileSize, variation), 1.0);
    //FragColor = vec4(mix(texture(albedo, uv).rgb, uSelectionColor, inPointT), 1.0);
    //
    if(inPointT <= selectionCircleStrokeMax && inPointT >= selectionCircleStrokeMin)
    {
        FragColor = vec4(selectionCircleColor, 1.0);
    }
    else 
    {
        vec3 texCol = textureNoTile(uv * tilingFrequency, tilingVariation);
        FragColor = vec4(texCol + selectionColor * inPointT, 1.0);
    }
    //FragColor = vec4(mix(textureNoTile(uv * tilingFrequency, tilingVariation), uSelectionColor, inPointT), 1.0);
    //FragColor = vec4(textureNoTile(uv * tilingFrequency, tilingVariation), 1.0);
}
