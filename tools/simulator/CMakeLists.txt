cmake_minimum_required(VERSION 3.10)
project(sprite_to_led_matrix_sim CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(REPO_DIR ${CMAKE_CURRENT_SOURCE_DIR}/../..)
set(EXAMPLES 01_Basic 02_Shapes 03_Sprite 04_Scaling 05_WireframeCube 06_Fire)

# One executable per example: main.cpp #includes the real .ino file
foreach(EXAMPLE ${EXAMPLES})
  add_executable(${EXAMPLE}_sim main.cpp)
  target_compile_definitions(${EXAMPLE}_sim PRIVATE
    SKETCH_FILE="${REPO_DIR}/examples/${EXAMPLE}/${EXAMPLE}.ino"
    EXAMPLE_NAME="${EXAMPLE}")
  # fake/ first, so <Arduino.h>, <M5Unified.h> and <FastLED.h> resolve to the simulator versions
  target_include_directories(${EXAMPLE}_sim PRIVATE ${CMAKE_CURRENT_SOURCE_DIR}/fake ${REPO_DIR}/src)
  if(MSVC)
    target_compile_options(${EXAMPLE}_sim PRIVATE /W3 /wd4244 /wd4305 /D_CRT_SECURE_NO_WARNINGS)
  else()
    target_compile_options(${EXAMPLE}_sim PRIVATE -Wall -Wno-narrowing)
  endif()
endforeach()
