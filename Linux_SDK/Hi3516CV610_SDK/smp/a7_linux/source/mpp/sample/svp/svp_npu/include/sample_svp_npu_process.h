/*
  Copyright (c), 2001-2024, Shenshu Tech. Co., Ltd.
 */
#ifndef SAMPLE_SVP_NPU_PROCESS_H
#define SAMPLE_SVP_NPU_PROCESS_H

#include <stdlib.h>
#include <stdio.h>
#include <assert.h>
#include <time.h>
#include <sys/time.h>
#include <math.h>
#include "ot_type.h"
#include "yolo_common.h" // 确保能引用到 yolo_result_s
/* function : show the sample of acl resnet50 */
td_void sample_svp_npu_acl_resnet50(td_void);

/* function : show the sample of acl resnet50_multithread */
td_void sample_svp_npu_acl_resnet50_multi_thread(td_void);

/* function : show the sample of resnet50 dyanamic batch with mem cached */
td_void sample_svp_npu_acl_resnet50_dynamic_batch(td_void);

/* function : show the sample of lstm */
td_void sample_svp_npu_acl_lstm(td_void);

/* function : show the sample of preemption */
td_void sample_svp_npu_acl_preemption(td_void);

/* function : show the sample of aipp */
td_void sample_svp_npu_acl_aipp(td_void);

/* function : show the sample of e2e yolo */
td_void sample_svp_npu_acl_e2e_yolo(td_u32 index);

/* function : show the sample of e2e hrnet */
td_void sample_svp_npu_acl_e2e_hrnet(td_void);

/* function : show the sample of sign handle */
td_void sample_svp_npu_acl_handle_sig(td_void);

// [新增] 启动三级流水线的入口函数 (替代原来的 sample_svp_acl_to_venc)
td_void* sample_svp_pipeline_entry(td_void* args);

#endif
