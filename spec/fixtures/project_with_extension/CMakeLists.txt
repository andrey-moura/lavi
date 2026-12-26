cmake_minimum_required(VERSION 3.10)

project(fixture LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)

set(LAVI_DIR "${CMAKE_CURRENT_LIST_DIR}/../../..")

add_library(fixture MODULE src/fixture.cpp)

set_target_properties(fixture PROPERTIES OUTPUT_NAME "lavi-fixture")

# The headers need the definitions of the Lavi package
target_compile_definitions(fixture PRIVATE
  ANDY_VERSION=""
  ANDY_BUILD_TYPE=""
  ANDY_CPP_VERSION=""
  ANDY_COMPILER=""
  LAVI_VERSION=""
)

# Only the headers which are installed, so the spec fails when they need others
target_include_directories(fixture PRIVATE "${LAVI_DIR}/include")
