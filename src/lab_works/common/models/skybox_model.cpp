#include "skybox_model.hpp"
#include "utils/image.hpp"
#include <iostream>
#include <vector>

namespace M3D_ISICG
{
	bool SkyboxModel::load( const std::string & p_name, const FilePath & p_dirPath )
	{
		_name	 = p_name;
		_dirPath = p_dirPath;

		std::cout << "Loading skybox " << _name << " from: " << _dirPath << std::endl;

		if ( !_loadCubemap( _dirPath ) )
			return false;

		_setupGL();

		std::cout << "Done!" << std::endl;
		return true;
	}

	void SkyboxModel::render( const GLuint p_glProgram ) const
	{
		(void)p_glProgram;

		glBindTextureUnit( 0, _cubemapTexture );
		glBindVertexArray( _vao );
		glDrawElements( GL_TRIANGLES, 36, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );
		glBindTextureUnit( 0, 0 );
	}

	void SkyboxModel::cleanGL()
	{
		if ( _vao != GL_INVALID_INDEX )
		{
			glDisableVertexArrayAttrib( _vao, 0 );
			glDeleteVertexArrays( 1, &_vao );
			_vao = GL_INVALID_INDEX;
		}
		if ( _vbo != GL_INVALID_INDEX )
		{
			glDeleteBuffers( 1, &_vbo );
			_vbo = GL_INVALID_INDEX;
		}
		if ( _ebo != GL_INVALID_INDEX )
		{
			glDeleteBuffers( 1, &_ebo );
			_ebo = GL_INVALID_INDEX;
		}
		if ( _cubemapTexture != GL_INVALID_INDEX )
		{
			glDeleteTextures( 1, &_cubemapTexture );
			_cubemapTexture = GL_INVALID_INDEX;
		}
	}

	bool SkyboxModel::_loadCubemap( const FilePath & p_dirPath )
	{
		// Ordre OpenGL : +X, -X, +Y, -Y, +Z, -Z
		const std::string faces[ 6 ] = {
			"right.png",  // 0: +X
			"left.png",	  // 1: -X
			"top.png",	  // 2: +Y
			"bottom.png", // 3: -Y
			"front.png",  // 4: +Z
			"back.png"	  // 5: -Z
		};

		glCreateTextures( GL_TEXTURE_CUBE_MAP, 1, &_cubemapTexture );
		glPixelStorei( GL_UNPACK_ALIGNMENT, 1 );

		for ( int i = 0; i < 6; ++i )
		{
			Image		   image;
			const FilePath fullPath = p_dirPath + faces[ i ];

			if ( !image.load( fullPath ) )
			{
				std::cerr << "[ERROR] - SkyboxModel: failed to load face " << fullPath << std::endl;
				glDeleteTextures( 1, &_cubemapTexture );
				_cubemapTexture = GL_INVALID_INDEX;
				return false;
			}

			GLenum format		  = GL_RGB;
			GLenum internalFormat = GL_RGB8;
			if ( image._nbChannels == 1 )
			{
				format		   = GL_RED;
				internalFormat = GL_R8;
			}
			else if ( image._nbChannels == 2 )
			{
				format		   = GL_RG;
				internalFormat = GL_RG8;
			}
			else if ( image._nbChannels == 3 )
			{
				format		   = GL_RGB;
				internalFormat = GL_RGB8;
			}
			else if ( image._nbChannels == 4 )
			{
				format		   = GL_RGBA;
				internalFormat = GL_RGBA8;
			}

			if ( i == 0 )
			{
				glTextureStorage2D( _cubemapTexture, 1, internalFormat, image._width, image._height );
			}

			glTextureSubImage3D( _cubemapTexture,
								 0,
								 0,
								 0,
								 i,
								 image._width,
								 image._height,
								 1,
								 format,
								 GL_UNSIGNED_BYTE,
								 image._pixels );
		}

		glTextureParameteri( _cubemapTexture, GL_TEXTURE_MIN_FILTER, GL_LINEAR );
		glTextureParameteri( _cubemapTexture, GL_TEXTURE_MAG_FILTER, GL_LINEAR );
		glTextureParameteri( _cubemapTexture, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE );
		glTextureParameteri( _cubemapTexture, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE );
		glTextureParameteri( _cubemapTexture, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE );

		return true;
	}

	void SkyboxModel::_setupGL()
	{
		const std::vector<Vec3f> vertices = {
			Vec3f( -1.f, -1.f, 1.f ),  // 0
			Vec3f( 1.f, -1.f, 1.f ),   // 1
			Vec3f( 1.f, 1.f, 1.f ),	   // 2
			Vec3f( -1.f, 1.f, 1.f ),   // 3
			Vec3f( -1.f, -1.f, -1.f ), // 4
			Vec3f( 1.f, -1.f, -1.f ),  // 5
			Vec3f( 1.f, 1.f, -1.f ),   // 6
			Vec3f( -1.f, 1.f, -1.f )   // 7
		};

		const std::vector<GLuint> indices = {
			1, 0, 3, 1, 3, 2, // +Z (front)
			4, 5, 6, 4, 6, 7, // -Z (back)
			5, 1, 2, 5, 2, 6, // +X (right)
			0, 4, 7, 0, 7, 3, // -X (left)
			7, 6, 2, 7, 2, 3, // +Y (top)
			0, 1, 5, 0, 5, 4  // -Y (bottom)
		};

		// VBO
		glCreateBuffers( 1, &_vbo );
		glNamedBufferData( _vbo, vertices.size() * sizeof( Vec3f ), vertices.data(), GL_STATIC_DRAW );

		// VAO
		glCreateVertexArrays( 1, &_vao );
		glVertexArrayVertexBuffer( _vao, 0, _vbo, 0, sizeof( Vec3f ) );
		glEnableVertexArrayAttrib( _vao, 0 );
		glVertexArrayAttribFormat( _vao, 0, 3, GL_FLOAT, GL_FALSE, 0 );
		glVertexArrayAttribBinding( _vao, 0, 0 );

		// EBO
		glCreateBuffers( 1, &_ebo );
		glNamedBufferData( _ebo, indices.size() * sizeof( GLuint ), indices.data(), GL_STATIC_DRAW );
		glVertexArrayElementBuffer( _vao, _ebo );
	}
} // namespace M3D_ISICG
