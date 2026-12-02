# 13-video 本地视频播放器

用 QMediaPlayer 播放本地视频，通过 QVideoWidget 显示画面。

使用 CMake 3.19 或更高版本、C++17 和 Multimedia / MultimediaWidgets / Widgets。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/videoplayerdemo
```

[完整教程与截图](../../../../docs/advanced/multimedia/13-video.md)
