add_library(axion_input STATIC
  src/Input.cpp
)
add_library(axion::input ALIAS axion_input)
target_include_directories(axion_input PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(axion_input PUBLIC cxx_std_20)
target_link_libraries(axion_input PUBLIC axion::math)
