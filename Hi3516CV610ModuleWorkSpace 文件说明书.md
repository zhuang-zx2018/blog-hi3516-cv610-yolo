# 📂 Hi3516CV610ModuleWorkSpace 文件说明书

## 1. 工程总览

本工作空间包含了海思 Hi3516CV610 平台的开发 SDK、NPU 核心例程源码、OTA 部署文件、烧写工具驱动以及完整的官方参考文档库。

**核心目录逻辑：**

- **NPU 主程序入口** $\rightarrow$ `Linux_SDK/.../svp_npu/sample_svp_npu_main.c`
- **NPU 业务逻辑源码** $\rightarrow$ `Linux_SDK/.../svp_npu/sample_svp_npu/sample_svp_npu_process.c`
- **部署与 OTA** $\rightarrow$ `OTA_upload_file/`
- **工具与驱动** $\rightarrow$ `ToolPlatform...` / `windows...`
- **官方文档库** $\rightarrow$ `北京讯为文档/`

------

## 2. 目录结构详解 (ASCII Tree)

Plaintext

```
Hi3516CV610ModuleWorkSpace/
├── Linux_SDK/
│   └── Hi3516CV610_SDK/             # [核心SDK] 海思官方 SDK 根目录
│       └── smp/a7_linux/source/mpp/sample/svp/svp_npu/  # [NPU例程根目录]
│           ├── sample_svp_npu_main.c    # [源码] 主程序入口 (线程管理/参数解析)
│           ├── Makefile                 # [构建] 编译脚本 (make)
│           ├── include/                 # [头文件]
│           │   ├── sample_svp_npu_process.h
│           │   └── yolo_common.h
│           ├── sample_svp_npu/          # [逻辑子目录] ★★★
│           │   ├── sample_svp_npu_process.c # [核心] 业务逻辑 (VI-VPSS-NPU-VENC)
│           │   └── yuv_draw.c               # [工具] YUV 图像绘制 (OSD)
│           └── data/                    # [资源] 测试用的图片与模型文件
│               └── model/
│                   └── yolov5.om        # 转换好的 OM 模型
├── OTA_upload_file/                 # [部署清单] 用于 OTA 升级或手动部署
│   ├── sample_svp_npu_main          # 编译生成的可执行程序
│   ├── yolov5.om                    # YOLOv5 目标检测模型
│   ├── label.txt                    # 类别标签文件
│   └── ota_sender.py                # [工具] PC 端 OTA 发送脚本
├── ToolPlatform-CAM-5.6.58.../      # [烧写工具] HiTool 烧写软件 (Windows)
│   └── ToolPlatform/ToolPlatform.exe
├── windows 7_10_ _32_64 USB.../     # [驱动程序] PL2303 串口驱动
│   └── .../Setup 32.64位.exe
├── CANN/                            # [环境] 华为 Ascend 模型转换工具安装包
│   └── Ascend-cann-toolkit_...run
├── demo_client.py                   # [工具] PC 端拉流与测试客户端 (Python)
├── debug_stream.h264                # [调试] 抓取的裸流文件示例
└── 北京讯为文档/                    # [文档库] 官方权威参考资料
    ├── 01_【北京迅为】itop-Hi3516CV610开发板快速启动手册v1.0.pdf
    ├── 02_【北京迅为】itop-Hi3516CV610开发板快速测试手册v1.1.pdf
    ├── 03_【北京迅为】itop-Hi3516CV610开发板源码编译手册v1.1.pdf
    ├── 04_【北京迅为】itop-Hi3516CV610开发板快速烧写手册v1.1.pdf
    ├── 05_【北京迅为】itop-Hi3516CV610开发板硬件手册v1.0.pdf
    ├── 06_【北京迅为】itop-Hi3516CV610开发板快速使用编译环境ubuntu22.04 v1.1.pdf
    ├── 07_【北京迅为】itop-Hi3516CV610开发板从零搭建ubuntu开发环境手册v1.0.pdf
    ├── 08_【北京迅为】itop-Hi3516CV610开发板网络环境配置手册v1.1..pdf
    ├── 09_【北京迅为】itop-Hi3516CV610开发板nfs实现共享目录V1.0.pdf
    ├── 10_【北京迅为】itop-Hi3516CV610NPU测试手册V1.0.pdf
    ├── 11_【北京迅为】itop-Hi3516CV610开发板SC4336P摄像头模组例程测试手册v1.0.pdf
    └── 12【北京迅为】itop-Hi3516CV610开发板驱动开发教程V1.0.pdf
```

------

## 3. 部署文件清单 (OTA/Manual)

以下文件为板端运行的**必要依赖**，位于 `OTA_upload_file/` 目录下：

| **本地源文件 (Host)**     | **说明**                          | **目标路径 (Device)** |
| ------------------------- | --------------------------------- | --------------------- |
| **`sample_svp_npu_main`** | 核心主程序 (需 chmod +x)          | `/root/`              |
| **`yolov5.om`**           | YOLOv5 模型文件 (由 ATC 工具转换) | `/mnt/`               |
| **`label.txt`**           | 类别标签配置文件                  | `/root/`              |

> **说明**：使用 `ota_sender.py` 脚本时，会自动读取并打包上述文件进行远程升级。

------

## 4. 特别说明与文档索引

为确保开发顺利，请根据开发阶段查阅对应的官方文档。

### 4.1 硬件连接与烧录 (基础篇)

涉及串口连接、电源接线、以及使用 HiTool 进行镜像烧录。

- **烧写工具**：`ToolPlatform-CAM-5.6.58...`
- **串口驱动**：`windows 7_10_...USB-prolific-pl2303`
- **参考文档**：
  - 📄 `01_【北京迅为】itop-Hi3516CV610开发板快速启动手册v1.0.pdf`
  - 📄 `02_【北京迅为】itop-Hi3516CV610开发板快速测试手册v1.1.pdf`
  - 📄 `03_【北京迅为】itop-Hi3516CV610开发板源码编译手册v1.1.pdf`
  - 📄 `04_【北京迅为】itop-Hi3516CV610开发板快速烧写手册v1.1.pdf`

### 4.2 编译环境搭建 (进阶篇)

- **官方方案**：官方文档主要基于虚拟机搭建 Ubuntu 开发环境。
- **推荐方案**：建议使用 WSL2 或 Docker-WSL2 进行搭建（本工程已验证），效率更高。
- **参考文档**（环境配置通用参考）：
  - 📄 `06_【北京迅为】itop-Hi3516CV610开发板快速使用编译环境ubuntu22.04 v1.1.pdf`
  - 📄 `07_【北京迅为】itop-Hi3516CV610开发板从零搭建ubuntu开发环境手册v1.0.pdf`
  - 📄 `08_【北京迅为】itop-Hi3516CV610开发板网络环境配置手册v1.1..pdf`
  - 📄 `09_【北京迅为】itop-Hi3516CV610开发板nfs实现共享目录V1.0.pdf`

### 4.3 AI NPU 开发

关于 NPU 底层原理、SVP 架构及官方 Demo 的测试方法。

- **参考文档**：
  - 📄 `10_【北京迅为】itop-Hi3516CV610NPU测试手册V1.0.pdf` (核心参考)

### 4.4 ⚠️ 关于 USB RNDIS 网络连接

**重要提示**：

原始板端系统可能存在 UVC 驱动覆盖 USB RNDIS 功能的问题，导致连接 USB 线后 PC 无法识别出虚拟网卡（无法 ping 通 10.1.1.156）。

- **解决方法**：官方文档 08 并未完全覆盖此特定情况。**请务必查阅本交付包根目录下的 `README.md`**，其中包含了修复此问题的具体内核配置或脚本操作说明。