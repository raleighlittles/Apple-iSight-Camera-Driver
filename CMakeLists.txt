cmake_minimum_required(VERSION 3.30)

project(AppleISightCameraDriver LANGUAGES CXX
        DESCRIPTION "A simple camera driver for the Apple iSight (2003) Firewire cameras"
        HOMEPAGE_URL "https://github.com/raleighlittles/Apple-iSight-Camera-Driver")

set(CMAKE_BUILD_TYPE Debug)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)
set(COMPILE_WARNING_AS_ERROR ON)
# set(CMAKE_CXX_CLANG_TIDY "clang-tidy")

add_executable(AppleISightCameraDriver main.cpp)

find_package(PkgConfig REQUIRED)
pkg_check_modules(DC1394 REQUIRED libdc1394-2)

find_library(DC1394_LIB dc1394 REQUIRED)

find_package(OpenCV REQUIRED)

target_include_directories(AppleISightCameraDriver PRIVATE ${DC1394_INCLUDE_DIRS} ${OpenCV_INCLUDE_DIRS})
target_link_libraries(AppleISightCameraDriver PRIVATE ${DC1394_LIB} ${OpenCV_LIBS})