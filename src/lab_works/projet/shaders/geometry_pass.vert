#version 450

// Attributs sommets
layout( location = 0 ) in vec3 aVertexPosition;
layout( location = 1 ) in vec3 aVertexNormal;
layout( location = 2 ) in vec2 aVertexTexCoords;
layout( location = 3 ) in vec3 aVertexTangent;

// Matrices
uniform mat4 uMVPMatrix;
uniform mat4 uModelView;
uniform mat3 uNormalMatrix;

// Sorties vers fragment shader
out vec3 vPosition;
out vec3 vNormal;
out vec2 vUV;
out mat3 vTBN;

void main()
{
	// Base TBN en View space
	vec3 N = normalize( uNormalMatrix * aVertexNormal );
	vec3 T = normalize( uNormalMatrix * aVertexTangent );
	T	   = normalize( T - dot( T, N ) * N );
	vec3 B = cross( N, T );

	vTBN	  = mat3( T, B, N );
	vNormal	  = N;
	vPosition = ( uModelView * vec4( aVertexPosition, 1.f ) ).xyz;
	vUV		  = aVertexTexCoords;

	gl_Position = uMVPMatrix * vec4( aVertexPosition, 1.f );
}
