cmd_/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/adc.o := /home/topeet/Linux/Hi3516CV610_SDK/prebuilts/gcc/linux-x86/arm/arm-v01c02-linux-musleabi-gcc/bin/arm-v01c02-linux-musleabi-gcc -Wp,-MMD,/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/.adc.o.d -nostdinc -isystem /home/topeet/Linux/Hi3516CV610_SDK/prebuilts/gcc/linux-x86/arm/arm-v01c02-linux-musleabi-gcc/bin/../lib/gcc/arm-linux-musleabi/10.3.0/include -I./arch/arm/include -I./arch/arm/include/generated  -I./include -I./arch/arm/include/uapi -I./arch/arm/include/generated/uapi -I./include/uapi -I./include/generated/uapi -include ./include/linux/kconfig.h -include ./include/linux/compiler_types.h -D__KERNEL__ -mlittle-endian -fmacro-prefix-map=./= -Wall -Wundef -Werror=strict-prototypes -Wno-trigraphs -fno-strict-aliasing -fno-common -fshort-wchar -fno-PIE -Werror=implicit-function-declaration -Werror=implicit-int -Werror=return-type -Wno-format-security -std=gnu89 -fno-dwarf2-cfi-asm -fno-ipa-sra -mabi=aapcs-linux -mfpu=vfp -funwind-tables -mthumb -Wa,-mimplicit-it=always -Wa,-mno-warn-deprecated -D__LINUX_ARM_ARCH__=7 -march=armv7-a -msoft-float -Uarm -fno-delete-null-pointer-checks -Wno-frame-address -Wno-format-truncation -Wno-format-overflow -Wno-address-of-packed-member -Os -fno-allow-store-data-races -Wframe-larger-than=1024 -fstack-protector-strong -Wimplicit-fallthrough -Wno-unused-but-set-variable -Wno-unused-const-variable -fomit-frame-pointer -Wdeclaration-after-statement -Wvla -Wno-pointer-sign -Wno-stringop-truncation -Wno-zero-length-bounds -Wno-array-bounds -Wno-stringop-overflow -Wno-restrict -Wno-maybe-uninitialized -fno-strict-overflow -fno-stack-check -fconserve-stack -Werror=date-time -Werror=incompatible-pointer-types -Werror=designated-init -Wno-packed-not-aligned -I/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/interdrv/ot_adc -I/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/interdrv/ot_adc/arch/hi3516cv610 -Wall -Wextra -Wno-unused-parameter -Wno-missing-field-initializers -Wno-sign-compare -fsigned-char -I/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include -I/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/platform/securec/include -I/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/out/include -I/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/out/include/exp_inc -Wno-date-time  -DMODULE  -DKBUILD_BASENAME='"adc"' -DKBUILD_MODNAME='"ot_adc"' -c -o /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/adc.o /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/interdrv/ot_adc/adc.c

source_/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/adc.o := /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/interdrv/ot_adc/adc.c

deps_/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/adc.o := \
  include/linux/kconfig.h \
    $(wildcard include/config/cc/version/text.h) \
    $(wildcard include/config/cpu/big/endian.h) \
    $(wildcard include/config/booger.h) \
    $(wildcard include/config/foo.h) \
  include/linux/compiler_types.h \
    $(wildcard include/config/have/arch/compiler/h.h) \
    $(wildcard include/config/enable/must/check.h) \
    $(wildcard include/config/cc/has/asm/inline.h) \
  include/linux/compiler_attributes.h \
  include/linux/compiler-gcc.h \
    $(wildcard include/config/arm64.h) \
    $(wildcard include/config/retpoline.h) \
    $(wildcard include/config/arch/use/builtin/bswap.h) \
    $(wildcard include/config/kcov.h) \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/interdrv/ot_adc/ot_adc.h \
  include/linux/types.h \
    $(wildcard include/config/have/uid16.h) \
    $(wildcard include/config/uid16.h) \
    $(wildcard include/config/arch/dma/addr/t/64bit.h) \
    $(wildcard include/config/phys/addr/t/64bit.h) \
    $(wildcard include/config/64bit.h) \
  include/uapi/linux/types.h \
  arch/arm/include/uapi/asm/types.h \
  include/asm-generic/int-ll64.h \
  include/uapi/asm-generic/int-ll64.h \
  arch/arm/include/generated/uapi/asm/bitsperlong.h \
  include/asm-generic/bitsperlong.h \
  include/uapi/asm-generic/bitsperlong.h \
  include/uapi/linux/posix_types.h \
  include/linux/stddef.h \
  include/uapi/linux/stddef.h \
  include/linux/compiler_types.h \
  arch/arm/include/uapi/asm/posix_types.h \
  include/uapi/asm-generic/posix_types.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/osal_ioctl.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/ot_osal.h \
    $(wildcard include/config/sec/core.h) \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/osal_list.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/osal_errno.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_atomic.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_debug.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_interrupt.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_mutex.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_task.h \
    $(wildcard include/config/kernel/mode/neon.h) \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_addr.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_barrier.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_device.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_wait.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_fileops.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_math.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_proc.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/osal_list.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_semaphore.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_spinlock.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_string.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_timer.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_rtc.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_wait.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_workqueue.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_cache.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_bitmap.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_completion.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_delaywork.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/osal/include/module/osal_rwlock.h \
  /home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/source/interdrv/ot_adc/arch/hi3516cv610/ot_adc_hal.h \

/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/adc.o: $(deps_/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/adc.o)

$(deps_/home/topeet/Linux/Hi3516CV610_SDK/smp/a7_linux/temp/source/interdrv/ot_adc/adc.o):
