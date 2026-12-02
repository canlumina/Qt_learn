cmake_minimum_required(VERSION 3.19)
project(historydemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(historydemo
    main.cpp
    historydemo.h
    historydemo.cpp
)
target_compile_features(historydemo PRIVATE cxx_std_17)
target_link_libraries(historydemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)
