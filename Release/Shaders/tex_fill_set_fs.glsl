#version 430 core

uniform float worldSize;
uniform float size;
uniform float strength;
uniform vec2 point;
uniform vec4 data;
uniform sampler2D texSelf;
uniform vec2 max;

in vec2 uv;
in vec2 fragPos;
out vec4 FragColor;

void main()
{
    float inPointT = clamp(smoothstep(0.0, 1.0, 1.0 - distance(fragPos * worldSize, point)/size), 0, 1);
    //FragColor = texture(texSelf, uv) * data * strength * inPointT;
    //FragColor = vec4(1.0 * uv.x);texture(texSelf, uv) * data * strength * inPointT;
    FragColor = clamp(texture(texSelf, uv) + data * strength * inPointT, vec4(max.x), vec4(max.y));
    //FragColor = data * strength * inPointT;
    //FragColor = vec4(1);
}
