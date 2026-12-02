# 02-log 追加日志记录器

区分日志文件和显示窗口，练习追加写入、定时任务、错误处理及显示容量控制。

使用 CMake 3.19 或更高版本、C++17 和 Core / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/logfiledemo
```

[完整教程与截图](../../../../docs/advanced/io/02-log.md)
