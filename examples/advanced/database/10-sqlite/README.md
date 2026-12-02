# 10-sqlite SQLite 记录增删改查

使用 Qt Sql 操作 SQLite 3，理解参数绑定、主键及连接生命周期。

使用 CMake 3.19 或更高版本、C++17 和 Sql / Widgets / QSQLITE 插件。复制当前项目目录后，可以直接构建。

```bash
cmake -S . -B build -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"
cmake --build build
./build/sqlitedemo
```

[完整教程与截图](../../../../docs/advanced/database/10-sqlite.md)
