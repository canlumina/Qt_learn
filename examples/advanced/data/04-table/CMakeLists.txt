cmake_minimum_required(VERSION 3.19)
project(sampletabledemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

add_executable(sampletabledemo
    main.cpp
    sampletabledemo.h
    sampletabledemo.cpp
)
target_compile_features(sampletabledemo PRIVATE cxx_std_17)
target_link_libraries(sampletabledemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
