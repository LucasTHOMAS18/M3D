#version 450

layout( binding = 0 ) uniform sampler2D uColorMap;
uniform float uGamma	 = 1.0;
uniform bool  uShowDepth = false;

in vec2 vUV;

layout( location = 0 ) out vec4 fragColor;

void main()
{
	if ( uShowDepth )
	{
		float depth = texture( uColorMap, vUV ).r;
		fragColor	= vec4( vec3( depth ), 1.0 );
		return;
	}

	vec3 color = texelFetch( uColorMap, ivec2( gl_FragCoord.xy ), 0 ).xyz;
	fragColor  = vec4( pow( max( color, vec3( 0.0 ) ), vec3( 1.0 / uGamma ) ), 1.0 );
}
