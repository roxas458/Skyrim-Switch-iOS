cmake_minimum_required(VERSION 3.21)
project(SkyrimSwitchIOS VERSION 0.3.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(switch_runtime STATIC runtime/src/runtime.cpp runtime/src/game_data.cpp runtime/src/nso.cpp)
target_include_directories(switch_runtime PUBLIC runtime/include)
target_compile_definitions(switch_runtime PRIVATE PORT_VERSION="${PROJECT_VERSION}")

if(CMAKE_SYSTEM_NAME STREQUAL "iOS")
  enable_language(OBJCXX)
  add_executable(SkyrimSwitchIOS MACOSX_BUNDLE ios/main.mm)
  target_link_libraries(SkyrimSwitchIOS PRIVATE switch_runtime "-framework UIKit" "-framework Foundation")
  target_compile_options(SkyrimSwitchIOS PRIVATE -fobjc-arc)
  set_target_properties(SkyrimSwitchIOS PROPERTIES
    OBJCXX_STANDARD 17
    OBJCXX_STANDARD_REQUIRED YES
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_SOURCE_DIR}/ios/Info.plist"
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "org.skyrimswitchios.prototype"
    XCODE_ATTRIBUTE_TARGETED_DEVICE_FAMILY "1,2")
else()
  enable_testing()
  add_executable(runtime_tests tests/runtime_tests.cpp)
  target_link_libraries(runtime_tests PRIVATE switch_runtime)
  add_test(NAME runtime_foundation COMMAND runtime_tests)
  add_executable(game_data_tests tests/game_data_tests.cpp)
  target_link_libraries(game_data_tests PRIVATE switch_runtime)
  add_test(NAME game_data_validation COMMAND game_data_tests)
  add_executable(nso_tests tests/nso_tests.cpp)
  target_link_libraries(nso_tests PRIVATE switch_runtime)
  add_test(NAME nso_validation COMMAND nso_tests)
  add_executable(nso_inspect tools/nso_inspect.cpp)
  target_link_libraries(nso_inspect PRIVATE switch_runtime)
  add_executable(game_data_scan tools/game_data_scan.cpp)
  target_link_libraries(game_data_scan PRIVATE switch_runtime)
endif()
