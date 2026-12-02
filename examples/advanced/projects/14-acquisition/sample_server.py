#!/usr/bin/env python3
"""本机采样数据源：给综合采集项目发送每行一个 JSON 对象，支持主动拆分发送。"""

import argparse
import json
import math
import socket
import time


def main():
    """解析监听地址、端口和采样参数；返回 0 成功、1 运行错误；一次连接后退出并释放 socket。"""
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--host", default="127.0.0.1", help="监听地址，默认仅本机")
    parser.add_argument("--port", type=int, default=0, help="0 自动分配，启动后打印实际端口")
    parser.add_argument("--count", type=int, default=100, help="发送点数，1～100000")
    parser.add_argument("--interval", type=float, default=0.1, help="间隔秒数，0.001～10")
    parser.add_argument("--split", action="store_true", help="每条消息拆成两次发送")
    args = parser.parse_args()
    if not 0 <= args.port <= 65535 or not 1 <= args.count <= 100000 or not 0.001 <= args.interval <= 10:
        parser.error("端口、数量或间隔超出范围")
    try:
        with socket.socket(socket.AF_INET, socket.SOCK_STREAM) as server:
            server.setsockopt(socket.SOL_SOCKET, socket.SO_REUSEADDR, 1)
            server.bind((args.host, args.port))
            server.listen(1)
            server.settimeout(60)
            print(f"监听 {args.host}:{server.getsockname()[1]}，60 秒内等待一个客户端。", flush=True)
            connection, _ = server.accept()
            with connection:
                connection.settimeout(5)
                for index in range(args.count):
                    data = (json.dumps({"channel": "CH1", "value": round(50 + math.sin(index * 0.1) * 35, 2)}) + "\n").encode()
                    if args.split:
                        middle = len(data) // 2
                        connection.sendall(data[:middle])
                        time.sleep(0.005)
                        connection.sendall(data[middle:])
                    else:
                        connection.sendall(data)
                    time.sleep(args.interval)
        return 0
    except (OSError, KeyboardInterrupt) as error:
        print(f"采样服务结束：{error}")
        return 1


if __name__ == "__main__":
    raise SystemExit(main())
