#!/usr/bin/env python3
"""生成 14 份进阶项目教程、源码和分类说明，可运行真实 Qt 页面生成截图。"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile


CATEGORIES = {"io": "文件与配置", "data": "数据表格", "painting": "绘图与曲线",
              "network": "网络通信", "database": "SQLite 数据库", "multimedia": "多媒体", "projects": "综合项目"}


def digest(path):
    """返回 path 文件的 SHA-256；输入须为已有文件；只读，不修改内容。"""
    return hashlib.sha256(path.read_bytes()).hexdigest()


def source_files(root, entries):
    """返回影响示例运行的相对源码路径列表；输入根目录和项目清单；排除生成文档。"""
    paths = {"CMakeLists.txt", "advanced/CMakeLists.txt", "advanced/main.cpp",
             "advanced/advancedwindow.h", "advanced/advancedwindow.cpp", "advanced/catalog.json"}
    paths.update(path.relative_to(root).as_posix() for path in (root / "advanced/common").glob("*.[ch]*"))
    for entry in entries:
        paths.update(f"demos/{entry['category']}/{entry['stem']}.{suffix}" for suffix in ("h", "cpp"))
    return sorted(paths)


def capture(root, entries, binary):
    """用已构建 binary 逐页捕获实际界面；返回环境与摘要清单；临时目录隔离配置和数据。"""
    sources = {path: digest(root / path) for path in source_files(root, entries)}
    with tempfile.TemporaryDirectory(prefix="qt-advanced-capture-") as temporary:
        environment = os.environ.copy()
        environment.update({"QT_QPA_PLATFORM": "offscreen", "QT_SCALE_FACTOR": "1",
                            "QT_AUTO_SCREEN_SCALE_FACTOR": "0", "QT_ENABLE_HIGHDPI_SCALING": "0",
                            "LEARN_ADVANCED_DATA_DIR": str(Path(temporary) / "data"),
                            "XDG_CONFIG_HOME": str(Path(temporary) / "config")})
        available = subprocess.run([str(binary), "--list"], env=environment, cwd=temporary,
                                   check=True, capture_output=True, text=True, timeout=20).stdout.splitlines()
        missing = [entry["id"] for entry in entries if entry["id"] not in available]
        if missing:
            raise ValueError("正式教程截图需要全部可选模块：" + "、".join(missing))
        for entry in entries:
            path = root / "docs/advanced/images" / f"{entry['id']}.png"
            path.parent.mkdir(parents=True, exist_ok=True)
            subprocess.run([str(binary), "--project", entry["id"], "--screenshot", str(path)],
                           env=environment, cwd=temporary, check=True, capture_output=True, timeout=20)
            print("实际运行截图：" + entry["id"], flush=True)
    if sources != {path: digest(root / path) for path in source_files(root, entries)}:
        raise ValueError("截图期间源码发生变化，请重新构建后再生成")
    return {"schema": 1, "method": "真实 advanced_examples 默认页面，QWidget::grab，offscreen/Fusion/Noto Sans CJK SC",
            "sources": sources, "images": {entry["id"]: digest(root / "docs/advanced/images" / f"{entry['id']}.png") for entry in entries}}


def check_images(root, entries, manifest):
    """校验源码、图片摘要及有效 PNG 尺寸；返回错误列表；不运行程序，不改文件。"""
    errors = []
    if manifest.get("schema") != 1:
        errors.append("截图清单版本错误")
    sources = {path: digest(root / path) for path in source_files(root, entries)}
    if sources != manifest.get("sources"):
        errors.append("进阶源码变化，请重新构建并使用 --capture 更新实际截图")
    if set(manifest.get("images", {})) != {entry["id"] for entry in entries}:
        errors.append("截图未覆盖全部 14 个项目")
    for entry in entries:
        path = root / "docs/advanced/images" / f"{entry['id']}.png"
        if not path.is_file() or digest(path) != manifest.get("images", {}).get(entry["id"]):
            errors.append("缺图或图片摘要不一致：" + entry["id"])
            continue
        header = path.read_bytes()[:24]
        if len(header) != 24 or header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR":
            errors.append("PNG 格式错误：" + entry["id"])
        elif min(struct.unpack(">II", header[16:24])) < 100:
            errors.append("PNG 尺寸过小：" + entry["id"])
    return errors


def render(root, entries):
    """从元数据及实际源码生成教程映射；输入工程和清单，返回路径到正文；无磁盘写入。"""
    files = {}
    overview = ["# Qt 进阶项目教程\n", "[返回学习路线](../Qt进阶学习路线.md) · [运行与验证说明](verification.md)\n",
                "14 个参考项目均有一对 `.h/.cpp`、实际启动界面截图、用途说明、步骤、边界及练习题。"
                "参考代码存在不等于你已经独立学完；个人复写进度仍记录在学习路线中。\n",
                "```bash\ncmake --preset qt5-desktop\ncmake --build build/qt5 --target advanced_examples advanced_checks --parallel 4\n"
                "./build/qt5/advanced/advanced_examples\nQT_QPA_PLATFORM=offscreen ./build/qt5/advanced/advanced_checks\n```\n",
                "在 Qt 6 中替换为对应构建目录。网络、数据库、多媒体模块按可用性选择构建；"
                "缺少模块时相应项目不出现在程序中，基础项目继续可用。详见 [构建开关](verification.md)。\n",
                "| 项目 | 分类 | 源码 |\n| --- | --- | --- |\n"]
    for entry in entries:
        relative = f"demos/{entry['category']}/{entry['stem']}"
        overview.append(f"| [{entry['id']} {entry['title']}]({entry['id']}.md) | {CATEGORIES[entry['category']]} | "
                        f"[h](../../{relative}.h) / [cpp](../../{relative}.cpp) |\n")
        section = [f"# {entry['id']}：{entry['title']}\n", "[返回项目索引](README.md) · [共享辅助代码](common.md) · [验证范围](verification.md)\n",
                   f"## 做什么、为什么学\n\n{entry['purpose']}\n",
                   f"**Qt 模块**：{entry['module']}\n\n**常用 API**：{entry['apis']}\n",
                   f"## 数据流\n\n{entry['flow']}\n",
                   f"## 运行方法\n\n```bash\n./build/qt5/advanced/advanced_examples --project {entry['id']}\n```\n",
                   "先按索引说明构建；Qt 6 请替换二进制目录。\n",
                   "## 实际启动界面\n\n截图来自 Qt 5.15.2 / offscreen / Fusion，捕获实际默认页面；"
                   "没有自动播放媒体或启动采样。按钮交互按下方步骤操作，默认界面不表示业务数据已产生。\n",
                   f"![{entry['title']} 默认界面](images/{entry['id']}.png)\n", "## 操作与检查\n"]
        section.extend(f"{index}. {step}\n" for index, step in enumerate(entry["steps"], 1))
        section.append(f"\n## 限制与错误处理\n\n{entry['limits']}\n")
        section.append("所有 QWidget 操作在 GUI 线程。QObject 子对象由父对象释放；网络和媒体页额外在析构前断开回调、停止任务。"
                       "项目不会自动读取私人文件或访问外部服务。数据库、配置与日志路径详见 [运行说明](verification.md)。\n")
        section.append("## 继续练习\n")
        section.extend(f"- {task}\n" for task in entry["tasks"])
        section.append("\n## 完整源码\n")
        for suffix in ("h", "cpp"):
            path = root / f"{relative}.{suffix}"
            section.append(f"### {path.name}\n\n[打开源码](../../{relative}.{suffix})\n\n```cpp\n{path.read_text(encoding='utf-8').rstrip()}\n```\n")
        if entry["shared"]:
            section.append("## 本项目复用的代码\n")
            for shared in entry["shared"]:
                target = shared if shared.startswith("demos/") else "advanced/" + shared
                section.append(f"- [{shared}](../../{target})\n")
        section.append("\n## 官方阅读入口\n")
        section.extend(f"- [Qt 官方文档 {index}]({url})\n" for index, url in enumerate(entry["references"], 1))
        files[root / "docs/advanced" / f"{entry['id']}.md"] = "\n".join(section)
    overview.append("\n[共享辅助代码完整说明](common.md) · [运行、数据目录和验证边界](verification.md)\n")
    files[root / "docs/advanced/README.md"] = "\n".join(overview)
    for category, title in CATEGORIES.items():
        group = [entry for entry in entries if entry["category"] == category]
        text = [f"# {title}进阶参考项目\n", "[进阶教程索引](../../docs/advanced/README.md) · [学习路线](../../docs/Qt进阶学习路线.md)\n",
                "独立程序 `advanced_examples` 加载本目录，原 `learn` 仍用于基本控件练习。每项目一对 `.h/.cpp`，"
                "共享协议、存储和导出代码位于 `advanced/common/`。\n",
                "| 项目 | 头文件 | 实现 |\n| --- | --- | --- |\n"]
        text.extend(f"| [{entry['title']}](../../docs/advanced/{entry['id']}.md) | [{entry['stem']}.h]({entry['stem']}.h) | "
                    f"[{entry['stem']}.cpp]({entry['stem']}.cpp) |\n" for entry in group)
        files[root / "demos" / category / "README.md"] = "\n".join(text)
    common = ["# 进阶项目共享辅助代码\n", "[返回项目索引](README.md)\n",
              "这些辅助类单独拆出是为了让项目使用同一套规则：UTF-8 文件与 CSV、JSON 行重组、SQLite 连接和事务。"
              "不要求初学时一次掌握全部代码；先阅读当前项目使用的部分。\n",
              "- `demohelpers`：应用数据目录、大小限制、UTF-8 校验、QSaveFile 和 CSV 引用。\n"
              "- `lineprotocol`：处理 TCP 分段和多帧，单帧上限 64 KiB；网络接收每次最多读取 64 KiB。\n"
              "- `samplestore`：唯一命名连接、绑定输入、批量事务、分页和错误处理；所有操作在创建线程执行。\n"]
    for path in sorted((root / "advanced/common").glob("*")):
        if path.suffix not in (".h", ".cpp"):
            continue
        common.append(f"## {path.name}\n\n```cpp\n{path.read_text(encoding='utf-8').rstrip()}\n```\n")
    files[root / "docs/advanced/common.md"] = "\n".join(common)
    files[root / "advanced/README.md"] = ("# Qt 进阶项目浏览器\n\n"
        "[14 个项目的说明、实际截图与完整源码](../docs/advanced/README.md) · "
        "[运行与验证说明](../docs/advanced/verification.md)\n\n"
        "项目页面位于 `demos/io`、`data`、`painting`、`network`、`database`、`multimedia` 和 `projects`。\n\n"
        "```bash\ncmake --build build/qt5 --target advanced_examples advanced_checks --parallel 4\n"
        "./build/qt5/advanced/advanced_examples\nQT_QPA_PLATFORM=offscreen ./build/qt5/advanced/advanced_checks\n```\n\n"
        "修改代码后，重新构建并同步教程与截图：\n\n"
        "```bash\npython3 advanced/tools/render_projects.py --capture --binary build/qt5/advanced/advanced_examples\n"
        "python3 advanced/tools/render_projects.py --check\n```\n\n"
        "`catalog.json` 保存教程元数据；`tools/sample_server.py` 为综合项目提供本机 TCP 数据。\n")
    return files


def main():
    """解析生成、捕获、校验参数；返回 0 成功、1 失败；只在非检查模式写生成文档。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--capture", action="store_true", help="运行真实程序更新全部截图")
    parser.add_argument("--binary", default="build/qt5/advanced/advanced_examples")
    parser.add_argument("--check", action="store_true", help="只检查文档、源码和截图同步")
    args = parser.parse_args()
    if args.capture and args.check:
        parser.error("--capture 与 --check 不能同时使用")
    root = Path(__file__).resolve().parents[2]
    try:
        entries = json.loads((root / "advanced/catalog.json").read_text(encoding="utf-8"))
        path = root / "docs/advanced/images/manifest.json"
        if args.capture:
            binary = Path(args.binary)
            if not binary.is_absolute(): binary = root / binary
            manifest = capture(root, entries, binary.resolve())
        else:
            manifest = json.loads(path.read_text(encoding="utf-8"))
        errors = check_images(root, entries, manifest)
        if errors:
            raise ValueError("；".join(errors))
        if args.capture:
            path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        stale = []
        for file, content in render(root, entries).items():
            if args.check:
                if not file.exists() or file.read_text(encoding="utf-8") != content:
                    stale.append(file.relative_to(root).as_posix())
            else:
                file.parent.mkdir(parents=True, exist_ok=True)
                file.write_text(content, encoding="utf-8")
        if stale:
            raise ValueError("文档需要同步：" + "、".join(stale))
        print("14 个项目文档、分类说明、源码和实际截图一致。")
        return 0
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print(f"进阶文档处理失败：{error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
