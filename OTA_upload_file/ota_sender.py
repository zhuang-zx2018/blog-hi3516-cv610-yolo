# Author(s):    Pinkman
# Date:         2026/2/1
# Time:         7:29

# Your code starts here
import socket
import tarfile
import os
import sys
import time

# ================= 配置区域 =================
TARGET_IP = "10.1.1.156"  # 板子 IP
TARGET_PORT = 9000  # OTA 服务端口

# [文件映射清单]
# 格式: {"本地文件名": "板子上的绝对路径"}
# 注意：板子路径会自动去掉开头的 '/' 以适应 tar 格式，最终会解压到根目录 / 下
FILE_MAPPING = {
    # 1. 主程序 -> 放 /root
    "sample_svp_npu_main": "/root/sample_svp_npu_main",

    # 2. 模型文件 -> 放 /mnt (SD卡)
    "yolov5.om": "/mnt/yolov5.om",

    # 3. 标签文件 -> 放 /root
    "label.txt": "/root/label.txt",

    # 4. 启动脚本 (如果有修改，也可以一起更新)
    # "load3516cv610_20s_debug": "/topeet_test/ko/load3516cv610/load3516cv610_20s_debug"
}

TEMP_TAR_NAME = "update_packet.tar"


# ===========================================

def create_tar_packet():
    print(f"📦 正在打包固件...")
    try:
        with tarfile.open(TEMP_TAR_NAME, "w") as tar:
            for local_name, remote_path in FILE_MAPPING.items():
                if not os.path.exists(local_name):
                    print(f"❌ 错误: 本地找不到文件 '{local_name}'，跳过！")
                    continue

                # 去掉路径开头的 /，防止 tar 报绝对路径警告
                arcname = remote_path.lstrip("/")
                print(f"   - 添加: {local_name}  ->  {remote_path}")
                tar.add(local_name, arcname=arcname)
        return True
    except Exception as e:
        print(f"❌ 打包失败: {e}")
        return False


def send_ota():
    if not os.path.exists(TEMP_TAR_NAME):
        print("❌ 升级包不存在")
        return

    file_size = os.path.getsize(TEMP_TAR_NAME)
    print(f"🚀 连接设备 {TARGET_IP}:{TARGET_PORT}...")

    try:
        s = socket.socket(socket.AF_INET, socket.SOCK_STREAM)
        s.settimeout(10)  # 设置连接超时
        s.connect((TARGET_IP, TARGET_PORT))

        # 注意：Hi3516 C代码端是“连接即接收”，没有发送 READY 握手信号
        # 所以这里不需要 recv，直接 send 即可

        print(f"📤 开始传输 (大小: {file_size / 1024:.2f} KB)...")

        sent_bytes = 0
        with open(TEMP_TAR_NAME, 'rb') as f:
            while True:
                chunk = f.read(4096)
                if not chunk: break
                s.sendall(chunk)
                sent_bytes += len(chunk)
                # 进度条
                progress = sent_bytes / file_size * 100
                sys.stdout.write(f"\r   进度: {progress:.1f}%")
                sys.stdout.flush()

        print("\n✅ 传输完成！设备正在解压并重启...")
        s.close()

    except ConnectionRefusedError:
        print("❌ 连接被拒绝！请检查：")
        print("   1. 板子程序是否正在运行？(必须在 Mode 3 下启动)")
        print("   2. IP 地址是否正确？")
    except Exception as e:
        print(f"\n❌ 发送失败: {e}")


if __name__ == "__main__":
    print("=======================================")
    print("      Hi3516 OTA 升级工具")
    print("=======================================")

    # 1. 检查本地文件
    missing = False
    for local_file in FILE_MAPPING.keys():
        if not os.path.exists(local_file):
            print(f"❌ 缺少文件: {local_file}")

            missing = True

    if missing:
        print("⚠️ 请确保编译好的程序和模型都在当前目录下！")
        sys.exit(1)

    # 2. 打包
    if create_tar_packet():
        # 3. 发送
        send_ota()
        # 4. 清理
        if os.path.exists(TEMP_TAR_NAME):
            os.remove(TEMP_TAR_NAME)
