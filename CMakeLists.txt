cmake_minimum_required(VERSION 3.21)
project(SkyrimSwitchIOS VERSION 0.1.0 LANGUAGES CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_library(switch_runtime STATIC runtime/src/runtime.cpp)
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
endif()
