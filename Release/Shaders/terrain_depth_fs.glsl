#version 430 core

in vec3 fragPos;
out vec4 FragColor;
uniform vec3 lightPos;

void main()
{             
    //gl_FragDepth = gl_FragCoord.z;
    //FragColor = vec4(vec3(gl_FragCoord.z), 1.0f);
    //FragColor = vec4(vec3(distance(fragPos, lightPos)), 1.0f);
    //FragColor = vec4(vec3(1.0), 1.0f);
}  
