cmake_minimum_required(VERSION 3.16)
project(clicker-linux LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTOUIC ON)
set(CMAKE_AUTORCC ON)

if(NOT CMAKE_BUILD_TYPE)
    set(CMAKE_BUILD_TYPE Release)
endif()

find_package(Threads REQUIRED)

find_package(Qt6 COMPONENTS Widgets QUIET)
if(NOT Qt6_FOUND)
    find_package(Qt5 5.12 COMPONENTS Widgets REQUIRED)
endif()

set(SRC
    src/main.cpp
    src/mainwindow.cpp
    src/clicker.cpp
    src/inputreader.cpp
    src/uinputdevice.cpp
)

set(HDR
    src/mainwindow.h
    src/clicker.h
    src/inputreader.h
    src/uinputdevice.h
)

add_executable(clicker-linux ${SRC} ${HDR})

if(Qt6_FOUND)
    target_link_libraries(clicker-linux PRIVATE Qt6::Widgets)
else()
    target_link_libraries(clicker-linux PRIVATE Qt5::Widgets)
endif()

target_link_libraries(clicker-linux PRIVATE Threads::Threads)

target_compile_options(clicker-linux PRIVATE -Wall -Wextra -Wpedantic)
