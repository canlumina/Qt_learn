# 12-audio 本地音频播放器

学习媒体状态、播放控制、音量和进度；Qt 5/6 的接口差异集中封装。

使用 CMake 3.19 或更高版本、C++17 和 Multimedia / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/audioplayerdemo
```

[完整教程与截图](../../../../docs/advanced/multimedia/12-audio.md)
