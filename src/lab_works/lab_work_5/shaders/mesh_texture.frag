#version 450

layout( location = 0 ) out vec4 fragColor;
uniform vec3 uAmbiant;
uniform vec3 uDiffuse;
uniform vec3 uSpecular;
uniform float uShininess;
uniform vec3 uLightPosition; // En View space

uniform bool uHasDiffuseMap;
layout ( binding = 1 ) uniform sampler2D uDiffuseMap;

in vec3 vNormal;
in vec3 vPosition;
in vec2 vUV;

void main()
{
    vec3 n = normalize(vNormal);
    vec3 V = normalize(-vPosition);
    vec3 L = normalize(uLightPosition - vPosition);

    // Retourne la normale si elle ne pointe pas vers la camera
    if (dot(n, V) < 0.0)
        n = -n;

    vec3 color;
    if (uHasDiffuseMap) {
        color = texture(uDiffuseMap, vUV).rgb;
    } else {
        color = uDiffuse;
    }

    vec3 diffuse = color * max(dot(n, L), 0.0);

    vec3 H = normalize(L + V);
    vec3 specular = uSpecular * pow(max(dot(n, H), 0.0), uShininess);

    fragColor = vec4(uAmbiant + diffuse + specular, 1.0);
}
