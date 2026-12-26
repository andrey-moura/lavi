cmake_minimum_required(VERSION 3.18)
project(store CXX)

set(CMAKE_CXX_STANDARD 20)

find_package(Lavi REQUIRED)

lavi_library(store bindings/product.hpp bindings/cart.hpp)
