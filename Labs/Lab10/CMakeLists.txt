cmake_minimum_required(VERSION 3.10)
project(Lab10 LANGUAGES CXX)

add_library(arithmetic_static STATIC liba/add.cpp liba/sub.cpp)
add_library(arithmetic_shared SHARED libs/mul.cpp libs/div.cpp)
target_include_directories(arithmetic_static PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)
target_include_directories(arithmetic_shared PUBLIC ${CMAKE_CURRENT_SOURCE_DIR}/include)

add_executable(lab10 main.cpp)
target_link_libraries(lab10 PRIVATE arithmetic_static arithmetic_shared)
