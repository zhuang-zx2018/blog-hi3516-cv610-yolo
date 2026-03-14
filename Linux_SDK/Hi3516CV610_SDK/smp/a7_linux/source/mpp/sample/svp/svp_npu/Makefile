include $(PWD)/../Makefile.param

# 获取目录路径
curdir := $(shell pwd)
parent_dir := $(shell dirname "$(curdir)")
grandparent_dir := $(shell dirname "$(parent_dir)")

# 编译选项
CFLAGS += -I$(grandparent_dir)/rtsp_lib/
CFLAGS += -I$(curdir)/include
CFLAGS += -O3
CFLAGS += -D_LINUX
RTSP_DEF := -D__RTSP__  # RTSP宏，传递给common
CFLAGS += $(RTSP_DEF)

# 源文件列表
SMP_SRCS := $(wildcard ./*.c)
SMP_SRCS += $(wildcard ./sample_svp_npu/*.c)
SMP_SRCS += $(wildcard $(grandparent_dir)/rtsp_lib/rtp_enc.c)
SMP_SRCS += $(wildcard $(grandparent_dir)/rtsp_lib/rtsp_demo.c)
SMP_SRCS += $(wildcard $(grandparent_dir)/rtsp_lib/rtsp_msg.c)
SMP_SRCS += $(wildcard $(grandparent_dir)/rtsp_lib/stream_queue.c)
SMP_SRCS += $(wildcard $(grandparent_dir)/rtsp_lib/utils.c)

# SVP common 模块（注意：Makefile 函数名大小写敏感！）
SMP_SRCS += $(wildcard $(PWD)/../common/*.c)

# 目标
TARGET := sample_svp_npu_main
TARGET_PATH := $(PWD)

# 包含平台特定的编译规则（如 ARM 架构 + OS 类型）
include $(PWD)/../../$(ARM_ARCH)_$(OSTYPE).mak