cmake_minimum_required(VERSION 3.19)
project(audioplayerdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Multimedia)

add_executable(audioplayerdemo
    main.cpp
    audioplayerdemo.h
    audioplayerdemo.cpp
)
target_compile_features(audioplayerdemo PRIVATE cxx_std_17)
target_link_libraries(audioplayerdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Multimedia
)
