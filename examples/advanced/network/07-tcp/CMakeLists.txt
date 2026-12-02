cmake_minimum_required(VERSION 3.19)
project(tcpdemo LANGUAGES CXX)

set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network)

add_executable(tcpdemo
    main.cpp
    tcpdemo.h
    tcpdemo.cpp
)
target_compile_features(tcpdemo PRIVATE cxx_std_17)
target_link_libraries(tcpdemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
    Qt${QT_VERSION_MAJOR}::Network
)
