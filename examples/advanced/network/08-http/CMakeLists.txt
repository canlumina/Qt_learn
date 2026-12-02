cmake_minimum_required(VERSION 3.19)
project(httpdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

add_executable(httpdemo
    main.cpp
    httpdemo.h
    httpdemo.cpp
)
target_compile_features(httpdemo PRIVATE cxx_std_17)
target_link_libraries(httpdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)
