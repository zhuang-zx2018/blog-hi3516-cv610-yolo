#!/bin/bash
# 存放通用函数，使build.sh看起来整洁

# err_handler() 错误处理函数
# install_package() 安装编译需要的软件包
# set_python() 设置Python版本


# 设置一些环境变量
export LC_ALL=C # 设置本地化环境为C
export PATH=$(echo "$PATH" | tr -d ' \t\n')
export SCRIPTS_DIR="$(dirname "$(realpath "$BASH_SOURCE")")" # build.sh脚本路径
export SDK_DIR="$(realpath "$SCRIPTS_DIR/..")" # SDK源码根目录路径
export OUTPUT_DIR="$SDK_DIR/output"
export TARGET_LINK="/usr/lib/libisl.so.19" # 设置libisl目标链接
export UBOOT_DIR="$SDK_DIR/open_source/u-boot/u-boot-2022.07"
export GSL_DIR="$SDK_DIR/smp/a7_linux/source/bsp/components/gsl"
export REG_INFO_BIN_DIR="$SDK_DIR/smp/a7_linux/source/bsp/tools/pc/boot_tools/hi3516cv610_reg_info.bin"
export INPUT_DIR="$SDK_DIR/smp/a7_linux/source/bsp/tools/pc/image_tool/input/"
export UBOOT_ENV_DIR="$SDK_DIR/smp/a7_linux/source/bsp/tools/pc/uboot_env"
export KERNEL_DIR="$SDK_DIR/open_source/linux/linux-5.10.y"
export MKIMAGE_DIR="$SDK_DIR/open_source/linux/_mkimage"
export BUSYBOX_DIR="$SDK_DIR/busybox"
export CROSS_COMPILE="$SDK_DIR/prebuilts/gcc/linux-x86/arm/arm-v01c02-linux-musleabi-gcc/bin/arm-v01c02-linux-musleabi-"
export PATH=$PATH:$SDK_DIR/prebuilts/gcc/linux-x86/arm/arm-v01c02-linux-musleabi-gcc/bin/
export CPUS=$(getconf _NPROCESSORS_ONLN 2>/dev/null || echo 1) # 获取最大CPU核心数
export mkubiimg="$SDK_DIR/smp/a7_linux/source/bsp/tools/pc/ubi_sh/mkubiimg.sh"

# 强制导出配置环境变量
set -a

err_handler()
{
	ret=${1:-$?} # 获取错误码，如果未提供参数，则使用上一个命令的退出状态码
	[ "$ret" -eq 0 ] && return # 如果错误码为零，表示没有错误，直接返回

	echo "ERROR: Running $BASH_SOURCE - ${2:-${FUNCNAME[1]}} failed!" # 输出错误信息，包括脚本文件路径和失败的函数或命令名称
	echo "ERROR: exit code $ret from line ${BASH_LINENO[0]}:" # 输出错误码和导致错误的行号
	echo "    ${3:-$BASH_COMMAND}" # 输出导致错误的命令或函数调用

	echo "ERROR: call stack:" # 输出调用堆栈信息，即函数调用的层次关系
	for i in $(seq 1 $((${#FUNCNAME[@]} - 1))); do # 遍历函数调用堆栈
		SOURCE="${BASH_SOURCE[$i]}" # 获取调用的脚本文件路径
		LINE=${BASH_LINENO[$(( $i - 1 ))]} # 获取调用发生的行号
		echo "    $(basename "$SOURCE"): ${FUNCNAME[$i]}($LINE)" # 输出调用的脚本文件名、函数名称和行号
	done

	exit $ret # 退出脚本，并返回错误码
}

# 安装编译所需的依赖包
install_package() {
    # 检查网络连接
    HOSTRELEASE=$(grep VERSION_CODENAME /etc/os-release | cut -d"=" -f2)
    echo -e "\e[33m当前运行的系统为 $HOSTRELEASE.\e[0m"
    echo -e "\e[34m正在检查网络连接...\e[0m"
    if ping -c 1 8.8.8.8 &> /dev/null; then
        echo -e "\e[32m网络连接正常，开始安装依赖包。\e[0m"

        # 通用必需依赖包列表，适用于内核、Buildroot、U-Boot、设备树等
        COMMON_PACKAGES=(
            whiptail dialog psmisc acl uuid uuid-runtime curl gpg gnupg gawk git
            aptly aria2 bc binfmt-support bison btrfs-progs build-essential
            ca-certificates ccache cpio cryptsetup debian-archive-keyring
            debian-keyring debootstrap device-tree-compiler dirmngr dosfstools
            dwarves f2fs-tools fakeroot flex gdisk imagemagick
            jq kmod libbison-dev libc6-dev-armhf-cross libelf-dev libfdt-dev
            libfile-fcntllock-perl libfl-dev liblz4-tool  libssl-dev
            libusb-1.0-0-dev linux-base locales lzop ncurses-base ncurses-term
            nfs-kernel-server ntpdate p7zip-full parted patchutils pigz pixz pkg-config
            pv python3-dev qemu-user-static rsync swig systemd-container u-boot-tools
            udev unzip uuid-dev wget zip zlib1g-dev distcc python3-pip
            lib32stdc++6 libc6-i386 python3 expect  cmake vim openssh-server
            net-tools texinfo htop python3-setuptools
        )

        # Ubuntu 18.04 特定的依赖包
        UBUNTU_18_PACKAGES=(
            liblz-dev liblzo2-2 liblzo2-dev mtd-utils squashfs-tools schedtool
            g++-multilib lib32z1-dev lib32ncurses5-dev lib32readline-dev gcc-multilib
            patchelf chrpath texinfo diffstat python3-pip subversion sed binutils
            bzip2 patch gzip perl tar file bc tcl android-tools-fsutils openjdk-8-jdk
            libsdl1.2-dev libesd-java libwxgtk3.0-dev repo bzr cvs mercurial pngcrush xsltproc
            gperf libc6-dev libncurses5-dev python3-setuptools
        )

        # Ubuntu 20.04 和 22.04 特定的依赖包
        UBUNTU_20_22_PACKAGES=(
            python2 python3-distutils libpython2.7-dev lib32ncurses-dev
        )

        if [ "$HOSTRELEASE" == "bionic" ]; then
            echo -e "\e[33m正在安装 Ubuntu 18.04 编译所需依赖包...\e[0m"
            sudo rm -rf /bin/sh
	    sudo ln -s /bin/bash /bin/sh
	    sudo apt-get update
            sudo apt-get -y upgrade
            sudo apt-get install -y --no-install-recommends "${COMMON_PACKAGES[@]}" "${UBUNTU_18_PACKAGES[@]}"
	    	pip3 install pycryptodome  -i https://repo.huaweicloud.com/repository/pypi/simple/
            echo -e "\e[32m依赖包安装完成。\e[0m"
        elif [ "$HOSTRELEASE" == "focal" ] || [ "$HOSTRELEASE" == "jammy" ]; then
            echo -e "\e[33m正在安装 Ubuntu 20.04 / 22.04 编译所需依赖包...\e[0m"
            sudo apt-get update
            sudo apt-get -y upgrade
            sudo apt-get install -y --no-install-recommends "${COMMON_PACKAGES[@]}" "${UBUNTU_20_22_PACKAGES[@]}"
	    pip3 install pycryptodome  -i https://repo.huaweicloud.com/repository/pypi/simple/
	    sudo rm -rf /bin/sh
	    sudo ln -s /usr/bin/bash /usr/bin/sh
            echo -e "\e[32m依赖包安装完成。\e[0m"
        elif [ "$HOSTRELEASE" == "noble" ]; then
            echo -e "\e[33m正在安装 Ubuntu 24.04 编译所需依赖包...\e[0m"
	    sudo rm -rf /bin/sh
	    sudo ln -s /usr/bin/bash /usr/bin/sh
            sudo apt-get update
            sudo apt-get -y upgrade
            sudo apt-get install -y --no-install-recommends "${COMMON_PACKAGES[@]}"
	    pip3 install pycryptodome  -i https://repo.huaweicloud.com/repository/pypi/simple/
            echo -e "\e[32m依赖包安装完成。\e[0m"
        else
            echo -e "\e[33m您的系统不是 Ubuntu 18.04 / 20.04 / 22.04 / 24.04，请自行安装依赖包。\e[0m"
        fi
        sudo rm -rf /usr/bin/sh
        sudo ln -s /usr/bin/bash /usr/bin/sh
    else
        # 没有网络连接，提示并退出函数
        echo -e "\e[31m未检测到网络连接，请确保已安装编译所需要的依赖包。\e[0m"
    fi
}


# 设置Python版本
set_python() {
    echo -e "\e[32m正在设置 Python 版本...\e[0m"
    if [ "$HOSTRELEASE" == "bionic" ] || [ "$HOSTRELEASE" == "focal" ] || [ "$HOSTRELEASE" == "jammy" ]; then
        sudo ln -fs /usr/bin/python3 /usr/bin/python
        sudo ln -fs /usr/bin/python2.7 /usr/bin/python2
        echo -e "\e[32mPython 版本已设置为 Python 3。\e[0m"
    elif [ "$HOSTRELEASE" == "noble" ]; then
        sudo ln -fs /usr/bin/python3 /usr/bin/python
        sudo ln -fs /usr/bin/python3 /usr/bin/python2
        echo -e "\e[32mPython 版本已设置为 Python 3。\e[0m"
    else
        echo -e "\e[33m未知系统版本，无法设置 Python 版本。\e[0m"
    fi
}


# 设置libisl库链接的函数
setliblsl() {
    # 目标链接路径（需提前定义）
    local TARGET_LINK="/usr/lib/libisl.so.19"

	if [ "$HOSTRELEASE" == "bionic" ]; then
		echo -e "\e[33m 无需操作libisl...\e[0m"
	else
		# 检查目标链接是否已存在且有效
		if [ -L "$TARGET_LINK" ] && [ -e "$TARGET_LINK" ]; then
			echo -e "\e[32mlibisl.so.19已存在，无需操作 \e[0m"
		else
			# 查找系统中的libisl库
			LIBISL_PATHS=$(sudo find /usr/lib /usr/lib64 /usr/local/lib -name "libisl.so.*" 2>/dev/null)
			if [ -z "$LIBISL_PATHS" ]; then
				echo "错误：未找到任何libisl库，请先安装"
				return 1
			fi

			# 选择最新版本（通过版本号排序）
			LATEST_LIB=$(echo "$LIBISL_PATHS" |
				sed -n 's/.*libisl\.so\.\([0-9]\+\).*/\1 &/p' |
				sort -n -k1 | tail -n1 | awk '{print $2}')

			# 清理旧链接（若存在）
			[ -e "$TARGET_LINK" ] && sudo rm -f "$TARGET_LINK"

			# 创建新链接
			if sudo ln -s "$LATEST_LIB" "$TARGET_LINK"; then
				echo -e "\e[32m已创建链接：$TARGET_LINK -> $LATEST_LIB \e[0m"
			else
				echo "错误：链接创建失败"
				return 1
			fi
		fi
	fi
}


# 整合UBoot编译与Boot Image生成的函数
build_uboot_and_image() {
    # 前置检查：确保所有必要目录变量已设置
    if [ -z "$UBOOT_DIR" ] || [ ! -d "$UBOOT_DIR" ]; then
        echo "错误：UBOOT_DIR未设置或目录不存在"
        return 1
    fi
    if [ -z "$GSL_DIR" ] || [ ! -d "$GSL_DIR" ]; then
        echo "错误：GSL_DIR未设置或目录不存在"
        return 1
    fi

    if [ -z "$OUTPUT_DIR" ]; then
        echo "错误：OUTPUT_DIR未设置"
        return 1
    fi
    # 确保输出目录存在
    mkdir -p "$OUTPUT_DIR" || {
        echo "错误：无法创建输出目录 $OUTPUT_DIR"
        return 1
    }

    # 保存当前目录（全程只保存一次）
    local current_dir=$(pwd)

    # ==============================================
    # 第一步：编译UBoot
    # ==============================================
    echo "===== 开始编译UBoot ====="
    cd "$UBOOT_DIR" || {
        echo "错误：无法进入UBoot目录 $UBOOT_DIR"
        return 1
    }

    # 设置环境变量
    export ARCH=arm
    export CROSS_COMPILE=arm-v01c02-linux-musleabi-
    echo "使用架构: $ARCH, 交叉编译器: $CROSS_COMPILE"

    # 清理UBoot旧配置和产物
    echo "清理UBoot编译产物..."
    make distclean >/dev/null || {
        echo "错误：UBoot清理失败"
        cd "$current_dir" || return 1
        return 1
    }

    # 配置UBoot（使用目标板配置）
    echo "配置UBoot: hi3516cv610_debug_defconfig"
    make hi3516cv610_debug_defconfig || {
        echo "错误：UBoot配置失败"
        cd "$current_dir" || return 1
        return 1
    }

    # 编译UBoot
    local cpu_count=${CPUS:-$(nproc)}  # 默认为CPU核心数
    echo "开始编译，使用 $((cpu_count)) 线程..."
    make -j$((cpu_count + 1)) || {
        echo "错误：UBoot编译失败"
        cd "$current_dir" || return 1
        return 1
    }

    # 生成u-boot-z.bin（压缩镜像）
    echo "生成u-boot-z.bin..."
    make u-boot-z.bin || {
        echo "错误：生成u-boot-z.bin失败"
        cd "$current_dir" || return 1
        return 1
    }

    # 清理临时编译产物
    echo "清理临时文件..."
    make u-boot-z.clean >/dev/null || {
        echo "错误：清理UBoot临时文件失败"
        cd "$current_dir" || return 1
        return 1
    }

    # ==============================================
    # 第二步：编译GSL组件
    # ==============================================
    echo -e "\n===== 开始编译GSL组件 ====="
    cd "$GSL_DIR" || {
        echo "错误：无法进入GSL目录 $GSL_DIR"
        cd "$current_dir" || return 1
        return 1
    }

    # 清理并编译GSL（指定芯片型号）
    echo "清理GSL旧产物..."
    make clean || {
        echo "错误：GSL清理失败"
        cd "$current_dir" || return 1
        return 1
    }
    echo "编译GSL组件（CHIP=hi3516cv610）..."
    make CHIP=hi3516cv610 || {
        echo "错误：GSL编译失败"
        cd "$current_dir" || return 1
        return 1
    }


    # ==============================================
    # 第三步：生成Boot Image
    # ==============================================
    echo -e "\n===== 开始生成Boot Image ====="

    # 复制必要文件到Image Map目录
    echo "复制GSL镜像..."
    cp "$GSL_DIR/pub/gsl.bin" $INPUT_DIR || {
        echo "错误：复制gsl.bin失败"
        cd "$current_dir" || return 1
        return 1
    }
    echo "复制UBoot镜像..."
    cp "$UBOOT_DIR/u-boot-hi3516cv610.bin" $INPUT_DIR/u-boot-original.bin || {
        echo "错误：复制u-boot-hi3516cv610.bin失败"
        cd "$current_dir" || return 1
        return 1
    }

    echo "复制寄存器配置..."
    cp $REG_INFO_BIN_DIR $INPUT_DIR/reg_info.bin || {
        echo "错误：复制reg_info.bin失败"
        cd "$current_dir" || return 1
        return 1
    }

    # 执行脚本生成boot_image.bin
    echo "执行Python脚本生成Boot Image..."
	cd $INPUT_DIR/../
    python3 oem/oem_quick_build.py || {
        echo "错误：生成Boot Image失败"
        cd "$current_dir" || return 1
        return 1
    }

    # 拷贝最终Boot Image到输出目录
    local boot_image_path="image/oem/boot_image.bin"
    cp "$boot_image_path" "$OUTPUT_DIR/boot_image.bin" || {
        echo "错误：拷贝boot_image.bin到输出目录失败"
        cd "$current_dir" || return 1
        return 1
    }

	cd $UBOOT_ENV_DIR
	make ENVTXT=env_text/hi3516cv610/nand_env.txt
	mv env.bin $OUTPUT_DIR/nand_env.bin
	mv burn_table.xml $OUTPUT_DIR/nand_burn_table.xml
    # 恢复到初始目录
    cd "$current_dir" || return 1

	echo "烧写分区文件已生成并保存至 $OUTPUT_DIR/nand_burn_table.xml"
	echo "Boot env已生成并保存至 $OUTPUT_DIR/nand_env.bin"
    echo "Boot Image已生成并保存至 $OUTPUT_DIR/boot_image.bin"
    return 0
}

compile_kernel() {
    # 检查KERNEL_DIR是否已设置且目录存在
    if [ -z "$KERNEL_DIR" ] || [ ! -d "$KERNEL_DIR" ]; then
        echo "错误：KERNEL_DIR未设置或目录不存在"
        return 1
    fi

    # 保存当前目录，以便后续恢复
    local current_dir=$(pwd)

    # 切换到内核编译目录
    echo "进入内核编译目录: $KERNEL_DIR"
    cd "$KERNEL_DIR" || {
        echo "错误：无法进入目录 $KERNEL_DIR"
        cd "$current_dir" || return 1
        return 1
    }

    # 设置环境变量
    echo "设置内核编译环境变量..."
    export ARCH=arm

    # 检查交叉编译工具是否存在
    if ! command -v "${CROSS_COMPILE}gcc" &> /dev/null; then
        echo "错误：交叉编译工具 ${CROSS_COMPILE}gcc 不存在"
        cd "$current_dir" || return 1
        return 1
    fi

    # 执行内核配置
    echo "配置内核: hi3516cv610_debug_defconfig..."
    make hi3516cv610_debug_defconfig || {
        echo "错误：内核配置失败"
        cd "$current_dir" || return 1
        return 1
    }

    # 执行内核编译
    echo "开始编译内核，使用 $CPUS 线程..."
    make LLVM= LLVM_IAS= zImage -j$((CPUS + 1)) || {
        echo "错误：内核编译失败"
        cd "$current_dir" || return 1
        return 1
    }

	# 执行模块编译
	echo "开始编译内核模块，使用 $CPUS 线程..."
	make LLVM= LLVM_IAS= modules -j$((CPUS + 1))

	# 编译设备树
	echo "编译设备树"
	make LLVM= LLVM_IAS= dtbs

	rm -rf $MKIMAGE_DIR
	mkdir -p $MKIMAGE_DIR

	# 生成FIT uImage
	echo "生成内核FIT uImage镜像"
	cp $KERNEL_DIR/arch/arm/boot/zImage $MKIMAGE_DIR/
	cp $KERNEL_DIR/arch/arm/boot/dts/hi3516cv610-demb-flash.dtb $MKIMAGE_DIR/devicetree.dtb
	cp $SDK_DIR/smp/a7_linux/source/bsp/tools/pc/image_tree_source/linux_image.its $MKIMAGE_DIR
	cd $MKIMAGE_DIR
	mkimage -f linux_image.its uImage

    # 拷贝到output目录
    cp $MKIMAGE_DIR/uImage $OUTPUT_DIR/
    echo "内核镜像uImage已拷贝到$OUTPUT_DIR"

	# 恢复到原始目录
    cd "$current_dir" || return 1
    return 0
}


# build_busybox() {
#     # 进入busybox目录
#     cd "$BUSYBOX_DIR" || {
#         echo "错误：无法进入BUSYBOX_DIR目录 $BUSYBOX_DIR"
#         return 1
#     }
#     rm -rf binary
#         tar -xf busybox.tar.xz
#         cp -rfp overlay/* binary/
# 	fakeroot ./mkfs.jffs2 -d binary -l -e 0x10000 -o rootfs_hi3516cv610_64k.jffs2

#     # 移动生成的镜像到输出目录
#     echo "移动rootfs_hi3516cv610_64k.jffs2到输出目录..."
#     rm -rf "$OUTPUT_DIR/rootfs_hi3516cv610_64k.jffs2"  # 移除旧镜像（如果存在）
#     mv $BUSYBOX_DIR/rootfs_hi3516cv610_64k.jffs2 "$OUTPUT_DIR/rootfs_hi3516cv610_64k.jffs2" || {
#         echo "错误：移动rootfs_hi3516cv610_64k.jffs2到$OUTPUT_DIR失败"
#         return 1
#     }

#     echo "busybox镜像构建完成，输出路径：$OUTPUT_DIR/rootfs_hi3516cv610_64k.jffs2"
#     return 0
# }

# 使用mkubiimg.sh脚本构建UBIFS镜像
build_busybox() {
    # 定义相关参数
    CHIP="hi3516cv610"       # 芯片型号
    PAGE_SIZE_STR="2k"       # 页大小字符串
    LEBSIZE_STR="128k"       # 逻辑擦除块大小字符串
    BINARY_DIR="binary/"     # 根文件系统源目录
    IMAGE_SIZE_STR="32M"     # 镜像总大小字符串
    ROOTFS_DIR="./"          # 输出目录
    FLAGS=0                  # 额外标志位

    # 定义输出镜像文件名（保持与原命名风格一致）
    OUTPUT_NAME="rootfs_${CHIP}_${PAGE_SIZE_STR}_${LEBSIZE_STR}_${IMAGE_SIZE_STR}.ubifs"

    # 进入busybox目录
    cd "$BUSYBOX_DIR" || {
        echo "错误：无法进入BUSYBOX_DIR目录 $BUSYBOX_DIR"
        return 1
    }

    # 清理旧文件并准备根文件系统目录
    rm -rf binary $OUTPUT_NAME
    tar -xf busybox.tar.xz || {
        echo "错误：解压busybox.tar.xz失败"
        return 1
    }
    cp -rfp overlay/* binary/ || {
        echo "错误：复制overlay文件到binary目录失败"
        return 1
    }

    # 使用mkubiimg.sh脚本生成镜像（核心命令）
    echo "调用mkubiimg.sh生成UBIFS镜像..."
    $mkubiimg "$CHIP" "$PAGE_SIZE_STR" "$LEBSIZE_STR" "$BINARY_DIR" "$IMAGE_SIZE_STR" "$ROOTFS_DIR" "$FLAGS" || true
    mv ${OUTPUT_NAME} $OUTPUT_DIR
    # 验证输出文件是否存在
    if [ ! -f "${OUTPUT_DIR}/${OUTPUT_NAME}" ]; then
        echo "错误：镜像文件 ${OUTPUT_DIR}/${OUTPUT_NAME} 未生成"
        return 1
    fi


    echo "UBIFS镜像构建完成，输出路径：${OUTPUT_DIR}/${OUTPUT_NAME}"
    return 0
}

build_all(){
	build_uboot_and_image
    compile_kernel
	build_busybox
	echo -e "\e[32m 烧写busybox系统所需的镜像已全部编译完成 \e[0m"
	echo -e "\e[32m 镜像存放路径：$OUTPUT_DIR/ \e[0m"
}

# 定义一键清理所有编译产物的函数
cleanall() {
    echo "===== 开始清理所有编译产物 ====="

    # 清理UBoot编译产物
    if [ -n "$UBOOT_DIR" ]; then
        export ARCH=arm
        echo "清理UBoot..."
        cd "$UBOOT_DIR" || { echo "警告：无法进入UBoot目录，跳过清理"; }
        make distclean || echo "警告：UBoot清理命令失败"
        rm -f u-boot-hi3516cv610.bin u-boot-z.bin
        rm -rf .config obj
        cd "$OLDPWD" || true
        echo "UBoot清理完成"
    else
        echo "警告：UBOOT_DIR未设置，跳过UBoot清理"
    fi

    # 清理内核编译产物
    if [ -n "$KERNEL_DIR" ]; then
        export ARCH=arm
        echo "清理内核..."
        cd "$KERNEL_DIR" || { echo "警告：无法进入内核目录，跳过清理"; }
        make mrproper || echo "警告：内核清理命令失败"
        rm -rf arch/arm/boot/uImage
        rm -f modules.order Module.symvers .config*
        cd "$OLDPWD" || true
        echo "内核清理完成"
    else
        echo "警告：KERNEL_DIR未设置，跳过内核清理"
    fi

	# 清理标记
	rm -rf $SDK_DIR/script_run_flag

    # 清理文件系统镜像
    sudo rm -rf $SDK_DIR/busybox/binary

    # 清理输出镜像
    rm -rf $OUTPUT_DIR/*
    echo "===== 所有模块清理完成 ====="
    return 0
}

# 强制导出配置环境变量
set +a
