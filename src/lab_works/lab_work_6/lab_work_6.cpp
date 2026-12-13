#include "imgui.h"
#include "lab_work_6.hpp"
#include "utils/read_file.hpp"
#include <iostream>
#include "glm/gtc/type_ptr.hpp"
#include <vector>
#include "utils/random.hpp"
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

namespace M3D_ISICG
{
	const std::string LabWork6::_shaderFolder = "src/lab_works/lab_work_6/shaders/";

	LabWork6::~LabWork6()
	{
		glDeleteProgram( _geometryPassProgram );
		glDeleteProgram( _shadingPassProgram );
		glDeleteProgram( _postProcessProgram );
		glDeleteFramebuffers( 1, &_FBO );
		glDeleteFramebuffers( 1, &_postProcessFBO );
		glDeleteTextures( 6, _gBufferTextures );
		glDeleteTextures( 1, &_postProcessTexture );
		glDisableVertexArrayAttrib( _quadVAO, 0 );
		glDeleteVertexArrays( 1, &_quadVAO );
		glDeleteBuffers( 1, &_quadVBO );
		glDeleteBuffers( 1, &_quadEBO );
	}

	void LabWork6::render()
	{
		// Geometry pass
		_geometryPass();

		if ( _selectedTexture == 0 )
		{
			// Shading et post-process
			_shadingPass();
			_postProcessPass();
		}
		else
		{
			// Affichage texture G-Buffer
			glNamedFramebufferReadBuffer( _FBO, GL_COLOR_ATTACHMENT0 + ( _selectedTexture - 1 ) );
			glBlitNamedFramebuffer( _FBO,
									0,
									0,
									0,
									getWindowWidth(),
									getWindowHeight(),
									0,
									0,
									getWindowWidth(),
									getWindowHeight(),
									GL_COLOR_BUFFER_BIT,
									GL_NEAREST );
		}
	}

	bool LabWork6::init()
	{
		std::cout << "Initializing lab work 6..." << std::endl;

		glClearColor( _bgColor.x, _bgColor.y, _bgColor.z, _bgColor.w );
		glEnable( GL_DEPTH_TEST );

		// Programme Geometry Pass
		if ( !_initGeometryPassProgram() )
			return false;

		// Programme Shading Pass
		if ( !_initShadingPassProgram() )
			return false;

		if ( !_initPostProcessProgram() )
			return false;

		// Camera
		_initCamera();

		// Chargement modele
		_model = TriangleMeshModel();
		_model.load( "bunny_2", "data/models/sponza/sponza.obj" );
		_model._transformation = glm::scale( MAT4F_ID, Vec3f( 0.003f ) );

		// Setup G-Buffer et Quad
		if ( !_initGBuffer() )
			return false;

		if ( !_initPostProcessFBO() )
			return false;

		_initQuad();

		std::cout << "Done!" << std::endl;
		return true;
	}

	void LabWork6::displayUI()
	{
		ImGui::Begin( "Settings lab work 6" );

		if ( ImGui::SliderFloat( "FOV", &_fovy, 0.f, 180.f ) )
		{
			_camera.setFovy( _fovy );
		}

		ImGui::DragFloat3( "Lumiere", glm::value_ptr( _lightPosition ), 0.05f );
		ImGui::SliderFloat( "Gamma", &_gamma, 0.1f, 4.f );

		// Selection rendu / texture G-Buffer
		const char * textures[] = { "Shading", "Position", "Normal", "Ambient", "Diffuse", "Specular" };
		if ( ImGui::BeginListBox( "G-Buffer" ) )
		{
			for ( int i = 0; i < 6; i++ )
			{
				const bool isSelected = ( _selectedTexture == i );
				if ( ImGui::Selectable( textures[ i ], isSelected ) )
				{
					_selectedTexture = i;
				}
				if ( isSelected )
				{
					ImGui::SetItemDefaultFocus();
				}
			}
			ImGui::EndListBox();
		}

		ImGui::End();
	}

	void LabWork6::handleEvents( const SDL_Event & p_event )
	{
		if ( p_event.type == SDL_KEYDOWN )
		{
			switch ( p_event.key.keysym.scancode )
			{
			case SDL_SCANCODE_W: // Front
				_camera.moveFront( _cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_S: // Back
				_camera.moveFront( -_cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_A: // Left
				_camera.moveRight( -_cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_D: // Right
				_camera.moveRight( _cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_R: // Up
				_camera.moveUp( _cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_F: // Bottom
				_camera.moveUp( -_cameraSpeed );
				_updateMvpMatrix();
				break;
			default: break;
			}
		}

		// Rotate when left click + motion (if not on Imgui widget).
		if ( p_event.type == SDL_MOUSEMOTION && p_event.motion.state & SDL_BUTTON_LMASK
			 && !ImGui::GetIO().WantCaptureMouse )
		{
			_camera.rotate( p_event.motion.xrel * _cameraSensitivity, p_event.motion.yrel * _cameraSensitivity );
			_updateMvpMatrix();
		}
	}

	void LabWork6::animate( const float p_deltaTime ) {}

	void LabWork6::_initBuffers() {}

	bool LabWork6::_initPostProcessFBO() 
	{
		// Creation FBO et textures
		glCreateFramebuffers( 1, &_postProcessFBO );
		glCreateTextures( GL_TEXTURE_2D, 1, &_postProcessTexture );

		glTextureStorage2D( _postProcessTexture, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		glTextureParameteri( _postProcessTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		glTextureParameteri( _postProcessTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST );

		glNamedFramebufferTexture( _postProcessFBO, GL_COLOR_ATTACHMENT0, _postProcessTexture, 0 );

		// Verification FBO
		if ( glCheckNamedFramebufferStatus( _postProcessFBO, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Error creating Post Process FBO" << std::endl;
			return false;
		}

		return true;
	}

	bool LabWork6::_initGBuffer()
	{
		// Creation FBO et textures
		glCreateFramebuffers( 1, &_FBO );
		glCreateTextures( GL_TEXTURE_2D, 6, _gBufferTextures );

		for ( int i = 0; i < 5; i++ )
		{
			glTextureStorage2D( _gBufferTextures[ i ], 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
			glTextureParameteri( _gBufferTextures[ i ], GL_TEXTURE_MIN_FILTER, GL_NEAREST );
			glTextureParameteri( _gBufferTextures[ i ], GL_TEXTURE_MAG_FILTER, GL_NEAREST );
		}

		glTextureStorage2D( _gBufferTextures[ 5 ], 1, GL_DEPTH_COMPONENT32F, getWindowWidth(), getWindowHeight() );
		glTextureParameteri( _gBufferTextures[ 5 ], GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		glTextureParameteri( _gBufferTextures[ 5 ], GL_TEXTURE_MAG_FILTER, GL_NEAREST );

		// Liaison textures et FBO
		for ( int i = 0; i < 5; i++ )
		{
			glNamedFramebufferTexture( _FBO, GL_COLOR_ATTACHMENT0 + i, _gBufferTextures[ i ], 0 );
		}
		glNamedFramebufferTexture( _FBO, GL_DEPTH_ATTACHMENT, _gBufferTextures[ 5 ], 0 );

		// Association sorties fragment shader
		const GLenum drawBuffers[ 5 ] = {
			GL_COLOR_ATTACHMENT0,
			GL_COLOR_ATTACHMENT1,
			GL_COLOR_ATTACHMENT2,
			GL_COLOR_ATTACHMENT3,
			GL_COLOR_ATTACHMENT4
		};
		glNamedFramebufferDrawBuffers( _FBO, 5, drawBuffers );

		// Verification FBO
		if ( glCheckNamedFramebufferStatus( _FBO, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Error creating G-Buffer FBO" << std::endl;
			return false;
		}

		return true;
	}

	bool LabWork6::_initGeometryPassProgram()
	{
		// Chargement shaders
		const std::string vertexShaderStr	= readFile( _shaderFolder + "geometry_pass.vert" );
		const std::string fragmentShaderStr = readFile( _shaderFolder + "geometry_pass.frag" );
		GLuint			  vertexShader		= glCreateShader( GL_VERTEX_SHADER );
		GLuint			  fragmentShader	= glCreateShader( GL_FRAGMENT_SHADER );
		const GLchar *	  vSrc				= vertexShaderStr.c_str();
		const GLchar *	  fSrc				= fragmentShaderStr.c_str();
		glShaderSource( vertexShader, 1, &vSrc, NULL );
		glShaderSource( fragmentShader, 1, &fSrc, NULL );

		// Compilation shaders
		GLint compiled;
		glCompileShader( vertexShader );
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling vertex shader : " << log << std::endl;
			return false;
		}

		glCompileShader( fragmentShader );
		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling fragment shader : " << log << std::endl;
			return false;
		}

		// Creation et link programme
		_geometryPassProgram = glCreateProgram();
		glAttachShader( _geometryPassProgram, vertexShader );
		glAttachShader( _geometryPassProgram, fragmentShader );
		glLinkProgram( _geometryPassProgram );

		GLint linked;
		glGetProgramiv( _geometryPassProgram, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( _geometryPassProgram, sizeof( log ), NULL, log );
			std::cerr << "Error linking program : " << log << std::endl;
			return false;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		// Locations uniforms
		_mvpMatrixLocation	  = glGetUniformLocation( _geometryPassProgram, "uMVPMatrix" );
		_modelViewLocation	  = glGetUniformLocation( _geometryPassProgram, "uModelView" );
		_normalMatrixLocation = glGetUniformLocation( _geometryPassProgram, "uNormalMatrix" );

		return true;
	}

	bool LabWork6::_initPostProcessProgram()
	{
		// Chargement shaders
		const std::string vertexShaderStr	= readFile( _shaderFolder + "shading_pass.vert" );
		const std::string postProcessShaderStr = readFile( _shaderFolder + "post_process.frag" );
		GLuint			  vertexShader		= glCreateShader( GL_VERTEX_SHADER );
		GLuint			  fragmentShader	= glCreateShader( GL_FRAGMENT_SHADER );
		const GLchar *	  vSrc				= vertexShaderStr.c_str();
		const GLchar *	  fSrc				   = postProcessShaderStr.c_str();
		glShaderSource( vertexShader, 1, &vSrc, NULL );
		glShaderSource( fragmentShader, 1, &fSrc, NULL );

		// Compilation shaders
		GLint compiled;
		glCompileShader( vertexShader );
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling vertex shader : " << log << std::endl;
			return false;
		}

		glCompileShader( fragmentShader );
		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling fragment shader : " << log << std::endl;
			return false;
		}

		// Creation et link programme
		_postProcessProgram = glCreateProgram();
		glAttachShader( _postProcessProgram, vertexShader );
		glAttachShader( _postProcessProgram, fragmentShader );
		glLinkProgram( _postProcessProgram );

		GLint linked;
		glGetProgramiv( _postProcessProgram, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( _postProcessProgram, sizeof( log ), NULL, log );
			std::cerr << "Error linking program : " << log << std::endl;
			return false;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		// Locations uniforms
		_uGammaLocation = glGetUniformLocation( _postProcessProgram, "uGamma" );

		return true;
	}

	bool LabWork6::_initShadingPassProgram()
	{
		// Chargement shaders
		const std::string vertexShaderStr	= readFile( _shaderFolder + "shading_pass.vert" );
		const std::string fragmentShaderStr = readFile( _shaderFolder + "shading_pass.frag" );
		GLuint			  vertexShader		= glCreateShader( GL_VERTEX_SHADER );
		GLuint			  fragmentShader	= glCreateShader( GL_FRAGMENT_SHADER );
		const GLchar *	  vSrc				= vertexShaderStr.c_str();
		const GLchar *	  fSrc				= fragmentShaderStr.c_str();
		glShaderSource( vertexShader, 1, &vSrc, NULL );
		glShaderSource( fragmentShader, 1, &fSrc, NULL );

		// Compilation shaders
		GLint compiled;
		glCompileShader( vertexShader );
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling vertex shader : " << log << std::endl;
			return false;
		}

		glCompileShader( fragmentShader );
		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling fragment shader : " << log << std::endl;
			return false;
		}

		// Creation et link programme
		_shadingPassProgram = glCreateProgram();
		glAttachShader( _shadingPassProgram, vertexShader );
		glAttachShader( _shadingPassProgram, fragmentShader );
		glLinkProgram( _shadingPassProgram );

		GLint linked;
		glGetProgramiv( _shadingPassProgram, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( _shadingPassProgram, sizeof( log ), NULL, log );
			std::cerr << "Error linking program : " << log << std::endl;
			return false;
		}

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		// Locations uniforms
		_lightPositionLocation = glGetUniformLocation( _shadingPassProgram, "uLightPosition" );

		return true;
	}

	void LabWork6::_initQuad()
	{
		// Sommets et indices du quad plein ecran
		const std::vector<Vec2f>  vertices = { Vec2f( -1.f, 1.f ), Vec2f( 1.f, 1.f ), Vec2f( 1.f, -1.f ), Vec2f( -1.f, -1.f ) };
		const std::vector<GLuint> indices  = { 0, 3, 2, 0, 2, 1 };

		// VBO
		glCreateBuffers( 1, &_quadVBO );
		glNamedBufferData( _quadVBO, vertices.size() * sizeof( Vec2f ), vertices.data(), GL_STATIC_DRAW );

		// VAO
		glCreateVertexArrays( 1, &_quadVAO );
		glEnableVertexArrayAttrib( _quadVAO, 0 );
		glVertexArrayAttribFormat( _quadVAO, 0, 2, GL_FLOAT, GL_FALSE, 0 );
		glVertexArrayVertexBuffer( _quadVAO, 0, _quadVBO, 0, sizeof( Vec2f ) );
		glVertexArrayAttribBinding( _quadVAO, 0, 0 );

		// EBO
		glCreateBuffers( 1, &_quadEBO );
		glNamedBufferData( _quadEBO, indices.size() * sizeof( GLuint ), indices.data(), GL_STATIC_DRAW );
		glVertexArrayElementBuffer( _quadVAO, _quadEBO );
	}

	void LabWork6::_geometryPass()
	{
		// Ecriture dans le FBO
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _FBO );
		glEnable( GL_DEPTH_TEST );
		glClear( GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT );

		// Matrices et rendu
		glUseProgram( _geometryPassProgram );

		glm::mat4 modelView	   = _camera.getViewMatrix() * _model._transformation;
		glm::mat3 normalMatrix = glm::transpose( glm::inverse( glm::mat3( modelView ) ) );

		glProgramUniformMatrix4fv( _geometryPassProgram, _modelViewLocation, 1, false, glm::value_ptr( modelView ) );
		glProgramUniformMatrix3fv( _geometryPassProgram, _normalMatrixLocation, 1, false, glm::value_ptr( normalMatrix ) );
		_updateMvpMatrix();

		_model.render( _geometryPassProgram );

		// Retour au framebuffer par defaut
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
	}

	void LabWork6::_shadingPass()
	{
		// Ecriture dans le FBO post-process
		glDisable( GL_DEPTH_TEST );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _postProcessFBO );
		glClear( GL_COLOR_BUFFER_BIT );

		// Programme et lumiere
		glUseProgram( _shadingPassProgram );

		Vec3f lightPosition = Vec3f( _camera.getViewMatrix() * Vec4f( _lightPosition, 1.f ) );
		glProgramUniform3fv( _shadingPassProgram, _lightPositionLocation, 1, glm::value_ptr( lightPosition ) );

		// Liaison textures G-Buffer
		for ( int i = 0; i < 5; i++ )
		{
			glBindTextureUnit( i, _gBufferTextures[ i ] );
		}

		// Rendu du quad
		glBindVertexArray( _quadVAO );
		glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );

		// Deliaison textures et FBO
		for ( int i = 0; i < 5; i++ )
		{
			glBindTextureUnit( i, 0 );
		}
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
	}

	void LabWork6::_postProcessPass()
	{
		// Configuration framebuffer par defaut
		glDisable( GL_DEPTH_TEST );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
		glClear( GL_COLOR_BUFFER_BIT );

		// Programme et gamma
		glUseProgram( _postProcessProgram );
		glProgramUniform1f( _postProcessProgram, _uGammaLocation, _gamma );

		// Liaison texture post-process
		glBindTextureUnit( 0, _postProcessTexture );

		// Rendu du quad
		glBindVertexArray( _quadVAO );
		glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );

		// Deliaison texture
		glBindTextureUnit( 0, 0 );
	}

	void LabWork6::_initCamera()
	{
		_camera = Camera();
		_camera.setPosition( Vec3f( 0, 1, 3 ) );
		_camera.setScreenSize( getWindowWidth(), getWindowHeight() );
		_camera.setFovy( _fovy );
	}

	void LabWork6::_updateMvpMatrix()
	{
		glProgramUniformMatrix4fv( _geometryPassProgram,
								   _mvpMatrixLocation,
								   1,
								   false,
								   glm::value_ptr( _camera.getProjectionMatrix() * _camera.getViewMatrix()
												   * _model._transformation ) );
	}
} // namespace M3D_ISICG