#include "triangle_mesh.hpp"
#include "glm/gtc/type_ptr.hpp"
#include <assimp/Importer.hpp>
#include <assimp/postprocess.h>
#include <assimp/scene.h>
#include <iostream>

namespace M3D_ISICG
{
	TriangleMesh::TriangleMesh( const std::string &				  p_name,
								const std::vector<Vertex> &		  p_vertices,
								const std::vector<unsigned int> & p_indices,
								const Material &				  p_material ) :
		_name( p_name ),
		_vertices( p_vertices ), _indices( p_indices ), _material( p_material )
	{
		_vertices.shrink_to_fit();
		_indices.shrink_to_fit();
		_setupGL();
	}

	void TriangleMesh::render( const GLuint p_glProgram) const {
		GLint uAmbient = glGetUniformLocation( p_glProgram, "uAmbiant" );
		GLint uDiffuse = glGetUniformLocation( p_glProgram, "uDiffuse" );
		GLint uSpecular	 = glGetUniformLocation( p_glProgram, "uSpecular" );
		GLint uShininess = glGetUniformLocation( p_glProgram, "uShininess" );
		
		glProgramUniform3f(
			p_glProgram, uAmbient, _material._ambient[ 0 ], _material._ambient[ 1 ], _material._ambient[ 2 ] );

		glProgramUniform3f(
			p_glProgram, uDiffuse, _material._diffuse[ 0 ], _material._diffuse[ 1 ], _material._diffuse[ 2 ] );

		glProgramUniform3f(
			p_glProgram, uSpecular, _material._specular[ 0 ], _material._specular[ 1 ], _material._specular[ 2 ] );

		glProgramUniform1f( p_glProgram, uShininess, _material._shininess );

		// Maps

		GLint uHasDiffuseMap = glGetUniformLocation( p_glProgram, "uHasDiffuseMap" );
		GLint uHasSpecularMap = glGetUniformLocation( p_glProgram, "uHasSpecularMap" );
		GLint uHasShininessMap = glGetUniformLocation( p_glProgram, "uHasShininessMap" );
		GLint uHasAmbiantMap = glGetUniformLocation( p_glProgram, "uHasAmbiantMap" );
		GLint uHasNormalMap   = glGetUniformLocation( p_glProgram, "uHasNormalMap" );

		glProgramUniform1i(p_glProgram, uHasDiffuseMap, _material._hasDiffuseMap);
		if (_material._hasDiffuseMap)
			glBindTextureUnit( 1, _material._diffuseMap._id );

		glProgramUniform1i( p_glProgram, uHasSpecularMap, _material._hasSpecularMap );
		if ( _material._hasSpecularMap )
			glBindTextureUnit( 2, _material._specularMap._id );

		glProgramUniform1i( p_glProgram, uHasShininessMap, _material._hasShininessMap );
		if ( _material._hasShininessMap )
			glBindTextureUnit( 3, _material._shininessMap._id );

		glProgramUniform1i( p_glProgram, uHasAmbiantMap, _material._hasAmbientMap );
		if ( _material._hasAmbientMap )
			glBindTextureUnit( 4, _material._ambientMap._id );

		glProgramUniform1i( p_glProgram, uHasNormalMap, _material._hasNormalMap );
		if ( _material._hasNormalMap )
			glBindTextureUnit( 5, _material._normalMap._id );

		glBindVertexArray( _vao );
		glDrawElements( GL_TRIANGLES, _indices.size(), GL_UNSIGNED_INT, 0 );
		
		glBindVertexArray( 0 );

		glBindTextureUnit( 1, 0 );
		glBindTextureUnit( 2, 0 );
		glBindTextureUnit( 3, 0 );
		glBindTextureUnit( 4, 0 );
		glBindTextureUnit( 5, 0 );
	}

	void TriangleMesh::cleanGL()
	{
		glDisableVertexArrayAttrib( _vao, 0 );
		glDisableVertexArrayAttrib( _vao, 1 );
		glDisableVertexArrayAttrib( _vao, 2 );
		glDisableVertexArrayAttrib( _vao, 3 );
		glDisableVertexArrayAttrib( _vao, 4 );
		glDeleteVertexArrays( 1, &_vao );
		glDeleteBuffers( 1, &_vbo );
		glDeleteBuffers( 1, &_ebo );
	}

	void TriangleMesh::_setupGL()
	{		
		// VBO
		glCreateBuffers( 1, &_vbo );	
		glNamedBufferData( _vbo, _vertices.size() * sizeof( Vertex ), _vertices.data(), GL_STATIC_DRAW );

		// VAO
		glCreateVertexArrays( 1, &_vao );
		glVertexArrayVertexBuffer( _vao, 0, _vbo, 0, sizeof( Vertex ) );

		glEnableVertexArrayAttrib( _vao, 0 );
		glVertexArrayAttribFormat( _vao, 0, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _position ) );
		glVertexArrayAttribBinding( _vao, 0, 0 );

		glEnableVertexArrayAttrib( _vao, 1 );
		glVertexArrayAttribFormat( _vao, 1, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _normal ) );
		glVertexArrayAttribBinding( _vao, 1, 0 );

		glEnableVertexArrayAttrib( _vao, 2 );
		glVertexArrayAttribFormat( _vao, 2, 2, GL_FLOAT, GL_FALSE, offsetof( Vertex, _texCoords ) );
		glVertexArrayAttribBinding( _vao, 2, 0 );

		glEnableVertexArrayAttrib( _vao, 3 );
		glVertexArrayAttribFormat( _vao, 3, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _tangent ) );
		glVertexArrayAttribBinding( _vao, 3, 0 );

		glEnableVertexArrayAttrib( _vao, 4 );
		glVertexArrayAttribFormat( _vao, 4, 3, GL_FLOAT, GL_FALSE, offsetof( Vertex, _bitangent ) );
		glVertexArrayAttribBinding( _vao, 4, 0 );

		// EBO
		glCreateBuffers( 1, &_ebo );
		glNamedBufferData(_ebo, _indices.size() * sizeof( GLuint ), _indices.data(), GL_STATIC_DRAW );
		glVertexArrayElementBuffer( _vao, _ebo );
	}
} // namespace M3D_ISICG
