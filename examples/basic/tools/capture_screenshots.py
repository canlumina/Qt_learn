#!/usr/bin/env python3
"""运行全部分类示例，导出实际界面截图和可核查的源码/图片清单。"""

import argparse
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path
import struct
import subprocess
import tempfile


POPUP_CONTROLS = {
    "QToolButton", "QMenuBar", "QMenu", "QAction", "QMessageBox", "QFileDialog",
    "QDialog", "QInputDialog", "QColorDialog", "QFontDialog", "QProgressDialog",
}


def digest(path):
    """计算文件摘要。path 为已有文件路径，返回 SHA-256；不修改文件。"""
    return hashlib.sha256(path.read_bytes()).hexdigest()


def source_hashes(root, entries):
    """记录影响截图的源码摘要。输入工程根目录和目录条目，返回相对路径映射。"""
    paths = {
        "CMakeLists.txt", "examples/basic/CMakeLists.txt", "examples/basic/catalog.json",
        "examples/basic/main.cpp", "examples/basic/exampleswindow.h", "examples/basic/exampleswindow.cpp",
        "examples/basic/tools/screenshotcapture.h", "examples/basic/tools/screenshotcapture.cpp",
        "examples/basic/tools/capture_screenshots.py",
    }
    for entry in entries:
        paths.update("examples/basic/" + entry[key] for key in ("header", "source"))
    return {path: digest(root / path) for path in sorted(paths)}


def png_size(path):
    """读取 PNG 的像素尺寸。path 为图片路径，返回宽高；格式错误时抛出异常。"""
    header = path.read_bytes()[:24]
    if len(header) != 24 or header[:8] != b"\x89PNG\r\n\x1a\n" or header[12:16] != b"IHDR":
        raise ValueError(f"不是有效的 PNG：{path}")
    return struct.unpack(">II", header[16:24])


def check(root, entries, manifest):
    """检查截图覆盖、摘要、尺寸和源码同步。返回错误文字列表；只读，不启动 GUI。"""
    errors = []
    if manifest.get("schema") != 1:
        errors.append("截图清单版本不受支持")
    if manifest.get("sources") != source_hashes(root, entries):
        errors.append("源码已变化，请重新构建 widget_examples 并生成截图")
    captures = manifest.get("captures", [])
    if [item.get("control") for item in captures] != [entry["control"] for entry in entries]:
        errors.append("截图清单与 catalog.json 的控件列表不一致")
    docs = root / "docs/basic"
    expected_files = set()
    for entry, capture in zip(entries, captures):
        expected_kinds = ["page", "popup"] if entry["control"] in POPUP_CONTROLS else ["page"]
        images = capture.get("images", [])
        if [item.get("kind") for item in images] != expected_kinds:
            errors.append(f"{entry['control']} 缺少页面或弹窗截图")
        for item in images:
            suffix = "-popup" if item["kind"] == "popup" else ""
            relative = f"images/{entry['category']}/{entry['stem']}{suffix}.png"
            if item.get("file") != relative:
                errors.append(f"{entry['control']} 图片路径不符合目录约定")
                continue
            expected_files.add(relative)
            path = docs / relative
            if not path.is_file():
                errors.append(f"缺少图片：{relative}")
                continue
            if digest(path) != item.get("sha256"):
                errors.append(f"图片与清单摘要不一致：{relative}")
            size = png_size(path)
            minimum_height = 20 if item["kind"] == "popup" else 100
            if (list(size) != [item.get("width"), item.get("height")]
                    or size[0] < 70 or size[1] < minimum_height):
                errors.append(f"图片尺寸异常：{relative}")
    actual_files = {path.relative_to(docs).as_posix() for path in (docs / "images").rglob("*.png")}
    if actual_files != expected_files:
        errors.append("图片目录存在缺失或未登记的 PNG")
    return errors


def capture(root, entries, binary):
    """逐个运行真实二进制并保存截图。返回清单；使用临时示例文件夹隔离文件选择器。"""
    docs = root / "docs/basic"
    captures = []
    with tempfile.TemporaryDirectory(prefix="qt-example-capture-") as temporary:
        work = Path(temporary)
        samples = work / "samples"
        samples.mkdir()
        (samples / "example.txt").write_text("这是文件选择器的示例文本。\n", encoding="utf-8")
        (samples / "README.md").write_text("# 示例文件\n截图时不读取或修改用户文件。\n", encoding="utf-8")
        environment = os.environ.copy()
        environment.update({
            "QT_QPA_PLATFORM": "offscreen", "QT_SCALE_FACTOR": "1",
            "QT_AUTO_SCREEN_SCALE_FACTOR": "0", "QT_ENABLE_HIGHDPI_SCALING": "0",
            "XDG_CONFIG_HOME": str(work / "config"), "XDG_CACHE_HOME": str(work / "cache"),
        })
        before = source_hashes(root, entries)
        for index, entry in enumerate(entries, 1):
            path = docs / "images" / entry["category"] / f"{entry['stem']}.png"
            result = subprocess.run(
                [str(binary), "--example", entry["control"], "--screenshot", str(path)],
                cwd=samples, env=environment, text=True, capture_output=True, timeout=20,
            )
            if result.returncode:
                raise RuntimeError(f"{entry['control']} 截图失败：\n{result.stderr[-4000:]}")
            item = json.loads(result.stdout.strip())
            if item["control"] != entry["control"]:
                raise ValueError("截图程序返回了错误的控件名称")
            for image in item["images"]:
                image_path = path.parent / image["file"]
                image["file"] = image_path.relative_to(docs).as_posix()
                image["sha256"] = digest(image_path)
            captures.append(item)
            print(f"[{index:02d}/{len(entries)}] {entry['control']}：{len(item['images'])} 张", flush=True)
        if before != source_hashes(root, entries):
            raise RuntimeError("截图期间源码发生变化，请重新构建后再生成")
    return {"schema": 1, "captured_at_utc": datetime.now(timezone.utc).isoformat(),
            "method": "运行 widget_examples，使用 QWidget::grab() 捕获页面及实际弹窗",
            "sources": before, "captures": captures}


def main():
    """解析生成或检查参数。返回 0 成功，1 失败；生成需要已构建的 Qt 示例程序。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--binary", default="build/qt5/examples/basic/widget_examples", help="已构建的示例程序")
    parser.add_argument("--check", action="store_true", help="只核查覆盖、图片摘要及源码同步")
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[3]
    entries = json.loads((root / "examples/basic/catalog.json").read_text(encoding="utf-8"))
    manifest_path = root / "docs/basic/images/manifest.json"
    try:
        if args.check:
            manifest = json.loads(manifest_path.read_text(encoding="utf-8"))
        else:
            binary = Path(args.binary)
            binary = (root / binary).resolve() if not binary.is_absolute() else binary
            if not binary.is_file():
                raise ValueError(f"找不到示例程序，请先构建：{binary}")
            manifest = capture(root, entries, binary)
        errors = check(root, entries, manifest)
        if errors:
            print("\n".join(errors))
            return 1
        if not args.check:
            manifest_path.write_text(json.dumps(manifest, ensure_ascii=False, indent=2) + "\n", encoding="utf-8")
        total = sum(len(item["images"]) for item in manifest["captures"])
        print(f"{len(entries)} 个示例、{total} 张实际运行截图检查通过。")
        return 0
    except (OSError, ValueError, KeyError, RuntimeError, subprocess.TimeoutExpired) as error:
        print(f"截图检查失败：{error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
