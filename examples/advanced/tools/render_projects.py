#!/usr/bin/env python3
"""同步进阶教程，或构建各个独立项目并捕获实际启动界面。"""

import argparse
import hashlib
import json
import os
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile


CATEGORIES = {
    "io": "文件与配置",
    "data": "数据表格",
    "painting": "绘图与曲线",
    "network": "网络通信",
    "database": "SQLite 数据库",
    "multimedia": "多媒体",
    "projects": "综合项目",
}
SOURCE_ROOT = Path("examples/advanced")
DOC_ROOT = Path("docs/advanced")


def digest(path):
    """读取 path 并返回文件的 SHA-256。"""
    return hashlib.sha256(path.read_bytes()).hexdigest()


def project_dir(entry):
    """从项目元数据 entry 返回相对于仓库根目录的项目目录。"""
    return SOURCE_ROOT / entry["category"] / entry["id"]


def source_hashes(root, entries):
    """读取 root 下的项目清单及各项目源码，返回路径到摘要的映射。"""
    paths = [SOURCE_ROOT / "catalog.json"]
    for entry in entries:
        directory = project_dir(entry)
        stem = entry["stem"]
        paths.extend(directory / name for name in ("CMakeLists.txt", "main.cpp", f"{stem}.h", f"{stem}.cpp"))
        if entry["id"] == "14-acquisition":
            paths.append(directory / "sample_server.py")
    return {path.as_posix(): digest(root / path) for path in sorted(paths)}


def capture(root, entries, build_dir, qt_prefix):
    """从各独立程序捕获图像并返回清单。qt_prefix 非空时先编译到 build_dir。"""
    sources = source_hashes(root, entries)
    images_dir = root / DOC_ROOT / "images"
    with tempfile.TemporaryDirectory(prefix="qt-advanced-capture-") as name:
        temporary = Path(name)
        environment = os.environ.copy()
        environment.update({
            "QT_QPA_PLATFORM": "offscreen", "QT_SCALE_FACTOR": "1",
            "QT_AUTO_SCREEN_SCALE_FACTOR": "0", "QT_ENABLE_HIGHDPI_SCALING": "0",
            "XDG_CONFIG_HOME": str(temporary / "config"),
        })
        for entry in entries:
            pid = entry["id"]
            build = build_dir / pid / "build"
            if qt_prefix is not None:
                subprocess.run(["cmake", "-S", str(root / project_dir(entry)), "-B", str(build),
                                f"-DCMAKE_PREFIX_PATH={qt_prefix}"], check=True)
                subprocess.run(["cmake", "--build", str(build), "--parallel", "4"], check=True)
            binary = build / entry["stem"]
            path = temporary / f"{pid}.png"
            environment["LEARN_ADVANCED_DATA_DIR"] = str(temporary / "data" / pid)
            result = subprocess.run([str(binary), "--screenshot", str(path)],
                                    env=environment, cwd=temporary, capture_output=True, text=True, timeout=20)
            if result.returncode:
                raise ValueError(f"{pid} 截图失败：{result.stderr.strip()}")
            print(f"实际运行截图 {pid}", flush=True)
        if sources != source_hashes(root, entries):
            raise ValueError("截图期间源码发生变化，请重新构建")
        images_dir.mkdir(parents=True, exist_ok=True)
        images = {}
        for entry in entries:
            pid = entry["id"]
            name = f"{pid}.png"
            shutil.copyfile(temporary / name, images_dir / name)
            images[pid] = digest(images_dir / name)
    return {"schema": 2, "method": "独立程序默认界面，QWidget::grab，offscreen/Fusion",
            "sources": sources, "images": images}


def check_images(root, entries, manifest):
    """检查 root 中的源码、图片摘要和 PNG 尺寸，返回错误列表。"""
    errors = []
    if manifest.get("schema") != 2 or manifest.get("sources") != source_hashes(root, entries):
        errors.append("进阶源码或清单格式发生变化，请重新构建并使用 --capture 更新截图")
    images = manifest.get("images", {})
    if set(images) != {entry["id"] for entry in entries}:
        errors.append("截图清单未覆盖全部项目")
    for entry in entries:
        pid = entry["id"]
        path = root / DOC_ROOT / "images" / f"{pid}.png"
        if not path.is_file() or digest(path) != images.get(pid):
            errors.append(f"缺图或图片摘要不一致 {pid}")
            continue
        header = path.read_bytes()[:24]
        if len(header) != 24 or header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR":
            errors.append(f"PNG 格式错误 {pid}")
        elif min(struct.unpack(">II", header[16:24])) < 100:
            errors.append(f"PNG 尺寸过小 {pid}")
    return errors


def build_commands(entry):
    """返回从仓库根目录构建和运行 entry 的 Shell 命令。"""
    build = f"build/advanced/{entry['id']}/build"
    return (
        f"cmake -S {project_dir(entry)} -B {build} \\\n"
        '  -DCMAKE_PREFIX_PATH="/path/to/Qt/gcc_64"\n'
        f"cmake --build {build}\n"
        f"./{build}/{entry['stem']}"
    )


def render(root, entries):
    """读取项目源码和元数据，返回文档路径到正文的映射。"""
    files = {}
    overview = [
        "# Qt 进阶项目教程",
        "[学习路线](Qt进阶学习路线.md) · [运行与验证说明](verification.md) · [全部文档](../README.md)",
        "14 个项目都能从各自目录编译。每篇教程收录构建命令、操作步骤、实际启动截图和完整源码。",
    ]
    source_index = [
        "# Qt 进阶示例",
        "每个项目目录包含自己的 `CMakeLists.txt`、`main.cpp` 和一对示例 `.h/.cpp`。"
        "在 Qt Creator 中打开所选项目的 `CMakeLists.txt` 即可配置和运行。",
        "[进阶教程](../../docs/advanced/README.md) · [构建与运行说明](../../docs/advanced/verification.md)",
        "| 专题 | 项目数 |\n| --- | --- |",
    ]
    for category, label in CATEGORIES.items():
        group = [entry for entry in entries if entry["category"] == category]
        source_index.append(f"| [{label}]({category}/README.md) | {len(group)} |")
        overview.extend([f"## {label}", "| 教程 | 项目目录 |\n| --- | --- |"])
        category_rows = [f"# {label}", "[返回进阶源码目录](../README.md)",
                         "| 项目 | 教程 |\n| --- | --- |"]
        for entry in group:
            pid, stem = entry["id"], entry["stem"]
            directory = project_dir(entry)
            title = entry["title"]
            chapter = DOC_ROOT / category / f"{pid}.md"
            overview.append(f"| [{pid} {title}]({category}/{pid}.md) | [源码](../../{directory}/README.md) |")
            category_rows.append(f"| [{pid} {title}]({pid}/README.md) | [教程](../../../{chapter}) |")
            commands = build_commands(entry)
            section = [
                f"# {pid} {title}",
                "[进阶教程索引](../README.md) · [运行与验证说明](../verification.md)",
                f"## 做什么、为什么学\n\n{entry['purpose']}",
                f"使用的 Qt 模块为 {entry['module']}\n\n常用 API 包括 {entry['apis']}",
                f"## 数据流\n\n{entry['flow']}",
                f"## 构建和运行\n\n在仓库根目录运行以下命令，将 Qt 路径替换为本机安装位置。\n\n"
                f"```bash\n{commands}\n```\n\n"
                f"也可在 Qt Creator 中直接打开该项目的 [CMakeLists.txt](../../../{directory}/CMakeLists.txt)。",
                "## 实际启动界面\n\n截图使用 Qt 的 offscreen 平台及 Fusion 风格，展示程序刚启动时的窗口。"
                "操作后的效果可按下面的步骤复现。",
                f"![{title}启动界面](../images/{pid}.png)",
                "## 操作与检查\n\n" + "\n".join(f"{i}. {step}" for i, step in enumerate(entry["steps"], 1)),
                f"## 限制与错误处理\n\n{entry['limits']}",
                "## 继续练习\n\n" + "\n".join(f"- {task}" for task in entry["tasks"]),
                "## 完整源码",
            ]
            names = [("CMakeLists.txt", "cmake"), ("main.cpp", "cpp"), (f"{stem}.h", "cpp"), (f"{stem}.cpp", "cpp")]
            if pid == "14-acquisition":
                names.append(("sample_server.py", "python"))
            for name, language in names:
                code = (root / directory / name).read_text(encoding="utf-8").rstrip()
                section.append(f"### {name}\n\n[打开文件](../../../{directory}/{name})\n\n```{language}\n{code}\n```")
            section.append("## Qt 官方文档\n\n" + "\n".join(
                f"- [{url.rsplit('/', 1)[-1].removesuffix('.html')}]({url})" for url in entry["references"]
            ))
            files[root / chapter] = "\n\n".join(section) + "\n"
            local = (
                f"# {pid} {title}\n\n{entry['purpose']}\n\n"
                f"使用 CMake 3.19 或更高版本、C++17 和 {entry['module']}。复制当前项目目录后，可以直接构建。\n\n"
                "```bash\ncmake -S . -B build -DCMAKE_PREFIX_PATH=\"/path/to/Qt/gcc_64\"\n"
                f"cmake --build build\n./build/{stem}\n```\n\n"
            )
            if pid == "14-acquisition":
                local += "同目录的 `sample_server.py` 提供本机 TCP 测试数据。\n\n"
            files[root / directory / "README.md"] = local + f"[完整教程与截图](../../../../{chapter})\n"
        files[root / SOURCE_ROOT / category / "README.md"] = "\n\n".join(category_rows[:2]) + "\n\n" + "\n".join(category_rows[2:]) + "\n"
    files[root / DOC_ROOT / "README.md"] = "\n\n".join(overview[:3]) + "\n"
    for line in overview[3:]:
        files[root / DOC_ROOT / "README.md"] += ("\n" + line + "\n\n") if line.startswith("## ") else (line + "\n")
    files[root / SOURCE_ROOT / "README.md"] = "\n\n".join(source_index[:3]) + "\n\n" + "\n".join(source_index[3:]) + "\n"
    return files


def main():
    """处理生成、截图与只读检查参数，成功返回 0，失败返回 1。"""
    parser = argparse.ArgumentParser(description=__doc__)
    mode = parser.add_mutually_exclusive_group()
    mode.add_argument("--capture", action="store_true", help="运行各独立程序更新截图和教程")
    mode.add_argument("--check", action="store_true", help="只检查文档、源码和截图同步")
    parser.add_argument("--build-dir", type=Path, default=Path("build/advanced"),
                        help="独立项目构建目录的上级路径，使用 <项目 ID>/build 子目录")
    parser.add_argument("--qt-prefix", type=Path, help="与 --capture 同用，使用指定 Qt 编译全部项目后截图")
    args = parser.parse_args()
    if args.qt_prefix is not None and not args.capture:
        parser.error("--qt-prefix 需要与 --capture 同用")
    root = Path(__file__).resolve().parents[3]
    manifest_path = root / DOC_ROOT / "images/manifest.json"
    try:
        entries = json.loads((root / SOURCE_ROOT / "catalog.json").read_text(encoding="utf-8"))
        if args.capture:
            prefix = args.qt_prefix.expanduser().resolve() if args.qt_prefix else None
            manifest = capture(root, entries, (root / args.build_dir).resolve(), prefix)
        else:
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        errors = check_images(root, entries, manifest)
        if errors:
            raise ValueError("。".join(errors))
        if args.capture:
            manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        for path, content in render(root, entries).items():
            if args.check:
                if not path.is_file() or path.read_text(encoding="utf-8") != content:
                    raise ValueError(f"文档需要同步 {path.relative_to(root)}")
            else:
                path.write_text(content, encoding="utf-8")
    except (OSError, ValueError, KeyError, subprocess.SubprocessError) as error:
        print(f"进阶文档处理失败 {error}")
        return 1
    print(f"{len(entries)} 个进阶项目的教程、源码和运行截图一致。")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
