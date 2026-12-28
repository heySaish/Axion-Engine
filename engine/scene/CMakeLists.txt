add_library(axion_scene STATIC
  src/Entity.cpp
  src/Scene.cpp
)
add_library(axion::scene ALIAS axion_scene)
target_include_directories(axion_scene PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(axion_scene PUBLIC cxx_std_20)
target_link_libraries(axion_scene PUBLIC axion::core axion::math)
