ifeq ($(PARAM_FILE), )
    PARAM_FILE:=../../Makefile.param
    include $(PARAM_FILE)
endif

target_list=$(shell ls -d */ | sed "s;/;;g")
target = $(filter-out common rtsp_lib,$(target_list))
target_clean=$(addsuffix _clean,$(target))

.PHONY: clean all common common_clean $(target) $(target_clean)

all: $(target)
	@echo "~~~~~~~~~~~~~~Build All Sample SUCCESS~~~~~~~~~~~~~~"

clean: $(target_clean) common_clean
	@echo "~~~~~~~~~~~~~~Clean All Sample SUCCESS~~~~~~~~~~~~~~"

common:
	@echo "~~~~~~~~~~Start build $@ (RTSP: $(if $(RTSP_DEF),Enabled,Disabled))~~~~~~~~~~"
	@cd common && make clean
	@cd common && make RTSP_DEF="$(RTSP_DEF)"

common_clean:
	@echo "~~~~~~~~~~Start clean common~~~~~~~~~~"
	@cd common && make clean

svp:
	@echo "~~~~~~~~~~Start build svp (with RTSP)~~~~~~~~~~"
	@$(MAKE) common RTSP_DEF="-D__RTSP__"
	@cd svp/svp_npu && make RTSP_LIB=../../rtsp_lib

venc_rtsp:
	@echo "~~~~~~~~~~Start build venc_rtsp (with RTSP)~~~~~~~~~~"
	@$(MAKE) common RTSP_DEF="-D__RTSP__"
	@cd venc_rtsp && make clean && make

$(filter-out svp venc_rtsp,$(target)):
	@echo "~~~~~~~~~~Start build $@ (without RTSP)~~~~~~~~~~"
	@$(MAKE) common RTSP_DEF=""
	@cd $@ && make

svp_clean:
	@echo "~~~~~~~~~~Start clean svp~~~~~~~~~~"
	@cd svp && make clean
	@cd rtsp_lib && make clean

venc_rtsp_clean:
	@echo "~~~~~~~~~~Start clean svp~~~~~~~~~~"
	@cd venc_rtsp && make clean
	@cd rtsp_lib && make clean

$(filter-out svp_clean venc_rtsp_clean,$(target_clean)):
	@echo "~~~~~~~~~~Start clean $(subst _clean,,$@)~~~~~~~~~~"
	@cd $(subst _clean,,$@) && make clean