cmake_minimum_required(VERSION 3.19)
project(videoplayerdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Multimedia MultimediaWidgets)

add_executable(videoplayerdemo
    main.cpp
    videoplayerdemo.h
    videoplayerdemo.cpp
)
target_compile_features(videoplayerdemo PRIVATE cxx_std_17)
target_link_libraries(videoplayerdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Multimedia
    Qt${QT_VERSION_MAJOR}::MultimediaWidgets
)
