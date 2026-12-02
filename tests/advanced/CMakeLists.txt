cmake_minimum_required(VERSION 3.19)
project(advanced_example_checks LANGUAGES CXX)

enable_testing()
set(CMAKE_AUTOMOC ON)

find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets Network Sql Test)

# 每个检查只编译它对应的项目，应用本身从各自目录配置和构建。
function(add_demo_check project_path stem)
    set(demo "${CMAKE_CURRENT_SOURCE_DIR}/../../examples/advanced/${project_path}")
    set(target "${stem}_check")
    add_executable(${target}
        "${target}.cpp"
        "${demo}/${stem}.cpp"
        "${demo}/${stem}.h"
    )
    target_compile_features(${target} PRIVATE cxx_std_17)
    target_include_directories(${target} PRIVATE "${demo}")
    target_link_libraries(${target} PRIVATE
        Qt${QT_VERSION_MAJOR}::Widgets
        Qt${QT_VERSION_MAJOR}::Test
        ${ARGN}
    )
    add_test(NAME ${target} COMMAND ${target})
    set_tests_properties(${target} PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen" TIMEOUT 25)
endfunction()

add_demo_check(io/01-text textfiledemo)
add_demo_check(io/02-log logfiledemo)
add_demo_check(io/03-config configdemo)
add_demo_check(data/04-table sampletabledemo)
add_demo_check(painting/06-curve livecurvedemo)
add_demo_check(network/07-tcp tcpdemo Qt${QT_VERSION_MAJOR}::Network)
add_demo_check(network/08-http httpdemo Qt${QT_VERSION_MAJOR}::Network)
add_demo_check(network/09-udp udpdemo Qt${QT_VERSION_MAJOR}::Network)
add_demo_check(database/10-sqlite sqlitedemo Qt${QT_VERSION_MAJOR}::Sql)
add_demo_check(projects/14-acquisition acquisitiondemo Qt${QT_VERSION_MAJOR}::Network Qt${QT_VERSION_MAJOR}::Sql)
