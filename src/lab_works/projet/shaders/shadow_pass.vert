#version 450

// Attributs
layout( location = 0 ) in vec3 aVertexPosition;
layout( location = 2 ) in vec2 aVertexTexCoords;

// Matrices
uniform mat4 uLightSpaceMatrix;
uniform mat4 uModelMatrix;

// Sortie
out vec2 vUV;

void main()
{
	vUV			= aVertexTexCoords;
	gl_Position = uLightSpaceMatrix * uModelMatrix * vec4( aVertexPosition, 1.0 );
}
