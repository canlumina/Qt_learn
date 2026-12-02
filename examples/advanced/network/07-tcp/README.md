# 07-tcp TCP 通信助手与 JSON 行协议

同时观察本机服务端和客户端，理解 TCP 字节流、消息重组和异步连接状态。

使用 CMake 3.19 或更高版本、C++17 和 Network / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/tcpdemo
```

[完整教程与截图](../../../../docs/advanced/network/07-tcp.md)
