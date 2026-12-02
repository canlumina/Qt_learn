# 06-curve 有限容量实时曲线

从数据点到像素坐标完成一条实时曲线，理解刷新频率和内存边界。

使用 CMake 3.19 或更高版本、C++17 和 Gui / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/livecurvedemo
```

[完整教程与截图](../../../../docs/advanced/painting/06-curve.md)
