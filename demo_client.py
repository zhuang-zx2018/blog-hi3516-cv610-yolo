import cv2
import socket
import threading
import json
import time
import sys
import signal
import numpy as np

# ================= 配置区域 =================
# 您的开发板 IP (根据日志更新)
MODULE_IP = "10.1.1.156"
PORT_VIDEO = 8888
PORT_DATA = 8889

# 调试开关
DEBUG_RAW_DATA = False

# ================= 全局控制 =================
stop_event = threading.Event()


def signal_handler(sig, frame):
    print("\n[!] 正在停止程序，请稍候...")
    stop_event.set()


signal.signal(signal.SIGINT, signal_handler)
signal.signal(signal.SIGTERM, signal_handler)


def video_thread():
    # Hi3516 输出的是 Raw H.264 流，OpenCV 需要 FFMPEG 后端支持
    video_url = f"tcp://{MODULE_IP}:{PORT_VIDEO}"
    print(f"[-] 正在连接视频流: {video_url} ...")

    # 尝试使用 FFmpeg 后端，这对于网络流更稳定
    # 环境变量可能需要配置，但在大多数 pip install opencv-python 环境下直接可用
    try:
        cap = cv2.VideoCapture(video_url, cv2.CAP_FFMPEG)
    except:
        cap = cv2.VideoCapture(video_url)

    # 缓冲区设置，尝试降低延迟
    cap.set(cv2.CAP_PROP_BUFFERSIZE, 1)

    if not cap.isOpened():
        print("[x] 视频流连接失败！请确认：")
        print("    1. 开发板程序是否已运行 (Listening on 8888)")
        print("    2. 网络是否通畅 (Ping)")
        return

    print("[+] 视频流已连接，按 'q' 键退出预览窗口")

    while not stop_event.is_set():
        ret, frame = cap.read()
        if not ret:
            print("[!] 视频流读取失败或断开 (EOF)")
            # 简单的重连机制
            time.sleep(1)
            continue

        # 显示画面
        cv2.imshow("Hi3516CV610 YOLOv5 Stream", frame)

        # 1ms 延时，检测按键
        if cv2.waitKey(1) & 0xFF == ord('q'):
            stop_event.set()
            break

    cap.release()
    cv2.destroyAllWindows()
    print("[-] 视频线程已退出")


def data_thread():
    print(f"[-] 正在连接数据端口: {PORT_DATA} ...")

    client = None
    buffer = ""

    while not stop_event.is_set():
        try:
            if client is None:
                client = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
                client.settimeout(2.0)
                try:
                    client.connect((MODULE_IP, PORT_DATA))
                    print(f"[+] 数据服务 ({PORT_DATA}) 已连接！")
                    # 发送心跳/激活指令 (虽然目前的 C 代码 accept 后就会发数据，但发个 ping 更保险)
                    client.send('{"cmd":"ping"}'.encode())
                except ConnectionRefusedError:
                    print(f"[!] 连接被拒绝 ({PORT_DATA})，目标端口未开启")
                    time.sleep(2)
                    continue
                except socket.timeout:
                    print(f"[!] 连接超时 ({PORT_DATA})")
                    time.sleep(2)
                    continue

            try:
                # 接收数据
                chunk = client.recv(4096).decode('utf-8', errors='ignore')
                if not chunk:
                    print("[!] 数据连接断开 (Server closed)")
                    client.close()
                    client = None
                    continue

                buffer += chunk

                # 处理粘包/拆包 (以 \n 为界)
                while "\n" in buffer:
                    line, buffer = buffer.split("\n", 1)
                    line = line.strip()

                    if not line: continue

                    if DEBUG_RAW_DATA:
                        print(f"[RAW] {line}")

                    try:
                        # === JSON 解析 ===
                        # Hi3516 格式: {"fps":25.0, "objs":[{"id":1, "prob":0.8, "rect":[x,y,w,h]}, ...]}
                        data = json.loads(line)

                        if "ack" in data:
                            print(f"<-- 系统消息: {data}")
                            continue

                        # 提取核心数据
                        fps = data.get("fps", 0)
                        objs = data.get("objs", [])

                        # 构造输出字符串
                        status_line = f"\r[Data] FPS: {fps:.1f} | Targets: {len(objs)} "

                        if len(objs) > 0:
                            details = []
                            for obj in objs:
                                cls_id = obj.get("id", -1)
                                score = obj.get("prob", 0.0)
                                rect = obj.get("rect", [])

                                rect_str = ""
                                if len(rect) == 4:
                                    x, y, w, h = rect
                                    rect_str = f"[{x},{y},{w}x{h}]"

                                details.append(f"{{ID:{cls_id} Conf:{score:.2f} {rect_str}}}")

                            # 打印详细信息（覆盖当前行，或换行打印）
                            # 为了看清快速刷新的流，这里选择覆盖打印 FPS，并在下方打印详情
                            sys.stdout.write(f"{status_line} -> " + ", ".join(details) + " " * 20 + "\n")
                        else:
                            # 没有目标时，只刷新 FPS
                            sys.stdout.write(f"{status_line}" + " " * 40 + "\r")

                        sys.stdout.flush()

                    except json.JSONDecodeError:
                        if len(line) > 1:
                            print(f"\n[Err] JSON解析失败: {line}")

            except socket.timeout:
                # 超时是正常的，继续循环等待
                continue
            except ConnectionResetError:
                print("\n[!] 连接重置")
                client.close()
                client = None
                time.sleep(1)

        except Exception as e:
            if not stop_event.is_set():
                print(f"\n[!] 数据线程异常: {e}")
                if client: client.close(); client = None
                time.sleep(3)

    if client: client.close()
    print("[-] 数据线程已退出")


if __name__ == "__main__":
    print("=======================================")
    print("   Hi3516CV610 融合客户端 (Video+AI)   ")
    print("=======================================")
    print(f"目标 IP: {MODULE_IP}")
    print("按 Ctrl+C 停止程序\n")

    t_video = threading.Thread(target=video_thread)
    t_data = threading.Thread(target=data_thread)

    # 设置为守护线程，主程序退出时自动杀掉
    t_video.daemon = True
    t_data.daemon = True

    t_video.start()
    # 稍微错开启动时间
    time.sleep(0.5)
    t_data.start()

    try:
        while not stop_event.is_set():
            time.sleep(0.5)
            # 检查线程存活状态
            if not t_video.is_alive() and not t_data.is_alive():
                print("[!] 所有子线程已退出，主程序结束")
                break
    except KeyboardInterrupt:
        signal_handler(None, None)

    t_video.join()
    t_data.join()
    print("\n[Bye] 程序结束")
