add_library(axion_renderer STATIC
  src/Renderer.cpp
  src/Camera.cpp
  src/MeshData.cpp
)
add_library(axion::renderer ALIAS axion_renderer)
target_include_directories(axion_renderer PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(axion_renderer PUBLIC cxx_std_20)
target_link_libraries(axion_renderer PUBLIC axion::core axion::math)

if(ANDROID)
  # OpenGL ES 3.0 / EGL backend: compiled only on Android, where the SDK
  # provides libEGL/libGLESv3. Host builds get the portable config/stats API
  # and explicit "unsupported" failures (see Renderer.h).
  target_sources(axion_renderer PRIVATE
    src/opengl/GlErrors.cpp
    src/opengl/GlContext.cpp
    src/opengl/Shader.cpp
    src/opengl/Mesh.cpp
    src/opengl/RendererGl.cpp
  )
  target_link_libraries(axion_renderer PUBLIC EGL GLESv3)
endif()
