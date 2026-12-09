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

	LabWork6::~LabWork6() { 
		glDeleteProgram( _program );
	}

	void LabWork6::render()
	{
		glClear( GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT );
		
		glm::mat4 modelView	   = _camera.getViewMatrix() * _model._transformation;
		glm::mat3 normalMatrix = glm::transpose( glm::inverse( glm::mat3( modelView ) ) );

		GLint uNormalMatrixLocation = glGetUniformLocation( _program, "uNormalMatrix" );
		GLint uModelViewLocation	= glGetUniformLocation( _program, "uModelView" );

		glProgramUniformMatrix3fv( _program, uNormalMatrixLocation, 1, false, glm::value_ptr( normalMatrix ) );
		glProgramUniformMatrix4fv( _program, uModelViewLocation, 1, false, glm::value_ptr( modelView ) );

		// Lumiere en View space
		Vec3f lightPosition = Vec3f(0, 0, 0);
		glProgramUniform3fv( _program, _lightPositionLocation, 1, glm::value_ptr( lightPosition ) );
		_updateMvpMatrix();

		_model.render(_program);
	}

	bool LabWork6::init()
	{
		std::cout << "Initializing lab work 6..." << std::endl;

		glClearColor( _bgColor.x, _bgColor.y, _bgColor.z, _bgColor.w );
		glEnable( GL_DEPTH_TEST );

		// Compile shaders.
		const std::string vertexShaderStr	= readFile( _shaderFolder + "mesh_texture.vert" );
		const std::string fragmentShaderStr = readFile( _shaderFolder + "mesh_texture.frag" );
		GLuint			  vertexShader		= glCreateShader( GL_VERTEX_SHADER );
		GLuint			  fragmentShader	= glCreateShader( GL_FRAGMENT_SHADER );
		const GLchar *	  vSrc				= vertexShaderStr.c_str();
		const GLchar *	  fSrc				= fragmentShaderStr.c_str();
		glShaderSource( vertexShader, 1, &vSrc, NULL );
		glShaderSource( fragmentShader, 1, &fSrc, NULL );
		
		// Check if shader compilation is ok .
		GLint compiled;

		glCompileShader( vertexShader );
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled ) {
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std ::cerr << " Error compiling vertex shader : " << log << std ::endl;
			return false;
		}

		compiled = NULL;
		glCompileShader( fragmentShader );
		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled ) {
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), NULL, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std ::cerr << " Error compiling fragment shader : " << log << std ::endl;
			return false;
		}

		// Attach the shaders to the program.
		_program = glCreateProgram();
		glAttachShader( _program, vertexShader );
		glAttachShader( _program, fragmentShader );
		glLinkProgram( _program );

		// Check if link is ok .
		GLint linked;
		glGetProgramiv( _program, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( _program, sizeof( log ), NULL, log );
			std ::cerr << " Error linking program : " << log << std ::endl;
			return false;
		}

		glUseProgram( _program );

		// Camera
		_initCamera();

		// Load conference
		_model = TriangleMeshModel();
		_model.load( "bunny_2", "data/models/sponza/sponza.obj" );
		_model._transformation = glm::scale( MAT4F_ID, Vec3f( 0.003f ) );

		_lightPositionLocation = glGetUniformLocation( _program, "uLightPosition" );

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

	void LabWork6::_initGBuffer() { 
		glCreateFramebuffers( 1, &_FBO );
		glCreateTextures( GL_TEXTURE_2D, 6, _gBufferTextures );

		for ( int i = 0; i < 5; i++ ) {
			glTextureStorage2D( _gBufferTextures[ i ], 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		}

		glTextureStorage2D( _gBufferTextures[ 5 ], 1, GL_DEPTH_COMPONENT32F, getWindowWidth(), getWindowHeight() );

		for ( int i = 0; i < 5; i++ ) {
			glNamedFramebufferTexture( _FBO, GL_COLOR_ATTACHMENT0 + i, _gBufferTextures[ i ], 0 );
		}

		glNamedFramebufferTexture( _FBO, GL_DEPTH_ATTACHMENT, _gBufferTextures[ 5 ], 0 );
	}

	void LabWork6::_initCamera()
	{
		_camera					  = Camera();
		_camera.setPosition( Vec3f( 0, 1, 3 ) );
		_camera.setScreenSize(getWindowWidth(), getWindowHeight());
		_camera.setFovy( _fovy );

		_mvpMatrixLocation		  = glGetUniformLocation( _program, "uMVPMatrix" );
	}

	void LabWork6::_updateMvpMatrix()
	{ 
		glProgramUniformMatrix4fv( _program, _mvpMatrixLocation, 1, false, glm::value_ptr( 
			_camera.getProjectionMatrix() * _camera.getViewMatrix() * _model._transformation
		) );
	}
} // namespace M3D_ISICG