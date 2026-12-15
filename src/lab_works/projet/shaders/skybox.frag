#version 450

layout( binding = 0 ) uniform samplerCube uSkybox;

layout( location = 0 ) out vec4 fragColor;

in vec3 vTexCoords;

void main()
{
	fragColor = texture( uSkybox, vTexCoords );
}