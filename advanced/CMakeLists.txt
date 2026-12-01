option(LEARN_ADVANCED_NETWORK "Build advanced network projects" ON)
option(LEARN_ADVANCED_DATABASE "Build advanced SQLite projects" ON)
option(LEARN_ADVANCED_MULTIMEDIA "Build advanced media projects" ON)
option(LEARN_ADVANCED_TESTS "Build advanced regression checks" ON)

set(advanced_sources
    advancedwindow.h advancedwindow.cpp
    common/demohelpers.h common/demohelpers.cpp
    ../demos/io/textfiledemo.h ../demos/io/textfiledemo.cpp
    ../demos/io/logfiledemo.h ../demos/io/logfiledemo.cpp
    ../demos/io/configdemo.h ../demos/io/configdemo.cpp
    ../demos/data/sampletabledemo.h ../demos/data/sampletabledemo.cpp
    ../demos/painting/canvasdemo.h ../demos/painting/canvasdemo.cpp
    ../demos/painting/livecurvedemo.h ../demos/painting/livecurvedemo.cpp
)
set(advanced_modules Qt${QT_VERSION_MAJOR}::Widgets)
set(advanced_definitions)
foreach(component Network Sql Multimedia)
    if(component STREQUAL "Network")
        set(requested ${LEARN_ADVANCED_NETWORK})
    elseif(component STREQUAL "Sql")
        set(requested ${LEARN_ADVANCED_DATABASE})
    else()
        set(requested ${LEARN_ADVANCED_MULTIMEDIA})
    endif()
    if(requested)
        find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS ${component})
        if(component STREQUAL "Multimedia")
            find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS MultimediaWidgets)
        endif()
    endif()
endforeach()
if(LEARN_ADVANCED_NETWORK AND TARGET Qt${QT_VERSION_MAJOR}::Network)
    set(advanced_network ON)
    list(APPEND advanced_modules Qt${QT_VERSION_MAJOR}::Network)
    list(APPEND advanced_definitions ADVANCED_NETWORK)
    list(APPEND advanced_sources common/lineprotocol.h common/lineprotocol.cpp
        ../demos/network/tcpdemo.h ../demos/network/tcpdemo.cpp
        ../demos/network/httpdemo.h ../demos/network/httpdemo.cpp
        ../demos/network/udpdemo.h ../demos/network/udpdemo.cpp)
endif()
if(LEARN_ADVANCED_DATABASE AND TARGET Qt${QT_VERSION_MAJOR}::Sql)
    set(advanced_database ON)
    list(APPEND advanced_modules Qt${QT_VERSION_MAJOR}::Sql)
    list(APPEND advanced_definitions ADVANCED_DATABASE)
    list(APPEND advanced_sources common/samplestore.h common/samplestore.cpp
        ../demos/database/sqlitedemo.h ../demos/database/sqlitedemo.cpp
        ../demos/database/historydemo.h ../demos/database/historydemo.cpp)
endif()
if(LEARN_ADVANCED_MULTIMEDIA AND TARGET Qt${QT_VERSION_MAJOR}::Multimedia AND TARGET Qt${QT_VERSION_MAJOR}::MultimediaWidgets)
    set(advanced_multimedia ON)
    list(APPEND advanced_modules Qt${QT_VERSION_MAJOR}::Multimedia Qt${QT_VERSION_MAJOR}::MultimediaWidgets)
    list(APPEND advanced_definitions ADVANCED_MULTIMEDIA)
    list(APPEND advanced_sources ../demos/multimedia/audioplayerdemo.h ../demos/multimedia/audioplayerdemo.cpp
        ../demos/multimedia/videoplayerdemo.h ../demos/multimedia/videoplayerdemo.cpp)
endif()
if(advanced_network AND advanced_database)
    list(APPEND advanced_definitions ADVANCED_PROJECTS)
    list(APPEND advanced_sources ../demos/projects/acquisitiondemo.h ../demos/projects/acquisitiondemo.cpp)
endif()

add_library(advanced_pages STATIC ${advanced_sources})
target_include_directories(advanced_pages PUBLIC ${CMAKE_CURRENT_SOURCE_DIR} ${PROJECT_SOURCE_DIR})
target_compile_definitions(advanced_pages PUBLIC ${advanced_definitions})
target_link_libraries(advanced_pages PUBLIC ${advanced_modules})
add_executable(advanced_examples main.cpp)
target_link_libraries(advanced_examples PRIVATE advanced_pages)

if(LEARN_ADVANCED_TESTS)
    find_package(Qt${QT_VERSION_MAJOR} QUIET COMPONENTS Test)
    if(TARGET Qt${QT_VERSION_MAJOR}::Test)
        add_executable(advanced_checks tests/advancedchecks.cpp)
        target_link_libraries(advanced_checks PRIVATE advanced_pages Qt${QT_VERSION_MAJOR}::Test)
    endif()
endif()
message(STATUS "Advanced demos: Network=${advanced_network}; Sql=${advanced_database}; Multimedia=${advanced_multimedia}")
