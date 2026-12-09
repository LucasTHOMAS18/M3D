#version 450

layout( location = 0 ) out vec4 fragColor;

uniform vec3 uAmbiant;
uniform vec3 uDiffuse;
uniform vec3 uSpecular;
uniform float uShininess;
uniform vec3 uLightPosition; // En View space

uniform bool uHasDiffuseMap;
layout ( binding = 1 ) uniform sampler2D uDiffuseMap;

uniform bool uHasSpecularMap;
layout ( binding = 2 ) uniform sampler2D uSpecularMap;

uniform bool uHasShininessMap;
layout ( binding = 3 ) uniform sampler2D uShininessMap;

uniform bool uHasAmbiantMap;
layout ( binding = 4 ) uniform sampler2D uAmbiantMap;

uniform bool uHasNormalMap;
layout ( binding = 5 ) uniform sampler2D uNormalMap;

in vec2 vUV;

in vec3 vPositionTS;
in vec3 vLightPositionTS;

void main()
{
    vec4  diffuseColor  = uHasDiffuseMap   ? texture(uDiffuseMap,   vUV) : vec4(uDiffuse, 1.0);
    if (diffuseColor.a < 0.5) discard;
    
    vec3  ambiantColor  = uHasAmbiantMap   ? texture(uAmbiantMap,   vUV).rgb : uAmbiant;
    vec3  specularColor = uHasSpecularMap  ? texture(uSpecularMap,  vUV).xxx : uSpecular;
    float shininess     = uHasShininessMap ? texture(uShininessMap, vUV).x   : uShininess;
    
    vec3 n = uHasNormalMap ? normalize((texture(uNormalMap, vUV).xyz - 0.5) * 2.0) : vec3(0, 0, 1);
    vec3 V = normalize(-vPositionTS);
    vec3 L = normalize(vLightPositionTS - vPositionTS);

    // Retourne la normale si elle ne pointe pas vers la camera
    n = dot(n, V) < 0.0 ? -n : n;
    vec3 H = normalize(L + V);

    vec3 diffuse  = diffuseColor.rgb  * max(dot(n, L), 0.0);
    vec3 specular = specularColor * pow(max(dot(n, H), 0.0), shininess);

    fragColor = vec4(ambiantColor + diffuse + specular, 1.0);
}
