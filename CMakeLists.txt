cmake_minimum_required(VERSION 3.24)
project(fyp_prototype VERSION 0.1.0 LANGUAGES C CXX)

if(NOT WIN32)
  message(FATAL_ERROR "FYP Prototype is a Windows application")
endif()

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_RUNTIME_OUTPUT_DIRECTORY "${CMAKE_BINARY_DIR}/bin")
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()

option(FYP_PROTOTYPE_BUILD_TESTS "Build unit and integration tests" ON)

include(cmake/Dependencies.cmake)
include(cmake/Assets.cmake)

# Common Windows / warning settings for our own targets.
add_library(fyp_prototype_options INTERFACE)
target_compile_definitions(fyp_prototype_options INTERFACE
  UNICODE _UNICODE WIN32_LEAN_AND_MEAN NOMINMAX _WIN32_WINNT=0x0A00 WINVER=0x0A00)
if(MSVC)
  target_compile_options(fyp_prototype_options INTERFACE /W4 /permissive- /utf-8)
  target_compile_definitions(fyp_prototype_options INTERFACE _CRT_SECURE_NO_WARNINGS)
else()
  target_compile_options(fyp_prototype_options INTERFACE -Wall -Wextra -Wno-missing-field-initializers)
  # Self-contained executables: no libstdc++/libgcc/winpthread DLLs to ship.
  target_link_options(fyp_prototype_options INTERFACE -static $<$<CONFIG:Release>:-s>)
endif()

# Everything except the window/dashboard: testable without a UI.
add_library(fyp_prototype_core STATIC
  src/core/log.cpp
  src/vision/image_ops.cpp
  src/vision/ort_model.cpp
  src/vision/palm_detector.cpp
  src/vision/hand_landmarker.cpp
  src/vision/hand_tracker.cpp
  src/ai/features.cpp
  src/ai/gesture_classifier.cpp
  src/ai/ai_smoother.cpp
  src/ai/smoother.cpp
  src/control/cursor_mapper.cpp
  src/control/gesture_engine.cpp
  src/control/mouse_injector.cpp
  src/capture/image_source.cpp
  src/capture/mf_camera.cpp
  src/pipeline/settings.cpp
  src/pipeline/pipeline.cpp
  src/recorder/recorder.cpp)
target_include_directories(fyp_prototype_core PUBLIC src)
target_link_libraries(fyp_prototype_core
  PUBLIC fyp_prototype_options onnxruntime_headers
  PRIVATE stb mfplat mfreadwrite mf mfuuid ole32 oleaut32 shlwapi shell32 uuid)

add_executable(fyp_prototype WIN32
  src/app/main.cpp
  src/ui/d3d_window.cpp
  src/ui/dashboard.cpp
  src/app/fyp_prototype.rc)
target_link_libraries(fyp_prototype PRIVATE fyp_prototype_core imgui implot)
if(MSVC)
  target_link_options(fyp_prototype PRIVATE /MANIFEST:NO)  # the .rc embeds our manifest
else()
  target_link_options(fyp_prototype PRIVATE -municode)     # entry point is wWinMain
endif()

# Ship ONNX Runtime and the models next to the executables. Runs on every
# build (cheap) so retrained models are always picked up.
add_custom_target(fyp_prototype_assets ALL
  COMMAND ${CMAKE_COMMAND} -E make_directory "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/models"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different "${ORT_DLL}" "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}"
  COMMAND ${CMAKE_COMMAND} -E copy_if_different ${FYP_PROTOTYPE_MODEL_FILES} "${CMAKE_RUNTIME_OUTPUT_DIRECTORY}/models"
  VERBATIM)
add_dependencies(fyp_prototype fyp_prototype_assets)

if(FYP_PROTOTYPE_BUILD_TESTS)
  enable_testing()
  add_executable(fyp_prototype_tests
    tests/test_main.cpp
    tests/test_core.cpp
    tests/test_image_ops.cpp
    tests/test_vision.cpp
    tests/test_features.cpp
    tests/test_smoother.cpp
    tests/test_control.cpp
    tests/test_settings.cpp)
  target_link_libraries(fyp_prototype_tests PRIVATE fyp_prototype_core doctest stb)
  target_compile_definitions(fyp_prototype_tests PRIVATE
    FYP_PROTOTYPE_TEST_IMAGE_DIR="${FYP_PROTOTYPE_TEST_IMAGE_DIR}"
    FYP_PROTOTYPE_TEST_DATA_DIR="${CMAKE_SOURCE_DIR}/tests/data")
  add_dependencies(fyp_prototype_tests fyp_prototype_assets)
  add_test(NAME fyp_prototype_tests COMMAND fyp_prototype_tests WORKING_DIRECTORY "$<TARGET_FILE_DIR:fyp_prototype_tests>")
endif()
