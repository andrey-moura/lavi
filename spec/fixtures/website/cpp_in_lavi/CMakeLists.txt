cmake_minimum_required(VERSION 3.18)
project(circle CXX)

set(CMAKE_CXX_STANDARD 20)

find_package(Lavi REQUIRED)

# Generates the bindings of the class, loaded with `import :circle`
lavi_library(circle bindings/circle.hpp)
