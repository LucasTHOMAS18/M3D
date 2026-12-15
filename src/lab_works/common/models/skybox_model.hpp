#ifndef __SKYBOX_MODEL_HPP__
#define __SKYBOX_MODEL_HPP__

#include "base_model.hpp"
#include "utils/file_path.hpp"
#include <string>

namespace M3D_ISICG
{
	class SkyboxModel : public BaseModel
	{
	  public:
		SkyboxModel()		   = default;
		virtual ~SkyboxModel() = default;

		// Charge les 6 faces (right, left, top, bottom, front, back) depuis p_dirPath
		bool load( const std::string & p_name, const FilePath & p_dirPath );

		void render( const GLuint p_glProgram ) const override;

		void cleanGL() override;

		inline GLuint getTextureId() const { return _cubemapTexture; }

	  private:
		bool _loadCubemap( const FilePath & p_dirPath );
		void _setupGL();

	  public:
		FilePath _dirPath = "";

	  private:
		GLuint _vao			   = GL_INVALID_INDEX;
		GLuint _vbo			   = GL_INVALID_INDEX;
		GLuint _ebo			   = GL_INVALID_INDEX;
		GLuint _cubemapTexture = GL_INVALID_INDEX;
	};
} // namespace M3D_ISICG

#endif // __SKYBOX_MODEL_HPP__
