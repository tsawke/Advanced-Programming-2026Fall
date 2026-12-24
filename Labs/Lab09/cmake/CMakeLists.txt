cmake_minimum_required(VERSION 3.10)
project(Lab09 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

add_executable(candybar main.cpp candybar.cpp candybar.h)
