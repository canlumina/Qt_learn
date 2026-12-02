cmake_minimum_required(VERSION 3.19)
project(acquisitiondemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network Sql)

add_executable(acquisitiondemo
    main.cpp
    acquisitiondemo.h
    acquisitiondemo.cpp
)
target_compile_features(acquisitiondemo PRIVATE cxx_std_17)
target_link_libraries(acquisitiondemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
    Qt${QT_VERSION_MAJOR}::Sql
)
