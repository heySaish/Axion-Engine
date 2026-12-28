add_library(axion_assets STATIC
  src/FileSystem.cpp
  src/AssetManager.cpp
)
add_library(axion::assets ALIAS axion_assets)
target_include_directories(axion_assets PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(axion_assets PUBLIC cxx_std_20)
target_link_libraries(axion_assets PUBLIC axion::core)
