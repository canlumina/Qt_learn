cmake_minimum_required(VERSION 3.19)
project(sqlitedemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Sql)

add_executable(sqlitedemo
    main.cpp
    sqlitedemo.h
    sqlitedemo.cpp
)
target_compile_features(sqlitedemo PRIVATE cxx_std_17)
target_link_libraries(sqlitedemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Sql
)
