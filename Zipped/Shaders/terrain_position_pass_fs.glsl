#version 430 core
out vec4 FragColor;

//in vec4 clipPos;
in vec3 worldPos;

void main()
{
    //vec3 ndc = clipPos.xyz / clipPos.w;
    //ndc = (ndc + vec3(1))/2;
    //FragColor = vec4(vec3(1.0), 1.0);
    FragColor = vec4(worldPos, 1.0);
}
