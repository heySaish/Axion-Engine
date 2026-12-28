add_library(axion_core STATIC
  src/Log.cpp
  src/Time.cpp
  src/Memory.cpp
)
add_library(axion::core ALIAS axion_core)
target_include_directories(axion_core PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(axion_core PUBLIC cxx_std_20)
