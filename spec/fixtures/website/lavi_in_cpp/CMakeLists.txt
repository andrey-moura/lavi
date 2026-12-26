cmake_minimum_required(VERSION 3.22)
project(shop CXX)

find_package(Lavi REQUIRED)

add_executable(shop main.cpp)
target_link_libraries(shop PRIVATE Lavi::lavi-lang)
target_include_directories(shop PRIVATE ${Lavi_INCLUDE_DIRS})
target_compile_features(shop PRIVATE cxx_std_20)
