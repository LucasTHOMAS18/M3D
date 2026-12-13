#ifndef __LAB_WORK_6_HPP__
#define __LAB_WORK_6_HPP__

#include "GL/gl3w.h"
#include "common/base_lab_work.hpp"
#include "define.hpp"
#include <vector>
#include "common/camera.hpp"
#include "common/models/triangle_mesh_model.hpp"

namespace M3D_ISICG
{
	class LabWork6 : public BaseLabWork
	{
	  public:
		LabWork6() : BaseLabWork() {}
		~LabWork6();

		bool init() override;
		void _initBuffers();
		void _initCamera();
		bool _initGBuffer();
		bool _initPostProcessFBO();
		bool _initGeometryPassProgram();
		bool _initShadingPassProgram();
		bool _initPostProcessProgram();
		void _initQuad();

		void _geometryPass();
		void _shadingPass();
		void _postProcessPass();

		void animate( const float p_deltaTime ) override;
		void render() override;

		void handleEvents( const SDL_Event & p_event ) override;
		void displayUI() override;

		void _updateMvpMatrix();

	  private:
		Vec4f _bgColor = Vec4f( 0.8f, 0.8f, 0.8f, 1.f );

		// Shaders
		GLuint _geometryPassProgram = GL_INVALID_INDEX;
		GLuint _shadingPassProgram	= GL_INVALID_INDEX;
		GLuint _postProcessProgram  = GL_INVALID_INDEX;

		static const std::string _shaderFolder;

		GLint _mvpMatrixLocation	= -1;
		GLint _modelViewLocation	= -1;
		GLint _normalMatrixLocation = -1;

		Camera _camera;
		float  _fovy = 60.f;

		float _cameraSpeed		 = 0.1f;
		float _cameraSensitivity = 0.1f;

		TriangleMeshModel _model;

		Vec3f _lightPosition		 = Vec3f( 1.5f, 1.8f, -0.4f );
		GLint _lightPositionLocation = -1;

		GLint _uGammaLocation = -1;
		// G-Buffer
		GLuint _FBO					 = GL_INVALID_INDEX;
		GLuint _gBufferTextures[ 6 ] = {};
		int	   _selectedTexture		 = 0;

		// Post process
		GLuint _postProcessFBO	   = GL_INVALID_INDEX;
		GLuint _postProcessTexture = GL_INVALID_INDEX;
		float  _gamma			   = 1.0f;

		// Quad
		GLuint _quadVAO = GL_INVALID_INDEX;
		GLuint _quadVBO = GL_INVALID_INDEX;
		GLuint _quadEBO = GL_INVALID_INDEX;
	};
} // namespace M3D_ISICG

#endif // __LAB_WORK_6_HPP__