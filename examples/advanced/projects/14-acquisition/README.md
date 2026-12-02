# 14-acquisition 综合数据采集上位机

把模拟或 TCP 数据、表格、曲线、批量落库、历史回放与导出组合成可运行项目。

使用 CMake 3.19 或更高版本、C++17 和 Network / Sql / Widgets / QSQLITE 插件。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/acquisitiondemo
```

同目录的 `sample_server.py` 提供本机 TCP 测试数据。

[完整教程与截图](../../../../docs/advanced/projects/14-acquisition.md)
