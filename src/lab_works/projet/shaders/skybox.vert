#version 450

layout( location = 0 ) in vec3 aVertexPosition;

uniform mat4 uViewMatrix;
uniform mat4 uProjectionMatrix;

out vec3 vTexCoords;

void main()
{
	mat4 viewNoTranslation = mat4( mat3( uViewMatrix ) );
	vec4 pos = uProjectionMatrix * viewNoTranslation * vec4( aVertexPosition, 1.0 );
	gl_Position = pos.xyww;
	vTexCoords = aVertexPosition;
}