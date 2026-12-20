#include "projet.hpp"
#include "glm/gtc/matrix_transform.hpp"
#include "glm/gtc/type_ptr.hpp"
#include "imgui.h"
#include "utils/random.hpp"
#include "utils/read_file.hpp"
#include <algorithm>
#include <iostream>
#include <vector>

namespace M3D_ISICG
{
	const std::string Projet::_shaderFolder = "src/lab_works/projet/shaders/";

	Projet::~Projet()
	{
		_model.cleanGL();
		_skybox.cleanGL();

		if ( _geometryPassProgram != GL_INVALID_INDEX )
			glDeleteProgram( _geometryPassProgram );
		if ( _shadowPassProgram != GL_INVALID_INDEX )
			glDeleteProgram( _shadowPassProgram );
		if ( _shadingPassProgram != GL_INVALID_INDEX )
			glDeleteProgram( _shadingPassProgram );
		if ( _skyboxProgram != GL_INVALID_INDEX )
			glDeleteProgram( _skyboxProgram );
		if ( _postProcessProgram != GL_INVALID_INDEX )
			glDeleteProgram( _postProcessProgram );

		_destroyGBuffer();
		_destroyShadowMap();
		_destroyPostProcessFBO();

		if ( _quadVAO != GL_INVALID_INDEX )
		{
			glDisableVertexArrayAttrib( _quadVAO, 0 );
			glDeleteVertexArrays( 1, &_quadVAO );
		}
		if ( _quadVBO != GL_INVALID_INDEX )
			glDeleteBuffers( 1, &_quadVBO );
		if ( _quadEBO != GL_INVALID_INDEX )
			glDeleteBuffers( 1, &_quadEBO );
	}

	bool Projet::init()
	{
		std::cout << "Initializing projet..." << std::endl;

		glEnable( GL_DEPTH_TEST );
		glEnable( GL_TEXTURE_CUBE_MAP_SEAMLESS );

		// Programmes shaders
		if ( !_initGeometryPassProgram() )
			return false;
		if ( !_initShadowPassProgram() )
			return false;
		if ( !_initShadingPassProgram() )
			return false;
		if ( !_initSkyboxProgram() )
			return false;
		if ( !_initPostProcessProgram() )
			return false;

		// Camera et lumieres
		_initCamera();
		_initLights();

		// Chargement modele et skybox
		_model = TriangleMeshModel();
		_model.load( "sponza", "data/models/sponza/sponza.obj" );
		_model._transformation = glm::scale( MAT4F_ID, Vec3f( 0.003f ) );

		if ( !_skybox.load( "skybox", "data/skybox" ) )
			return false;

		// Setup G-Buffer, Shadow Map, Post-Process FBO et Quad
		if ( !_initGBuffer() )
			return false;
		if ( !_initShadowMap() )
			return false;
		if ( !_initPostProcessFBO() )
			return false;

		_initQuad();

		std::cout << "Done!" << std::endl;
		return true;
	}

	void Projet::animate( const float p_deltaTime ) {}

	void Projet::render()
	{
		// Shadow pass
		if ( _enableShadows && _dirLight.enabled )
			_shadowPass();

		// Geometry pass
		_geometryPass();

		if ( _selectedTexture == 0 )
		{
			// Shading, skybox et post-process
			_shadingPass();
			if ( _enableSkybox )
				_skyboxPass();
			_postProcessPass();
		}
		else if ( _selectedTexture == 6 )
		{
			// Affichage Shadow Map
			glDisable( GL_DEPTH_TEST );
			glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
			glClearColor( 0.f, 0.f, 0.f, 1.f );
			glClear( GL_COLOR_BUFFER_BIT );

			const int size = std::min( getWindowWidth(), getWindowHeight() );
			const int x	   = ( getWindowWidth() - size ) / 2;
			const int y	   = ( getWindowHeight() - size ) / 2;
			glViewport( x, y, size, size );

			glUseProgram( _postProcessProgram );
			glProgramUniform1i( _postProcessProgram, _uShowDepthLocation, 1 );
			glBindTextureUnit( 0, _shadowMap );

			glBindVertexArray( _quadVAO );
			glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
			glBindVertexArray( 0 );

			glBindTextureUnit( 0, 0 );
			glViewport( 0, 0, getWindowWidth(), getWindowHeight() );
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

	void Projet::resize( const int p_width, const int p_height )
	{
		if ( p_width <= 0 || p_height <= 0 )
			return;

		BaseLabWork::resize( p_width, p_height );
		_camera.setScreenSize( p_width, p_height );

		if ( _FBO != GL_INVALID_INDEX )
		{
			_destroyGBuffer();
			_initGBuffer();
		}
		if ( _postProcessFBO != GL_INVALID_INDEX )
		{
			_destroyPostProcessFBO();
			_initPostProcessFBO();
		}
	}

	void Projet::displayUI()
	{
		ImGui::Begin( "Settings projet" );

		// General
		if ( ImGui::SliderFloat( "FOV", &_fovy, 10.f, 120.f ) )
		{
			_camera.setFovy( _fovy );
		}

		ImGui::Checkbox( "Skybox", &_enableSkybox );
		ImGui::ColorEdit3( "Fond", glm::value_ptr( _bgColor ) );
		ImGui::SliderFloat( "Gamma", &_gamma, 0.1f, 4.f );
		ImGui::SliderFloat( "Ambient", &_ambientFactor, 0.f, 1.f );

		// Directional light
		if ( ImGui::CollapsingHeader( "Directional Light", ImGuiTreeNodeFlags_DefaultOpen ) )
		{
			ImGui::PushID( "DirLight" );
			ImGui::Checkbox( "Activer", &_dirLight.enabled );
			ImGui::DragFloat3( "Direction", glm::value_ptr( _dirLight.direction ), 0.02f, -1.f, 1.f );
			ImGui::ColorEdit3( "Couleur", glm::value_ptr( _dirLight.color ) );
			ImGui::SliderFloat( "Intensite", &_dirLight.intensity, 0.f, 5.f );
			ImGui::Checkbox( "Ombres", &_enableShadows );
			ImGui::Checkbox( "PCF", &_usePCF );
			ImGui::SliderFloat( "Shadow Bias", &_shadowBias, 0.0001f, 0.02f, "%.4f" );
			ImGui::PopID();
		}

		// Point lights
		if ( ImGui::CollapsingHeader( "Point Lights", ImGuiTreeNodeFlags_DefaultOpen ) )
		{
			ImGui::PushID( "PointLights" );

			if ( ImGui::Button( "Ajouter" ) && static_cast<int>( _pointLights.size() ) < MAX_POINT_LIGHTS )
			{
				PointLight newLight;
				newLight.position = Vec3f( 0.f, 1.2f, 0.f );
				_pointLights.push_back( newLight );
				_selectedPointLight = static_cast<int>( _pointLights.size() ) - 1;
			}
			ImGui::SameLine();
			if ( ImGui::Button( "Supprimer" ) && !_pointLights.empty() )
			{
				_pointLights.erase( _pointLights.begin() + _selectedPointLight );
				if ( _selectedPointLight >= static_cast<int>( _pointLights.size() ) )
					_selectedPointLight = std::max( 0, static_cast<int>( _pointLights.size() ) - 1 );
			}

			if ( !_pointLights.empty() )
			{
				ImGui::SliderInt( "Selection", &_selectedPointLight, 0, static_cast<int>( _pointLights.size() ) - 1 );

				PointLight & light = _pointLights[ _selectedPointLight ];
				ImGui::Checkbox( "Activer", &light.enabled );
				ImGui::DragFloat3( "Position", glm::value_ptr( light.position ), 0.05f );
				ImGui::ColorEdit3( "Couleur", glm::value_ptr( light.color ) );
				ImGui::SliderFloat( "Intensite", &light.intensity, 0.f, 10.f );
				ImGui::SliderFloat( "Rayon", &light.radius, 0.5f, 15.f );
			}

			ImGui::PopID();
		}

		// Spot light
		if ( ImGui::CollapsingHeader( "Spot Light" ) )
		{
			ImGui::PushID( "SpotLight" );
			ImGui::Checkbox( "Activer", &_spotLight.enabled );
			ImGui::Checkbox( "Attacher a la camera", &_spotLight.attachToCamera );
			if ( !_spotLight.attachToCamera )
			{
				ImGui::DragFloat3( "Position", glm::value_ptr( _spotLight.position ), 0.05f );
				ImGui::DragFloat3( "Direction", glm::value_ptr( _spotLight.direction ), 0.02f, -1.f, 1.f );
			}
			ImGui::ColorEdit3( "Couleur", glm::value_ptr( _spotLight.color ) );
			ImGui::SliderFloat( "Intensite", &_spotLight.intensity, 0.f, 10.f );
			ImGui::SliderFloat( "Rayon", &_spotLight.radius, 0.5f, 20.f );
			ImGui::SliderFloat( "Angle interne", &_spotLight.innerAngleDeg, 1.f, 60.f );
			ImGui::SliderFloat( "Angle externe", &_spotLight.outerAngleDeg, _spotLight.innerAngleDeg + 0.5f, 80.f );
			if ( _spotLight.outerAngleDeg <= _spotLight.innerAngleDeg )
				_spotLight.outerAngleDeg = _spotLight.innerAngleDeg + 0.5f;
			ImGui::PopID();
		}

		// G-Buffer
		const char * textures[] = { "Shading", "Position", "Normal", "Ambient", "Diffuse", "Specular", "Shadow Map" };
		if ( ImGui::BeginListBox( "G-Buffer" ) )
		{
			for ( int i = 0; i < 7; i++ )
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

	void Projet::handleEvents( const SDL_Event & p_event )
	{
		if ( p_event.type == SDL_KEYDOWN )
		{
			switch ( p_event.key.keysym.scancode )
			{
			case SDL_SCANCODE_W:
				_camera.moveFront( _cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_S:
				_camera.moveFront( -_cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_A:
				_camera.moveRight( -_cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_D:
				_camera.moveRight( _cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_R:
				_camera.moveUp( _cameraSpeed );
				_updateMvpMatrix();
				break;
			case SDL_SCANCODE_F:
				_camera.moveUp( -_cameraSpeed );
				_updateMvpMatrix();
				break;
			default: break;
			}
		}

		if ( p_event.type == SDL_MOUSEMOTION && p_event.motion.state & SDL_BUTTON_LMASK
			 && !ImGui::GetIO().WantCaptureMouse )
		{
			_camera.rotate( p_event.motion.xrel * _cameraSensitivity, p_event.motion.yrel * _cameraSensitivity );
			_updateMvpMatrix();
		}
	}

	bool Projet::_createProgram( GLuint & p_program, const std::string & p_vertFile, const std::string & p_fragFile )
	{
		const std::string vertexShaderStr	= readFile( _shaderFolder + p_vertFile );
		const std::string fragmentShaderStr = readFile( _shaderFolder + p_fragFile );

		const GLuint   vertexShader	  = glCreateShader( GL_VERTEX_SHADER );
		const GLuint   fragmentShader = glCreateShader( GL_FRAGMENT_SHADER );
		const GLchar * vSrc			  = vertexShaderStr.c_str();
		const GLchar * fSrc			  = fragmentShaderStr.c_str();

		glShaderSource( vertexShader, 1, &vSrc, nullptr );
		glShaderSource( fragmentShader, 1, &fSrc, nullptr );

		GLint compiled = GL_FALSE;
		glCompileShader( vertexShader );
		glGetShaderiv( vertexShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( vertexShader, sizeof( log ), nullptr, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling vertex shader (" << p_vertFile << "): " << log << std::endl;
			return false;
		}

		glCompileShader( fragmentShader );
		glGetShaderiv( fragmentShader, GL_COMPILE_STATUS, &compiled );
		if ( !compiled )
		{
			GLchar log[ 1024 ];
			glGetShaderInfoLog( fragmentShader, sizeof( log ), nullptr, log );
			glDeleteShader( vertexShader );
			glDeleteShader( fragmentShader );
			std::cerr << "Error compiling fragment shader (" << p_fragFile << "): " << log << std::endl;
			return false;
		}

		p_program = glCreateProgram();
		glAttachShader( p_program, vertexShader );
		glAttachShader( p_program, fragmentShader );
		glLinkProgram( p_program );

		glDeleteShader( vertexShader );
		glDeleteShader( fragmentShader );

		GLint linked = GL_FALSE;
		glGetProgramiv( p_program, GL_LINK_STATUS, &linked );
		if ( !linked )
		{
			GLchar log[ 1024 ];
			glGetProgramInfoLog( p_program, sizeof( log ), nullptr, log );
			glDeleteProgram( p_program );
			p_program = GL_INVALID_INDEX;
			std::cerr << "Error linking program (" << p_vertFile << ", " << p_fragFile << "): " << log << std::endl;
			return false;
		}

		return true;
	}

	bool Projet::_initPostProcessFBO()
	{
		glCreateFramebuffers( 1, &_postProcessFBO );
		glCreateTextures( GL_TEXTURE_2D, 1, &_postProcessTexture );

		glTextureStorage2D( _postProcessTexture, 1, GL_RGBA32F, getWindowWidth(), getWindowHeight() );
		glTextureParameteri( _postProcessTexture, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		glTextureParameteri( _postProcessTexture, GL_TEXTURE_MAG_FILTER, GL_NEAREST );

		glNamedFramebufferTexture( _postProcessFBO, GL_COLOR_ATTACHMENT0, _postProcessTexture, 0 );
		glNamedFramebufferTexture( _postProcessFBO, GL_DEPTH_ATTACHMENT, _gBufferTextures[ 5 ], 0 );

		if ( glCheckNamedFramebufferStatus( _postProcessFBO, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Error creating Post Process FBO" << std::endl;
			return false;
		}

		return true;
	}

	void Projet::_destroyPostProcessFBO()
	{
		if ( _postProcessFBO != GL_INVALID_INDEX )
		{
			glDeleteFramebuffers( 1, &_postProcessFBO );
			_postProcessFBO = GL_INVALID_INDEX;
		}
		if ( _postProcessTexture != GL_INVALID_INDEX )
		{
			glDeleteTextures( 1, &_postProcessTexture );
			_postProcessTexture = GL_INVALID_INDEX;
		}
	}

	bool Projet::_initGBuffer()
	{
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

		for ( int i = 0; i < 5; i++ )
		{
			glNamedFramebufferTexture( _FBO, GL_COLOR_ATTACHMENT0 + i, _gBufferTextures[ i ], 0 );
		}
		glNamedFramebufferTexture( _FBO, GL_DEPTH_ATTACHMENT, _gBufferTextures[ 5 ], 0 );

		const GLenum drawBuffers[ 5 ] = {
			GL_COLOR_ATTACHMENT0,
			GL_COLOR_ATTACHMENT1,
			GL_COLOR_ATTACHMENT2,
			GL_COLOR_ATTACHMENT3,
			GL_COLOR_ATTACHMENT4
		};
		glNamedFramebufferDrawBuffers( _FBO, 5, drawBuffers );

		if ( glCheckNamedFramebufferStatus( _FBO, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Error creating G-Buffer FBO" << std::endl;
			return false;
		}

		return true;
	}

	void Projet::_destroyGBuffer()
	{
		if ( _FBO != GL_INVALID_INDEX )
		{
			glDeleteFramebuffers( 1, &_FBO );
			_FBO = GL_INVALID_INDEX;
		}
		if ( _gBufferTextures[ 0 ] != GL_INVALID_INDEX )
		{
			glDeleteTextures( 6, _gBufferTextures );
			for ( int i = 0; i < 6; i++ )
				_gBufferTextures[ i ] = GL_INVALID_INDEX;
		}
	}

	bool Projet::_initShadowMap()
	{
		glCreateFramebuffers( 1, &_shadowFBO );
		glCreateTextures( GL_TEXTURE_2D, 1, &_shadowMap );

		glTextureStorage2D( _shadowMap, 1, GL_DEPTH_COMPONENT32F, _shadowMapSize, _shadowMapSize );
		glTextureParameteri( _shadowMap, GL_TEXTURE_MIN_FILTER, GL_NEAREST );
		glTextureParameteri( _shadowMap, GL_TEXTURE_MAG_FILTER, GL_NEAREST );
		glTextureParameteri( _shadowMap, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER );
		glTextureParameteri( _shadowMap, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER );
		const float borderColor[ 4 ] = { 1.f, 1.f, 1.f, 1.f };
		glTextureParameterfv( _shadowMap, GL_TEXTURE_BORDER_COLOR, borderColor );

		glNamedFramebufferTexture( _shadowFBO, GL_DEPTH_ATTACHMENT, _shadowMap, 0 );
		glNamedFramebufferDrawBuffer( _shadowFBO, GL_NONE );
		glNamedFramebufferReadBuffer( _shadowFBO, GL_NONE );

		if ( glCheckNamedFramebufferStatus( _shadowFBO, GL_FRAMEBUFFER ) != GL_FRAMEBUFFER_COMPLETE )
		{
			std::cerr << "Error creating Shadow Map FBO" << std::endl;
			return false;
		}

		return true;
	}

	void Projet::_destroyShadowMap()
	{
		if ( _shadowFBO != GL_INVALID_INDEX )
		{
			glDeleteFramebuffers( 1, &_shadowFBO );
			_shadowFBO = GL_INVALID_INDEX;
		}
		if ( _shadowMap != GL_INVALID_INDEX )
		{
			glDeleteTextures( 1, &_shadowMap );
			_shadowMap = GL_INVALID_INDEX;
		}
	}

	bool Projet::_initGeometryPassProgram()
	{
		if ( !_createProgram( _geometryPassProgram, "geometry_pass.vert", "geometry_pass.frag" ) )
			return false;

		_mvpMatrixLocation	  = glGetUniformLocation( _geometryPassProgram, "uMVPMatrix" );
		_modelViewLocation	  = glGetUniformLocation( _geometryPassProgram, "uModelView" );
		_normalMatrixLocation = glGetUniformLocation( _geometryPassProgram, "uNormalMatrix" );

		return true;
	}

	bool Projet::_initShadowPassProgram()
	{
		if ( !_createProgram( _shadowPassProgram, "shadow_pass.vert", "shadow_pass.frag" ) )
			return false;

		_uShadowLightSpaceLocation = glGetUniformLocation( _shadowPassProgram, "uLightSpaceMatrix" );
		_uShadowModelLocation	   = glGetUniformLocation( _shadowPassProgram, "uModelMatrix" );

		return true;
	}

	bool Projet::_initShadingPassProgram()
	{
		if ( !_createProgram( _shadingPassProgram, "shading_pass.vert", "shading_pass.frag" ) )
			return false;

		// General
		_uBgColorLocation			= glGetUniformLocation( _shadingPassProgram, "uBgColor" );
		_uAmbientFactorLocation		= glGetUniformLocation( _shadingPassProgram, "uAmbientFactor" );
		_uViewToLightMatrixLocation = glGetUniformLocation( _shadingPassProgram, "uViewToLightMatrix" );
		_uEnableShadowsLocation		= glGetUniformLocation( _shadingPassProgram, "uEnableShadows" );
		_uUsePCFLocation			= glGetUniformLocation( _shadingPassProgram, "uUsePCF" );
		_uShadowBiasLocation		= glGetUniformLocation( _shadingPassProgram, "uShadowBias" );

		// Directional light
		_dirLightLocations.direction = glGetUniformLocation( _shadingPassProgram, "uDirLight.direction" );
		_dirLightLocations.color	 = glGetUniformLocation( _shadingPassProgram, "uDirLight.color" );
		_dirLightLocations.intensity = glGetUniformLocation( _shadingPassProgram, "uDirLight.intensity" );
		_dirLightLocations.enabled	 = glGetUniformLocation( _shadingPassProgram, "uDirLight.enabled" );

		// Point lights
		_uNbPointLightsLocation = glGetUniformLocation( _shadingPassProgram, "uNbPointLights" );
		for ( int i = 0; i < MAX_POINT_LIGHTS; ++i )
		{
			const std::string prefix = "uPointLights[" + std::to_string( i ) + "].";
			_pointLightLocations[ i ].position	= glGetUniformLocation( _shadingPassProgram, ( prefix + "position" ).c_str() );
			_pointLightLocations[ i ].color		= glGetUniformLocation( _shadingPassProgram, ( prefix + "color" ).c_str() );
			_pointLightLocations[ i ].intensity = glGetUniformLocation( _shadingPassProgram, ( prefix + "intensity" ).c_str() );
			_pointLightLocations[ i ].radius	= glGetUniformLocation( _shadingPassProgram, ( prefix + "radius" ).c_str() );
		}

		// Spot light
		_spotLightLocations.position  = glGetUniformLocation( _shadingPassProgram, "uSpotLight.position" );
		_spotLightLocations.direction = glGetUniformLocation( _shadingPassProgram, "uSpotLight.direction" );
		_spotLightLocations.color	  = glGetUniformLocation( _shadingPassProgram, "uSpotLight.color" );
		_spotLightLocations.intensity = glGetUniformLocation( _shadingPassProgram, "uSpotLight.intensity" );
		_spotLightLocations.radius	  = glGetUniformLocation( _shadingPassProgram, "uSpotLight.radius" );
		_spotLightLocations.innerCos  = glGetUniformLocation( _shadingPassProgram, "uSpotLight.innerCos" );
		_spotLightLocations.outerCos  = glGetUniformLocation( _shadingPassProgram, "uSpotLight.outerCos" );
		_spotLightLocations.enabled	  = glGetUniformLocation( _shadingPassProgram, "uSpotLight.enabled" );

		return true;
	}

	bool Projet::_initSkyboxProgram()
	{
		if ( !_createProgram( _skyboxProgram, "skybox.vert", "skybox.frag" ) )
			return false;

		_uSkyboxViewLocation = glGetUniformLocation( _skyboxProgram, "uViewMatrix" );
		_uSkyboxProjLocation = glGetUniformLocation( _skyboxProgram, "uProjectionMatrix" );

		return true;
	}

	bool Projet::_initPostProcessProgram()
	{
		if ( !_createProgram( _postProcessProgram, "shading_pass.vert", "post_process.frag" ) )
			return false;

		_uGammaLocation		= glGetUniformLocation( _postProcessProgram, "uGamma" );
		_uShowDepthLocation = glGetUniformLocation( _postProcessProgram, "uShowDepth" );

		return true;
	}

	void Projet::_initQuad()
	{
		const std::vector<Vec2f>  vertices = { Vec2f( -1.f, 1.f ), Vec2f( 1.f, 1.f ), Vec2f( 1.f, -1.f ), Vec2f( -1.f, -1.f ) };
		const std::vector<GLuint> indices  = { 0, 3, 2, 0, 2, 1 };

		glCreateBuffers( 1, &_quadVBO );
		glNamedBufferData( _quadVBO, vertices.size() * sizeof( Vec2f ), vertices.data(), GL_STATIC_DRAW );

		glCreateVertexArrays( 1, &_quadVAO );
		glEnableVertexArrayAttrib( _quadVAO, 0 );
		glVertexArrayAttribFormat( _quadVAO, 0, 2, GL_FLOAT, GL_FALSE, 0 );
		glVertexArrayVertexBuffer( _quadVAO, 0, _quadVBO, 0, sizeof( Vec2f ) );
		glVertexArrayAttribBinding( _quadVAO, 0, 0 );

		glCreateBuffers( 1, &_quadEBO );
		glNamedBufferData( _quadEBO, indices.size() * sizeof( GLuint ), indices.data(), GL_STATIC_DRAW );
		glVertexArrayElementBuffer( _quadVAO, _quadEBO );
	}

	void Projet::_initLights()
	{
		// Directional light
		_dirLight.direction = glm::normalize( Vec3f( -0.4f, -1.f, -0.3f ) );
		_dirLight.color		= Vec3f( 1.f, 0.95f, 0.88f );
		_dirLight.intensity = 0.8f;
		_dirLight.enabled	= true;

		// Point lights
		_pointLights.clear();
		_pointLights.push_back( { Vec3f( -2.2f, 1.0f, 0.9f ), Vec3f( 1.f, 0.65f, 0.25f ), 2.5f, 4.5f, true } );
		_pointLights.push_back( { Vec3f( 2.2f, 1.0f, 0.9f ), Vec3f( 1.f, 0.65f, 0.25f ), 2.5f, 4.5f, true } );
		_pointLights.push_back( { Vec3f( -2.2f, 1.0f, -0.9f ), Vec3f( 0.35f, 0.65f, 1.f ), 2.5f, 4.5f, true } );
		_pointLights.push_back( { Vec3f( 2.2f, 1.0f, -0.9f ), Vec3f( 1.f, 0.45f, 0.55f ), 2.5f, 4.5f, true } );

		// Spot light
		_spotLight.position		  = Vec3f( 0.f, 2.2f, 0.f );
		_spotLight.direction	  = Vec3f( 0.f, -1.f, 0.f );
		_spotLight.color		  = Vec3f( 1.f, 0.98f, 0.9f );
		_spotLight.intensity	  = 3.f;
		_spotLight.radius		  = 8.f;
		_spotLight.innerAngleDeg  = 12.f;
		_spotLight.outerAngleDeg  = 22.f;
		_spotLight.enabled		  = false;
		_spotLight.attachToCamera = true;
	}

	void Projet::_shadowPass()
	{
		const Vec3f dirWorld = glm::length( _dirLight.direction ) > 0.001f ? glm::normalize( _dirLight.direction ) : Vec3f( 0.f, -1.f, 0.f );
		const Vec3f center	 = Vec3f( 0.f, 1.5f, 0.f );
		const Vec3f lightPos = center - dirWorld * 10.f;
		const Vec3f up		 = ( std::abs( dirWorld.y ) > 0.99f ) ? Vec3f( 0.f, 0.f, 1.f ) : Vec3f( 0.f, 1.f, 0.f );

		const Mat4f lightView = glm::lookAt( lightPos, center, up );
		const Mat4f lightProj = glm::ortho( -7.5f, 7.5f, -7.5f, 7.5f, 0.5f, 22.f );
		_lightSpaceMatrix	  = lightProj * lightView;

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _shadowFBO );
		glViewport( 0, 0, _shadowMapSize, _shadowMapSize );
		glEnable( GL_DEPTH_TEST );
		glClear( GL_DEPTH_BUFFER_BIT );

		glUseProgram( _shadowPassProgram );
		glProgramUniformMatrix4fv( _shadowPassProgram, _uShadowLightSpaceLocation, 1, GL_FALSE, glm::value_ptr( _lightSpaceMatrix ) );
		glProgramUniformMatrix4fv( _shadowPassProgram, _uShadowModelLocation, 1, GL_FALSE, glm::value_ptr( _model._transformation ) );

		_model.render( _shadowPassProgram );

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
		glViewport( 0, 0, getWindowWidth(), getWindowHeight() );
	}

	void Projet::_geometryPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _FBO );
		glEnable( GL_DEPTH_TEST );
		glClearColor( 0.f, 0.f, 0.f, 0.f );
		glClear( GL_DEPTH_BUFFER_BIT | GL_COLOR_BUFFER_BIT );

		glUseProgram( _geometryPassProgram );

		const Mat4f modelView	 = _camera.getViewMatrix() * _model._transformation;
		const Mat3f normalMatrix = glm::transpose( glm::inverse( Mat3f( modelView ) ) );

		glProgramUniformMatrix4fv( _geometryPassProgram, _modelViewLocation, 1, GL_FALSE, glm::value_ptr( modelView ) );
		glProgramUniformMatrix3fv( _geometryPassProgram, _normalMatrixLocation, 1, GL_FALSE, glm::value_ptr( normalMatrix ) );
		_updateMvpMatrix();

		_model.render( _geometryPassProgram );

		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
	}

	void Projet::_shadingPass()
	{
		glDisable( GL_DEPTH_TEST );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _postProcessFBO );
		glClearColor( 0.f, 0.f, 0.f, 1.f );
		glClear( GL_COLOR_BUFFER_BIT );

		glUseProgram( _shadingPassProgram );

		const Mat4f & viewMatrix = _camera.getViewMatrix();

		// General
		const Mat4f viewToLightMatrix = _lightSpaceMatrix * glm::inverse( viewMatrix );
		glProgramUniform3fv( _shadingPassProgram, _uBgColorLocation, 1, glm::value_ptr( _bgColor ) );
		glProgramUniform1f( _shadingPassProgram, _uAmbientFactorLocation, _ambientFactor );
		glProgramUniformMatrix4fv( _shadingPassProgram, _uViewToLightMatrixLocation, 1, GL_FALSE, glm::value_ptr( viewToLightMatrix ) );
		glProgramUniform1i( _shadingPassProgram, _uEnableShadowsLocation, _enableShadows ? 1 : 0 );
		glProgramUniform1i( _shadingPassProgram, _uUsePCFLocation, _usePCF ? 1 : 0 );
		glProgramUniform1f( _shadingPassProgram, _uShadowBiasLocation, _shadowBias );

		// Directional light
		const Vec3f dirWorld = glm::length( _dirLight.direction ) > 0.001f ? glm::normalize( _dirLight.direction ) : Vec3f( 0.f, -1.f, 0.f );
		const Vec3f dirView	 = glm::normalize( Mat3f( viewMatrix ) * dirWorld );
		glProgramUniform3fv( _shadingPassProgram, _dirLightLocations.direction, 1, glm::value_ptr( dirView ) );
		glProgramUniform3fv( _shadingPassProgram, _dirLightLocations.color, 1, glm::value_ptr( _dirLight.color ) );
		glProgramUniform1f( _shadingPassProgram, _dirLightLocations.intensity, _dirLight.intensity );
		glProgramUniform1i( _shadingPassProgram, _dirLightLocations.enabled, _dirLight.enabled ? 1 : 0 );

		// Point lights
		int activePointLights = 0;
		for ( const PointLight & light : _pointLights )
		{
			if ( !light.enabled )
				continue;
			if ( activePointLights >= MAX_POINT_LIGHTS )
				break;

			const Vec3f posView = Vec3f( viewMatrix * Vec4f( light.position, 1.f ) );
			glProgramUniform3fv( _shadingPassProgram, _pointLightLocations[ activePointLights ].position, 1, glm::value_ptr( posView ) );
			glProgramUniform3fv( _shadingPassProgram, _pointLightLocations[ activePointLights ].color, 1, glm::value_ptr( light.color ) );
			glProgramUniform1f( _shadingPassProgram, _pointLightLocations[ activePointLights ].intensity, light.intensity );
			glProgramUniform1f( _shadingPassProgram, _pointLightLocations[ activePointLights ].radius, light.radius );
			++activePointLights;
		}
		glProgramUniform1i( _shadingPassProgram, _uNbPointLightsLocation, activePointLights );

		// Spot light
		Vec3f spotPosView = VEC3F_ZERO;
		Vec3f spotDirView = Vec3f( 0.f, 0.f, -1.f );
		if ( !_spotLight.attachToCamera )
		{
			const Vec3f spotDirWorld = glm::length( _spotLight.direction ) > 0.001f ? glm::normalize( _spotLight.direction ) : Vec3f( 0.f, -1.f, 0.f );
			spotPosView				 = Vec3f( viewMatrix * Vec4f( _spotLight.position, 1.f ) );
			spotDirView				 = glm::normalize( Mat3f( viewMatrix ) * spotDirWorld );
		}
		glProgramUniform3fv( _shadingPassProgram, _spotLightLocations.position, 1, glm::value_ptr( spotPosView ) );
		glProgramUniform3fv( _shadingPassProgram, _spotLightLocations.direction, 1, glm::value_ptr( spotDirView ) );
		glProgramUniform3fv( _shadingPassProgram, _spotLightLocations.color, 1, glm::value_ptr( _spotLight.color ) );
		glProgramUniform1f( _shadingPassProgram, _spotLightLocations.intensity, _spotLight.intensity );
		glProgramUniform1f( _shadingPassProgram, _spotLightLocations.radius, _spotLight.radius );
		glProgramUniform1f( _shadingPassProgram, _spotLightLocations.innerCos, glm::cos( glm::radians( _spotLight.innerAngleDeg ) ) );
		glProgramUniform1f( _shadingPassProgram, _spotLightLocations.outerCos, glm::cos( glm::radians( _spotLight.outerAngleDeg ) ) );
		glProgramUniform1i( _shadingPassProgram, _spotLightLocations.enabled, _spotLight.enabled ? 1 : 0 );

		// G-Buffer et Shadow map
		for ( int i = 0; i < 5; i++ )
		{
			glBindTextureUnit( i, _gBufferTextures[ i ] );
		}
		glBindTextureUnit( 5, _shadowMap );

		glBindVertexArray( _quadVAO );
		glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );

		for ( int i = 0; i < 5; i++ )
		{
			glBindTextureUnit( i, 0 );
		}
		glBindTextureUnit( 5, 0 );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
	}

	void Projet::_skyboxPass()
	{
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, _postProcessFBO );
		glEnable( GL_DEPTH_TEST );
		glDepthFunc( GL_LEQUAL );
		glDepthMask( GL_FALSE );

		glUseProgram( _skyboxProgram );
		glProgramUniformMatrix4fv( _skyboxProgram, _uSkyboxViewLocation, 1, GL_FALSE, glm::value_ptr( _camera.getViewMatrix() ) );
		glProgramUniformMatrix4fv( _skyboxProgram, _uSkyboxProjLocation, 1, GL_FALSE, glm::value_ptr( _camera.getProjectionMatrix() ) );

		_skybox.render( _skyboxProgram );

		glDepthMask( GL_TRUE );
		glDepthFunc( GL_LESS );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
	}

	void Projet::_postProcessPass()
	{
		glDisable( GL_DEPTH_TEST );
		glBindFramebuffer( GL_DRAW_FRAMEBUFFER, 0 );
		glClear( GL_COLOR_BUFFER_BIT );

		glUseProgram( _postProcessProgram );
		glProgramUniform1i( _postProcessProgram, _uShowDepthLocation, 0 );
		glProgramUniform1f( _postProcessProgram, _uGammaLocation, _gamma );

		glBindTextureUnit( 0, _postProcessTexture );

		glBindVertexArray( _quadVAO );
		glDrawElements( GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0 );
		glBindVertexArray( 0 );

		glBindTextureUnit( 0, 0 );
	}

	void Projet::_initCamera()
	{
		_camera = Camera();
		_camera.setPosition( Vec3f( 2.35f, 0.75f, -0.1f ) );
		_camera.setLookAt( Vec3f( -3.0f, 1.95f, -0.1f ) );
		_camera.setScreenSize( getWindowWidth(), getWindowHeight() );
		_camera.setFovy( _fovy );
	}

	void Projet::_updateMvpMatrix()
	{
		const Mat4f mvp = _camera.getProjectionMatrix() * _camera.getViewMatrix() * _model._transformation;
		glProgramUniformMatrix4fv( _geometryPassProgram, _mvpMatrixLocation, 1, GL_FALSE, glm::value_ptr( mvp ) );
	}
} // namespace M3D_ISICG
