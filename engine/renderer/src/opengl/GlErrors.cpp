#if defined(__ANDROID__)

#include "GlErrors.h"

#include <GLES3/gl3.h>

#include "axion/core/Log.h"

namespace axion::renderer::opengl {

bool CheckGlError(const char* where) {
  bool ok = true;
  GLenum error = glGetError();
  while (error != GL_NO_ERROR) {
    AXION_LOG_ERROR("GL", "%s: glError 0x%x", where, error);
    ok = false;
    error = glGetError();
  }
  return ok;
}

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
