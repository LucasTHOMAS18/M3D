#version 450

layout( location = 0 ) in vec3 aVertexPosition;
layout( location = 1 ) in vec3 aVertexNormal;
layout( location = 2 ) in vec2 aVertexTexCoords;
layout( location = 3 ) in vec3 aVertexTangent;

uniform mat4 uMVPMatrix; // Projection * View * Model
uniform mat4 uModelView;
uniform mat3 uNormalMatrix;

out vec3 vNormal;
out vec3 vPosition; 
out vec2 vUV;

uniform vec3 uLightPosition;

out vec3 vPositionTS;
out vec3 vLightPositionTS;

void main()
{

	vec3 N = normalize(uNormalMatrix * aVertexNormal);
	vec3 T = normalize(uNormalMatrix * aVertexTangent);

	T = normalize(T - dot(T, N) * N);
	vec3 B = cross(N, T);

	mat3 inv_TBN = transpose(mat3(T, B, N));

	vNormal = uNormalMatrix * aVertexNormal;
	vUV = aVertexTexCoords;
	vPosition = ( uModelView * vec4( aVertexPosition, 1.f ) ).xyz;

	vPositionTS = inv_TBN * vPosition;
	vLightPositionTS = inv_TBN * uLightPosition;

	gl_Position = uMVPMatrix * vec4( aVertexPosition, 1.f );
}
