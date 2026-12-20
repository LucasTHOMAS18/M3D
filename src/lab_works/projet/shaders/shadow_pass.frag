#version 450

// Textures
uniform bool							uHasDiffuseMap;
layout( binding = 1 ) uniform sampler2D uDiffuseMap;

// Entree
in vec2 vUV;

void main()
{
	if ( uHasDiffuseMap && texture( uDiffuseMap, vUV ).a < 0.5 )
		discard;
}
