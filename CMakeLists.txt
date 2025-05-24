cmake_minimum_required(VERSION 3.30)
project(AppleISightCameraDriver)

set(CMAKE_CXX_STANDARD 11)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

add_executable(AppleISightCameraDriver main.cpp)

find_library(DC1394_LIB dc1394 REQUIRED)

target_link_libraries(AppleISightCameraDriver PRIVATE ${DC1394_LIB})