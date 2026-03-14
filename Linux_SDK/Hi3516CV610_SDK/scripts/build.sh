#!/bin/bash

# 在发生错误时调用名为 err_handler 的函数来处理错误，并启用错误处理机制
trap 'err_handler' ERR
set -eE

# 导入一些要用的函数
source $(dirname "$(realpath "$BASH_SOURCE")")/general.sh

# 检查是否第一次运行,如果是第一次运行将安装一些需要的依赖、设置python脚本和交换分区
if [ ! -f "$SDK_DIR/script_run_flag" ]; then
    # 如果是第一次运行,则获取 sudo 权限
    echo -e "\e[31m这是第一次运行脚本，请输入您的用户密码.\e[0m"
    install_package
    # 创建一个标志文件,表示脚本已经运行过一次
    touch "$SDK_DIR/script_run_flag"
    set_python
	setliblsl
fi


# 根据输入参数判断运行模式：图形界面（无参数）或命令行（有参数）
if [ -z "$1" ]; then
    # 图形界面模式：使用whiptail创建交互式菜单
    titlestr="Choose an option"
    backtitle="iTOP-Hi3516CV610 building script, http://www.topeet.com"
    menustr="Compile image | uboot | kernel | busybox | cleanall"

    # 计算终端尺寸（减去边距，适配菜单显示）
    TTY_X=$(($(stty size | awk '{print $2}') - 6))  # 终端宽度
    TTY_Y=$(($(stty size | awk '{print $1}') - 6))  # 终端高度

    # 第1页选项数组：[显示文本, 对应函数名]
    choose_page1=(
        "uboot"       "uboot"
        "kernel"      "kernel"
        "busybox"     "busybox"
	"all"         "all"
	"cleanall"    "cleanall"
	)

    # 显示whiptail菜单并获取用户选择
    OPTIONS=$(whiptail --title "${titlestr}" \
                       --backtitle "${backtitle}" \
                       --notags \
                       --menu "${menustr}" \
                       "${TTY_Y}" "${TTY_X}" $((TTY_Y - 8)) \
                       --cancel-button "Exit" \
                       --ok-button "Select" \
                       "${choose_page1[@]}" \
                       3>&1 1>&2 2>&3)  # 重定向输出以捕获选择结果
else
    # 命令行模式：直接使用输入参数作为选项
    OPTIONS="$@"
fi

# 检查并输出对应选项
if [ "$OPTIONS" == "uboot" ]; then
    build_uboot_and_image
elif [ "$OPTIONS" == "kernel" ]; then
    compile_kernel
elif [ "$OPTIONS" == "busybox" ]; then
    build_busybox
elif [ "$OPTIONS" == "all" ]; then
	build_all
elif [ "$OPTIONS" == "cleanall" ]; then
	cleanall
else
    echo "错误：未知选项 '$OPTIONS'"
    exit 1
fi
