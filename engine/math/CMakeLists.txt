add_library(axion_math STATIC
  src/Transform.cpp
)
add_library(axion::math ALIAS axion_math)
target_include_directories(axion_math PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_compile_features(axion_math PUBLIC cxx_std_20)
# GLM is header-only and pinned in cmake/AxionDependencies.cmake.
target_link_libraries(axion_math PUBLIC glm::glm)
