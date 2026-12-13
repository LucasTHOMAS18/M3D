#version 450

// Sortie
layout( location = 0 ) out vec4 fragColor;

// Textures G-Buffer
layout( binding = 0 ) uniform sampler2D uPositionMap;
layout( binding = 1 ) uniform sampler2D uNormalMap;
layout( binding = 2 ) uniform sampler2D uAmbientMap;
layout( binding = 3 ) uniform sampler2D uDiffuseMap;
layout( binding = 4 ) uniform sampler2D uSpecularMap;

// Lumiere en View space
uniform vec3 uLightPosition;

void main()
{
	// Coordonnees du pixel courant
	ivec2 coords = ivec2( gl_FragCoord.xy );

	// Lecture du G-Buffer
	vec3  fragPosition	= texelFetch( uPositionMap, coords, 0 ).xyz;
	vec3  fragNormal	= texelFetch( uNormalMap, coords, 0 ).xyz;
	vec3  ambientColor	= texelFetch( uAmbientMap, coords, 0 ).xyz;
	vec3  diffuseColor	= texelFetch( uDiffuseMap, coords, 0 ).xyz;
	vec4  specularData	= texelFetch( uSpecularMap, coords, 0 );
	vec3  specularColor = specularData.xyz;
	float shininess		= specularData.w;

	// Calcul eclairage Blinn-Phong
	vec3 N = normalize( fragNormal );
	vec3 V = normalize( -fragPosition );
	vec3 L = normalize( uLightPosition - fragPosition );
	vec3 H = normalize( L + V );

	vec3 diffuse  = diffuseColor * max( dot( N, L ), 0.0 );
	vec3 specular = specularColor * pow( max( dot( N, H ), 0.0 ), shininess );

	fragColor = vec4( ambientColor + diffuse + specular, 1.0 );
}
