# Hi3516CV610 YOLOv5 部署交付包

本交付包提供了一套完整的 YOLOv5 目标检测算法在海思 Hi3516CV610 模组上的部署方案，包含源码、模型、工具及详细说明文档。

![demo](./文档图片/demo.png)

## 0. 集成工作包

通过网盘分享的文件：Hi3516CV610ModuleWorkSpace.7z
链接: https://pan.baidu.com/s/1y5WE5NFeOKwIwvzVxMRJkg?pwd=tfyg 提取码: tfyg 
--来自百度网盘超级会员v8的分享

## 1. 文档阅读导航 (Reading Guide)

为了快速上手，请严格按照以下顺序阅读文档。请注意，**《Hi3516CV610ModuleWorkSpace 文件说明书》** 是全局参考字典，在任何阶段找不到文件时均可查阅。

Plaintext

```
[ 📚 全局参考字典: Hi3516CV610ModuleWorkSpace 文件说明书.md ]
(查阅整个工程的文件结构、源码位置、工具路径、官方文档索引)
        ^
        | (随时查阅)
        |
[ 🚀 入口: README.md ] ----------------------------------------+
(必读：解决USB网卡连接，环境配置)                              |
        |                                                      |
        v                                                      v
[ 1. Hi3516CV610 视觉模组接口对接说明书.md ]       [ 2. Hi3516CV610 内部算法说明书.md ]
(应用层开发：跑通 Demo，查看视频流，使用 OTA 升级)   (底层开发：搭建交叉编译环境，修改源码)
```

------

## 2. ⚠️ 核心环境配置：开启 USB RNDIS 网络

**问题描述**：Hi3516CV610 开发板默认固件加载了 UVC (USB Camera) 驱动，这会冲突并覆盖 USB RNDIS (虚拟网卡) 功能，导致电脑无法识别网卡，无法通过 IP (`10.1.1.156`) 通信。

**请务必按以下步骤，在板端修改并保存 3 个关键脚本：**

### 第一步：修改 UVC 启动脚本

防止 UVC 驱动抢占 USB 端口逻辑。

在板端终端执行：

Bash

```
vi /topeet_test/start_uvc.sh
```

**修改内容如下（请完整复制覆盖）：**

Bash

```
#!/bin/sh

export VID="0x1D6B"
export PID="0x0004"
export MANUFACTURER="Vendor"
export PRODUCT="Camera"
export SERIALNUMBER="123456789012"
export CamControl1=0x0A
export CamControl2=0x00
export CamControl3=0x00
export ProcControl1=0x4F
export ProcControl2=0x14
export NV21="360p 720p 1080p 1440p"
export MJPEG="360p 720p 1080p 1440p"
export H264="360p 720p 1080p 2160p"

export sensor=$1

function uvc_function()
{
        lsmod | grep "sys_config" > /dev/null
        if [ $? -eq 0 ]; then
                echo "UVC drivers and configurations have been loaded."
        else
                cd /topeet_test/ko/load3516cv610
                ./load3516cv610_20s_debug -i -sensor0 $Ssensor
                cd /topeet_test/
                # ./configuvc.sh
                ./config_rndis.sh
                sleep 1
        fi
   #     ./sample_uvc_$sensor
}

case $sensor in
        sc4336p)
                uvc_function
                ;;
        sc450ai)
                uvc_function
                ;;
        sc500ai)
                uvc_function
                ;;
        -h)
                echo 'Options: sc4336p sc450ai sc500ai '
                ;;
        *)
                echo 'Use '-h' to display command line options of sub-processes'
                ;;
esac
```

*(保存退出：按 `Esc`，输入 `:wq`，回车)*

------

### 第二步：创建/修改 RNDIS 配置文件

配置 USB Gadget 以支持 RNDIS 功能。

在板端终端执行：

Bash

```
vi /topeet_test/config_rndis.sh
```

**修改内容如下（请完整复制覆盖）：**

Bash

```
#!/bin/sh

# 1. 挂载 ConfigFS (如果还没挂载)
mount -t configfs none /sys/kernel/config

# 2. 创建 Gadget 实例
mkdir /sys/kernel/config/usb_gadget/g_rndis
cd /sys/kernel/config/usb_gadget/g_rndis

# 3. 设置 Vendor/Product ID (模拟成通用 RNDIS 设备)
echo 0x1d6b > idVendor
echo 0x0104 > idProduct

# 4. 设置字符串信息 (防止 Windows 识别不明)
mkdir strings/0x409
echo "1234567890" > strings/0x409/serialnumber
echo "Topeet" > strings/0x409/manufacturer
echo "RNDIS Gadget" > strings/0x409/product

# 5. 创建配置
mkdir configs/c.1
mkdir configs/c.1/strings/0x409
echo "RNDIS" > configs/c.1/strings/0x409/configuration

# 6. 关联 RNDIS 功能 (关键步骤!)
# 如果这步报错，说明内核没开启 ConfigFS RNDIS
mkdir functions/rndis.usb0
ln -s functions/rndis.usb0 configs/c.1/
# 7. 绑定到 USB 控制器 (UDC)
# 增加延时，确保 UDC 驱动已就绪
sleep 1
UDC_NAME=$(ls /sys/class/udc)
if [ -n "$UDC_NAME" ]; then
    echo $UDC_NAME > /sys/kernel/config/usb_gadget/g_rndis/UDC
    echo "RNDIS enabled on $UDC_NAME"
else
    echo "Error: No UDC controller found!"
fi
```

*(保存退出：按 `Esc`，输入 `:wq`，回车)* **重要：** 请赋予脚本执行权限：

Bash

```
chmod +x /topeet_test/config_rndis.sh
```

------

### 第三步：修改开机自启脚本

确保开机自动加载我们配置好的 RNDIS 脚本。

在板端终端执行：

Bash

```
vi /etc/init.d/S50_autorun
```

**修改内容如下（请完整复制覆盖）：**

Bash

```
#! /bin/sh
cd /topeet_test/
./start_uvc.sh sc4336p
# 1. 启动 RNDIS (绝对路径调用，最稳)
/topeet_test/config_rndis.sh

# 2. 等待设备创建 (给内核一点时间)
sleep 2

# 3. 配置 IP (必须在设备创建后)
ifconfig usb0 10.1.1.156 up

# 4. 其他配置...
ifconfig eth0 192.168.1.222 netmask 255.255.255.0
route add default gw 192.168.1.1
cd /topeet_test/
./start_uvc.sh sc4336p
sleep 1

# 设置蜂鸣器PWM引脚复用
bspmm 0x1113003c 0x1107

# 设置DHT11 引脚复用
bspmm 0x11130044 0x00001172
insmod /topeet_test/dht11.ko
```

*(保存退出：按 `Esc`，输入 `:wq`，回车)*

**最后，重启开发板：**

Bash

```
reboot
```

------

## 3. PC 端网络配置与连接测试

板子重启并连接 USB 线后，电脑设备管理器中应出现 **"USB RNDIS Adapter"** (或显示为“以太网 X”)。

### 第一步：配置 PC IP

1. 进入 **控制面板** -> **网络和共享中心** -> **更改适配器设置**。
2. 找到新增的 RNDIS 网卡，右键 -> **属性** -> **IPv4**。
3. 设置静态 IP：
   - **IP地址**: `10.1.1.154` (需与板子在同一网段)
   - **子网掩码**: `255.255.255.0`
   - **默认网关**: *留空* (⚠️不要填写，否则PC断网)

------

### 第二步：连通性测试 (Ping)

1. **板子 Ping 电脑** (在串口终端)：

   

   ```
   ping 10.1.1.154
   ```

2. **电脑 Ping 板子** (在 PC CMD)：

   

   ```
   ping 10.1.1.156
   ```

**🎉 一旦 Ping 通，你的项目交付环境就彻底搭建完成了！** 后续的 Socket 程序、RTSP 推流、OTA 升级，只需要把目标 IP 改成 `10.1.1.156` 即可直接运行。

------

### 第三步：故障排查 (若 Ping 不通)

如果无法 Ping 通，请在**板端串口**依次执行以下检查：

#### A. 检查控制器是否存在

Bash

```
ls /sys/class/udc
```

- **预期输出**：应该显示一串字符，例如 `100e0000.hidwc3_0` 或类似 `musb-hdrc`。

- **如果为空**：说明 USB 控制器驱动没加载。你需要手动加载：

  Bash

  ```
  modprobe dwc3
  # 或者尝试加载指定 ko 文件
  # insmod /topeet_test/ko/load3516cv610/dwc3.ko (路径请根据实际情况确认)
  ```

#### B. 检查 RNDIS 是否绑定成功

Bash

```
cat /sys/kernel/config/usb_gadget/g_rndis/UDC
```

- **预期输出**：应该显示上面查到的控制器名字。

- **如果为空**：说明绑定失败！

  - **修复方法**：手动执行绑定命令：

    Bash

    ```
    echo $(ls /sys/class/udc) > /sys/kernel/config/usb_gadget/g_rndis/UDC
    ```

  - *注：如果这步报错 `Device or resource busy`，说明已经绑定了，那就没问题。*

#### C. 开启实时日志监听 (dmesg)

如果上面都正常，请打开板子的实时日志监听物理连接状态：

1. **清空日志**：

   

   ```
   dmesg -c
   ```

2. **重新插拔**：拔掉 USB 线，等 2 秒，再插上。

3. **查看日志**：

   

   ```
   dmesg
   ```

- **分析**：
  - 如果有输出（类似 `USB connect` 或 `gadget: high-speed config`）：说明板子感知到了电脑，硬件是通的，问题可能在 PC 端驱动或防火墙。
  - **如果没有任何输出**：铁定是 **USB 线** 或 **接口** 坏了，或者板子的 USB **供电不足**（如果板子是靠这根线供电，那肯定不是供电问题；如果是独立供电，检查一下电源）。

------

## 4. 官方文档推荐阅读

本交付包涉及大量底层硬件操作，建议配合北京迅为官方手册查阅（位于 `Hi3516CV610ModuleWorkSpace/北京讯为文档/` 目录下）：

**🛠️ 硬件连接与烧录 (必读)**

- 📄 `01_【北京迅为】itop-Hi3516CV610开发板快速启动手册v1.0.pdf`
- 📄 `02_【北京迅为】itop-Hi3516CV610开发板快速测试手册v1.1.pdf`
- 📄 `03_【北京迅为】itop-Hi3516CV610开发板源码编译手册v1.1.pdf`
- 📄 `04_【北京迅为】itop-Hi3516CV610开发板快速烧写手册v1.1.pdf`

**🧠 NPU AI 开发 (核心)**

- 📄 `10_【北京迅为】itop-Hi3516CV610NPU测试手册V1.0.pdf`

**🐧 开发环境搭建 (可选)** *(如果不使用本交付包推荐的 WSL2/Docker 环境，可参考官方虚拟机方案)*

- 📄 `06_【北京迅为】itop-Hi3516CV610开发板快速使用编译环境ubuntu22.04 v1.1.pdf`
- 📄 `07_【北京迅为】itop-Hi3516CV610开发板从零搭建ubuntu开发环境手册v1.0.pdf`
- 📄 `08_【北京迅为】itop-Hi3516CV610开发板网络环境配置手册v1.1..pdf`
- 📄 `09_【北京迅为】itop-Hi3516CV610开发板nfs实现共享目录V1.0.pdf`
