#version 450

// Structs
#define MAX_POINT_LIGHTS 16

struct DirectionalLight
{
	vec3  direction;
	vec3  color;
	float intensity;
	bool  enabled;
};

struct PointLight
{
	vec3  position;
	vec3  color;
	float intensity;
	float radius;
};

struct SpotLight
{
	vec3  position;
	vec3  direction;
	vec3  color;
	float intensity;
	float radius;
	float innerCos;
	float outerCos;
	bool  enabled;
};

// Sortie
layout( location = 0 ) out vec4 fragColor;

// Textures G-Buffer
layout( binding = 0 ) uniform sampler2D uPositionMap;
layout( binding = 1 ) uniform sampler2D uNormalMap;
layout( binding = 2 ) uniform sampler2D uAmbientMap;
layout( binding = 3 ) uniform sampler2D uDiffuseMap;
layout( binding = 4 ) uniform sampler2D uSpecularMap;

// Uniforms
uniform vec3			 uBgColor;
uniform float			 uAmbientFactor;
uniform DirectionalLight uDirLight;
uniform int				 uNbPointLights;
uniform PointLight		 uPointLights[ MAX_POINT_LIGHTS ];
uniform SpotLight		 uSpotLight;

// Fonctions d'eclairage
vec3 computeBlinnPhong( vec3 N, vec3 V, vec3 L, vec3 diffuseColor, vec3 specularColor, float shininess, vec3 radiance )
{
	float NdotL = max( dot( N, L ), 0.0 );
	if ( NdotL <= 0.0 )
		return vec3( 0.0 );

	vec3 H		  = normalize( L + V );
	vec3 diffuse  = diffuseColor * NdotL;
	vec3 specular = specularColor * pow( max( dot( N, H ), 0.0 ), shininess );
	return ( diffuse + specular ) * radiance;
}

float computeAttenuation( float dist, float radius )
{
	float ratio	  = clamp( dist / max( radius, 0.001 ), 0.0, 1.0 );
	float r2	  = ratio * ratio;
	float falloff = 1.0 - r2 * r2;
	return ( falloff * falloff ) / ( dist * dist + 1.0 );
}

void main()
{
	// G-Buffer
	ivec2 coords = ivec2( gl_FragCoord.xy );

	vec3 fragNormal = texelFetch( uNormalMap, coords, 0 ).xyz;
	if ( length( fragNormal ) < 0.001 )
	{
		fragColor = vec4( uBgColor, 1.0 );
		return;
	}

	vec3  fragPosition	= texelFetch( uPositionMap, coords, 0 ).xyz;
	vec3  ambientColor	= texelFetch( uAmbientMap, coords, 0 ).xyz;
	vec3  diffuseColor	= texelFetch( uDiffuseMap, coords, 0 ).xyz;
	vec4  specularData	= texelFetch( uSpecularMap, coords, 0 );
	vec3  specularColor = specularData.xyz;
	float shininess		= max( specularData.w, 1.0 );

	vec3 N = normalize( fragNormal );
	vec3 V = normalize( -fragPosition );

	vec3 totalColor = ambientColor * uAmbientFactor;

	// Directional light
	if ( uDirLight.enabled )
	{
		vec3 L		  = normalize( -uDirLight.direction );
		vec3 radiance = uDirLight.color * uDirLight.intensity;
		totalColor += computeBlinnPhong( N, V, L, diffuseColor, specularColor, shininess, radiance );
	}

	// Point lights
	for ( int i = 0; i < uNbPointLights; ++i )
	{
		vec3  toLight = uPointLights[ i ].position - fragPosition;
		float dist	  = length( toLight );
		if ( dist < uPointLights[ i ].radius )
		{
			vec3  L			  = toLight / max( dist, 0.0001 );
			float attenuation = computeAttenuation( dist, uPointLights[ i ].radius );
			vec3  radiance	  = uPointLights[ i ].color * uPointLights[ i ].intensity * attenuation;
			totalColor += computeBlinnPhong( N, V, L, diffuseColor, specularColor, shininess, radiance );
		}
	}

	// Spot light
	if ( uSpotLight.enabled )
	{
		vec3  toLight = uSpotLight.position - fragPosition;
		float dist	  = length( toLight );
		if ( dist < uSpotLight.radius )
		{
			vec3  L			  = toLight / max( dist, 0.0001 );
			float attenuation = computeAttenuation( dist, uSpotLight.radius );
			float theta		  = dot( L, normalize( -uSpotLight.direction ) );
			float spotFactor  = smoothstep( uSpotLight.outerCos, uSpotLight.innerCos, theta );
			vec3  radiance	  = uSpotLight.color * uSpotLight.intensity * attenuation * spotFactor;
			totalColor += computeBlinnPhong( N, V, L, diffuseColor, specularColor, shininess, radiance );
		}
	}

	fragColor = vec4( totalColor, 1.0 );
}
