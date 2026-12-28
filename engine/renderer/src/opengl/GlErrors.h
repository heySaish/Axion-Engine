#pragma once

#if defined(__ANDROID__)

namespace axion::renderer::opengl {

// Drains glGetError(); logs the first error with `where` context.
// Returns true when no GL error was pending.
bool CheckGlError(const char* where);

}  // namespace axion::renderer::opengl

#endif  // __ANDROID__
