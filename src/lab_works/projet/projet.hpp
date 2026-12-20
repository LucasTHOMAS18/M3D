#ifndef __PROJET_HPP__
#define __PROJET_HPP__

#include "GL/gl3w.h"
#include "common/base_lab_work.hpp"
#include "common/camera.hpp"
#include "common/models/skybox_model.hpp"
#include "common/models/triangle_mesh_model.hpp"
#include "define.hpp"
#include <string>
#include <vector>

namespace M3D_ISICG
{
	// Lights
	struct DirectionalLight
	{
		Vec3f direction = Vec3f( -0.4f, -1.f, -0.3f );
		Vec3f color		= Vec3f( 1.f, 0.95f, 0.88f );
		float intensity = 0.8f;
		bool  enabled	= true;
	};

	struct PointLight
	{
		Vec3f position	= VEC3F_ZERO;
		Vec3f color		= Vec3f( 1.f );
		float intensity = 2.f;
		float radius	= 4.5f;
		bool  enabled	= true;
	};

	struct SpotLight
	{
		Vec3f position		 = Vec3f( 0.f, 2.2f, 0.f );
		Vec3f direction		 = Vec3f( 0.f, -1.f, 0.f );
		Vec3f color			 = Vec3f( 1.f, 0.98f, 0.9f );
		float intensity		 = 3.f;
		float radius		 = 8.f;
		float innerAngleDeg	 = 12.f;
		float outerAngleDeg	 = 22.f;
		bool  enabled		 = false;
		bool  attachToCamera = true;
	};

	class Projet : public BaseLabWork
	{
	  public:
		Projet() : BaseLabWork() {}
		~Projet();

		bool init() override;
		void animate( const float p_deltaTime ) override;
		void render() override;

		void handleEvents( const SDL_Event & p_event ) override;
		void displayUI() override;
		void resize( const int p_width, const int p_height ) override;

	  private:
		static constexpr int MAX_POINT_LIGHTS = 16;

		struct DirectionalLightLocations
		{
			GLint direction = -1;
			GLint color		= -1;
			GLint intensity = -1;
			GLint enabled	= -1;
		};

		struct PointLightLocations
		{
			GLint position	= -1;
			GLint color		= -1;
			GLint intensity = -1;
			GLint radius	= -1;
		};

		struct SpotLightLocations
		{
			GLint position	= -1;
			GLint direction = -1;
			GLint color		= -1;
			GLint intensity = -1;
			GLint radius	= -1;
			GLint innerCos	= -1;
			GLint outerCos	= -1;
			GLint enabled	= -1;
		};

		bool _createProgram( GLuint & p_program, const std::string & p_vertFile, const std::string & p_fragFile );

		void _initCamera();
		void _initLights();
		bool _initGBuffer();
		void _destroyGBuffer();
		bool _initShadowMap();
		void _destroyShadowMap();
		bool _initPostProcessFBO();
		void _destroyPostProcessFBO();
		bool _initGeometryPassProgram();
		bool _initShadowPassProgram();
		bool _initShadingPassProgram();
		bool _initSkyboxProgram();
		bool _initPostProcessProgram();
		void _initQuad();

		void _shadowPass();
		void _geometryPass();
		void _shadingPass();
		void _skyboxPass();
		void _postProcessPass();

		void _updateMvpMatrix();

	  private:
		Vec4f _bgColor = Vec4f( 0.53f, 0.72f, 0.90f, 1.f );

		// Shaders
		GLuint _geometryPassProgram = GL_INVALID_INDEX;
		GLuint _shadowPassProgram	= GL_INVALID_INDEX;
		GLuint _shadingPassProgram	= GL_INVALID_INDEX;
		GLuint _skyboxProgram		= GL_INVALID_INDEX;
		GLuint _postProcessProgram	= GL_INVALID_INDEX;

		static const std::string _shaderFolder;

		// Uniform locations
		GLint					  _mvpMatrixLocation		  = -1;
		GLint					  _modelViewLocation		  = -1;
		GLint					  _normalMatrixLocation		  = -1;
		GLint					  _uShadowLightSpaceLocation  = -1;
		GLint					  _uShadowModelLocation		  = -1;
		GLint					  _uBgColorLocation			  = -1;
		GLint					  _uAmbientFactorLocation	  = -1;
		GLint					  _uNbPointLightsLocation	  = -1;
		GLint					  _uViewToLightMatrixLocation = -1;
		GLint					  _uEnableShadowsLocation	  = -1;
		GLint					  _uUsePCFLocation			  = -1;
		GLint					  _uShadowBiasLocation		  = -1;
		DirectionalLightLocations _dirLightLocations;
		PointLightLocations		  _pointLightLocations[ MAX_POINT_LIGHTS ];
		SpotLightLocations		  _spotLightLocations;
		GLint					  _uSkyboxViewLocation = -1;
		GLint					  _uSkyboxProjLocation = -1;
		GLint					  _uGammaLocation	   = -1;
		GLint					  _uShowDepthLocation  = -1;

		// Camera
		Camera _camera;
		float  _fovy			  = 60.f;
		float  _cameraSpeed		  = 0.1f;
		float  _cameraSensitivity = 0.1f;

		// Scene
		TriangleMeshModel _model;
		SkyboxModel		  _skybox;
		bool			  _enableSkybox = true;

		// Lights
		float					_ambientFactor		= 0.15f;
		DirectionalLight		_dirLight;
		std::vector<PointLight> _pointLights;
		int						_selectedPointLight = 0;
		SpotLight				_spotLight;

		// Shadow map
		GLuint _shadowFBO		= GL_INVALID_INDEX;
		GLuint _shadowMap		= GL_INVALID_INDEX;
		int	   _shadowMapSize	= 2048;
		Mat4f  _lightSpaceMatrix = MAT4F_ID;
		bool   _enableShadows	= true;
		bool   _usePCF			= true;
		float  _shadowBias		= 0.002f;

		// G-Buffer
		GLuint _FBO					 = GL_INVALID_INDEX;
		GLuint _gBufferTextures[ 6 ] = { GL_INVALID_INDEX, GL_INVALID_INDEX, GL_INVALID_INDEX,
										 GL_INVALID_INDEX, GL_INVALID_INDEX, GL_INVALID_INDEX };
		int	   _selectedTexture		 = 0;

		// Post process
		GLuint _postProcessFBO	   = GL_INVALID_INDEX;
		GLuint _postProcessTexture = GL_INVALID_INDEX;
		float  _gamma			   = 1.0f;

		// Fullscreen quad
		GLuint _quadVAO = GL_INVALID_INDEX;
		GLuint _quadVBO = GL_INVALID_INDEX;
		GLuint _quadEBO = GL_INVALID_INDEX;
	};
} // namespace M3D_ISICG

#endif // __PROJET_HPP__
