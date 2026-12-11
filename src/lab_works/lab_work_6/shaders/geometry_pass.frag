#version 450

// Sorties G-Buffer
layout( location = 0 ) out vec3 fragPosition;
layout( location = 1 ) out vec3 fragNormal;
layout( location = 2 ) out vec3 fragAmbient;
layout( location = 3 ) out vec3 fragDiffuse;
layout( location = 4 ) out vec4 fragSpecular;

// Materiau et textures
uniform vec3  uAmbiant;
uniform vec3  uDiffuse;
uniform vec3  uSpecular;
uniform float uShininess;

uniform bool						   uHasDiffuseMap;
layout( binding = 1 ) uniform sampler2D uDiffuseMap;

uniform bool						   uHasSpecularMap;
layout( binding = 2 ) uniform sampler2D uSpecularMap;

uniform bool						   uHasShininessMap;
layout( binding = 3 ) uniform sampler2D uShininessMap;

uniform bool						   uHasAmbiantMap;
layout( binding = 4 ) uniform sampler2D uAmbiantMap;

uniform bool						   uHasNormalMap;
layout( binding = 5 ) uniform sampler2D uNormalMap;

// Entrees vertex shader
in vec3 vPosition;
in vec3 vNormal;
in vec2 vUV;
in mat3 vTBN;

void main()
{
	// Couleurs et materiaux
	vec4 diffuseColor = uHasDiffuseMap ? texture( uDiffuseMap, vUV ) : vec4( uDiffuse, 1.0 );
	if ( diffuseColor.a < 0.5 )
		discard;

	vec3  ambientColor	= uHasAmbiantMap ? texture( uAmbiantMap, vUV ).rgb : uAmbiant;
	vec3  specularColor = uHasSpecularMap ? texture( uSpecularMap, vUV ).xxx : uSpecular;
	float shininess		= uHasShininessMap ? texture( uShininessMap, vUV ).x : uShininess;

	// Normale en View space
	vec3 n = uHasNormalMap ? normalize( vTBN * ( texture( uNormalMap, vUV ).xyz * 2.0 - 1.0 ) ) : normalize( vNormal );
	if ( dot( n, -vPosition ) < 0.0 )
		n = -n;

	// Ecriture G-Buffer
	fragPosition = vPosition;
	fragNormal	 = n;
	fragAmbient	 = ambientColor;
	fragDiffuse	 = diffuseColor.rgb;
	fragSpecular = vec4( specularColor, shininess );
}
