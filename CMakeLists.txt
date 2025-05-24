cmake_minimum_required(VERSION 3.30)

project(AppleISightCameraDriver LANGUAGES CXX
        DESCRIPTION "A simple camera driver for the Apple iSight (2003) Firewire cameras"
        HOMEPAGE_URL "https://github.com/raleighlittles/Apple-iSight-Camera-Driver")

set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(COMPILE_WARNING_AS_ERROR ON)

add_executable(AppleISightCameraDriver main.cpp)

find_library(DC1394_LIB dc1394 REQUIRED)

target_link_libraries(AppleISightCameraDriver PRIVATE ${DC1394_LIB})