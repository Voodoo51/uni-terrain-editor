#version 430 core

out vec4 FragColor;
in vec2 uv;

uniform sampler2D tex;
uniform sampler2D cutoff;

void main()
{
    //FragColor = vec4(texture(tex, uv).rgb, texture(texturecutoff, uv).a);
    vec4 color = texture(tex, uv); 
    if(color.a < 0.5) discard;
    FragColor = color;
}
