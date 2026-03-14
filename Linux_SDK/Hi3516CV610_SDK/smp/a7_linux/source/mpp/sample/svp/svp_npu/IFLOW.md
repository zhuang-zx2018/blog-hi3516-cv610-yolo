# SVP NPU 示例项目

## 项目概述

这是一个针对海思Hi3516CV610芯片的NPU（神经网络处理单元）示例项目，展示了如何在嵌入式Linux系统上使用SVP（Smart Vision Platform）ACL（Ascend Computing Language）接口进行神经网络模型的推理。该项目由深圳市盛思科科技有限公司开发，主要用于演示YOLO、ResNet50和LSTM等深度学习模型在NPU上的部署和推理。

## 项目结构

```
svp_npu/
├── Makefile                    # 编译配置文件
├── readme.txt                  # 项目使用说明
├── sample_svp_npu_main         # 编译后的主程序可执行文件
├── sample_svp_npu_main.c       # 主程序源文件
├── sample_svp_npu_main.o       # 主程序编译后的目标文件
├── data/                       # 测试数据目录
│   ├── image/                  # 图像测试数据
│   │   ├── 3_224_224_batch_1.bgr
│   │   ├── 3_224_224_batch_8.bgr
│   │   ├── dolls_video.h264
│   │   └── st_lk_720x576_420sp.yuv
│   ├── model/                  # NPU模型文件
│   │   ├── lstm.om
│   │   ├── resnet50_with_preemption.om
│   │   ├── resnet50.om
│   │   ├── yolov5.om
│   │   └── yolov8.om
│   └── vector/                 # 向量数据
│       ├── cont.txt.bin
│       └── xt.txt.bin
├── include/                    # 头文件目录
│   └── sample_svp_npu_process.h
└── sample_svp_npu/             # 核心处理模块
    ├── sample_svp_npu_process.c
    └── sample_svp_npu_process.o
```

## 主要功能

该项目提供了多种NPU推理示例，包括：

1. **ResNet50分类模型示例**
   - 单线程推理
   - 多线程推理
   - 动态批处理与内存缓存

2. **LSTM模型示例**
   - 序列数据处理

3. **抢占式推理示例**
   - 多任务抢占式执行

4. **YOLO目标检测示例**
   - YOLOv5和YOLOv8模型支持
   - 端到端视频流处理（VI→VPSS→SVP_NPU→VGS→VENC）

## 编译和运行

### 编译步骤

1. 确保已设置正确的SDK环境
2. 在项目根目录执行：
   ```bash
   make
   ```

### 运行步骤

1. 设置库路径：
   ```bash
   export LD_LIBRARY_PATH=xxx/source/out/lib:$LD_LIBRARY_PATH
   ```
   其中`xxx`是SDK包的路径。

2. 运行示例程序：
   ```bash
   ./sample_svp_npu_main <index> [yolo_version]
   ```

### 可用示例索引

- `0`: svp_acl_resnet50
- `1`: svp_acl_resnet50_multi_thread
- `2`: svp_acl_resnet50_dynamic_batch_with_mem_cached
- `3`: svp_acl_lstm
- `4`: svp_acl_preemption
- `8`: yolov8 (VI→VPSS→SVP_NPU→VGS→VENC)

## 技术特点

1. **多模型支持**：支持YOLOv5、YOLOv8、ResNet50和LSTM等多种深度学习模型
2. **多线程处理**：提供多线程推理示例，充分利用NPU计算能力
3. **内存优化**：实现了内存缓存和动态批处理，提高内存使用效率
4. **实时处理**：支持端到端的视频流实时处理
5. **抢占式调度**：支持多任务抢占式执行，提高系统响应性

## 开发约定

1. **代码风格**：遵循海思SDK的代码风格，使用统一的命名约定
2. **错误处理**：所有函数调用都有相应的错误检查和处理
3. **内存管理**：严格管理内存分配和释放，避免内存泄漏
4. **线程安全**：多线程代码使用适当的同步机制确保线程安全
5. **平台兼容**：代码设计考虑了不同ARM架构和操作系统的兼容性

## 依赖项

- 海思Hi3516CV610 SDK
- SVP ACL库
- RTSP库（用于流媒体传输）
- pthread库（用于多线程支持）
- 系统库：stdio.h, stdlib.h, string.h, unistd.h等

## 注意事项

1. 运行前必须正确设置LD_LIBRARY_PATH环境变量
2. 模型文件(.om格式)必须与NPU硬件版本匹配
3. 输入数据格式需符合模型要求
4. 多线程示例需确保系统资源足够
5. 实时处理示例需要相应的视频输入设备