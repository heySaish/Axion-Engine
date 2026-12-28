add_executable(axion_tests
  TestMain.cpp
  CoreTests.cpp
  MathTests.cpp
  InputTests.cpp
  AssetsTests.cpp
  SceneTests.cpp
  RendererConfigTests.cpp
)
target_compile_features(axion_tests PRIVATE cxx_std_20)
target_link_libraries(axion_tests PRIVATE
  axion::core
  axion::math
  axion::input
  axion::assets
  axion::scene
  axion::renderer
)

add_test(NAME axion_host_tests COMMAND axion_tests)
set_tests_properties(axion_host_tests PROPERTIES TIMEOUT 60)
