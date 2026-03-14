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
                ./configuvc.sh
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
