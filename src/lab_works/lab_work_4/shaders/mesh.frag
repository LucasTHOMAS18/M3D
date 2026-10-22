#version 450

layout( location = 0 ) out vec4 fragColor;

uniform vec3 uAmbiant;
uniform vec3 uDiffuse;
in vec3 vNormal;
in vec3 vPosition;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 L = normalize(-vPosition);

    vec3 diffuse = uDiffuse * max(dot(n, L), 0.0);

    fragColor = vec4(uAmbiant + diffuse, 1.0);
}