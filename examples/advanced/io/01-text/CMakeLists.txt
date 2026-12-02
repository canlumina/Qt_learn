cmake_minimum_required(VERSION 3.19)
project(textfiledemo LANGUAGES CXX)

# TextFileDemo 声明了 Q_OBJECT。AUTOMOC 让 CMake 自动调用 Qt 的 moc，
# 生成信号、槽及 tr() 所需的元对象代码。
set(CMAKE_AUTOMOC ON)

# 先确定可用的 Qt 主版本，再加载该版本的 Widgets 构建目标。
# 需要指定某套 Qt 时，在配置阶段通过 CMAKE_PREFIX_PATH 传入安装路径。
find_package(QT NAMES Qt6 Qt5 REQUIRED COMPONENTS Widgets)
find_package(Qt${QT_VERSION_MAJOR} REQUIRED COMPONENTS Widgets)

# 当前项目包含程序入口和编辑器的全部源码，可从此目录单独配置和构建。
add_executable(textfiledemo
    main.cpp
    textfiledemo.h
    textfiledemo.cpp
)
target_compile_features(textfiledemo PRIVATE cxx_std_17)
# Widgets 目标会传递所需的 QtGui、QtCore 依赖，供界面和文件读写代码使用。
target_link_libraries(textfiledemo PRIVATE
    Qt${QT_VERSION_MAJOR}::Widgets
)
