# 03-config INI 配置与 JSON 导入导出

持久化设备参数，并在导入配置前统一校验，避免部分字段生效后才发现错误。

使用 CMake 3.19 或更高版本、C++17 和 Core / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/configdemo
```

[完整教程与截图](../../../../docs/advanced/io/03-config.md)
