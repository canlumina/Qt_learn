# 09-udp 本机 UDP 数据报

观察 UDP 的消息边界，并与 TCP 的流式接收进行对照。

使用 CMake 3.19 或更高版本、C++17 和 Network / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/udpdemo
```

[完整教程与截图](../../../../docs/advanced/network/09-udp.md)
