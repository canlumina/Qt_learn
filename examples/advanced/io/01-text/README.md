# 01-text UTF-8 文本编辑器

在已有纯文本控件上补齐真实文件操作，理解编辑状态与磁盘内容的区别。

使用 CMake 3.19 或更高版本、C++17 和 Core / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/textfiledemo
```

[完整教程与截图](../../../../docs/advanced/io/01-text.md)
