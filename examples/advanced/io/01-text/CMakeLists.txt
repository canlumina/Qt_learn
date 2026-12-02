cmake_minimum_required(VERSION 3.19)
project(textfiledemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(textfiledemo
    main.cpp
    textfiledemo.h
    textfiledemo.cpp
)
target_compile_features(textfiledemo PRIVATE cxx_std_17)
target_link_libraries(textfiledemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
