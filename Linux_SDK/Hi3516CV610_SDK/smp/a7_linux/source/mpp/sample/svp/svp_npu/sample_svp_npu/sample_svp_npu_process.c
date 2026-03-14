/*
  Copyright (c), 2001-2024, Shenshu Tech. Co., Ltd.
 */
#include "sample_svp_npu_process.h"
#include <pthread.h>
#include <sys/prctl.h>
#include <unistd.h>
#include <math.h>
#include <sys/time.h>
#include "svp_acl_rt.h"
#include "svp_acl.h"
#include "svp_acl_ext.h"
#include "sample_common_svp.h"
#include "sample_common_svp_npu.h"
#include "sample_common_svp_npu_model.h"
#include "yolo_common.h"
#include <errno.h>
#include <sys/socket.h>

// -----------------------------------------------------------------------
// [Context] 引用全局变量
// -----------------------------------------------------------------------
typedef struct {
    char model_path[256];
    int class_num;
    char label_path[256];
    char target_ip[64];
    int mode;
    float conf_threshold;
    float nms_threshold;    // [New] 新增 NMS 阈值，必须与 main.c 保持一致
    int target_fps;
    int is_running;
    int cmd_sock;
    int video_sock;
    pthread_mutex_t mutex;
} AppContext;

extern AppContext g_app_ctx;
extern td_s32 sample_comm_venc_stop_get_stream(td_s32 chn_num);
extern void YUV_DrawBox(unsigned char *virt_addr, int stride, int height, int x, int y, int w, int h);

#define QUEUE_CAPACITY 3

// -----------------------------------------------------------------------
// [基础设施] 线程安全队列
// -----------------------------------------------------------------------
typedef struct {
    ot_video_frame_info frame;
    int vpss_grp;
    int vpss_chn;
} VpssFrameMsg;

typedef struct {
    void* buffer[QUEUE_CAPACITY];
    int head;
    int tail;
    int count;
    pthread_mutex_t mutex;
    pthread_cond_t cond_not_empty;
    pthread_cond_t cond_not_full;
    int is_stop;
} SafeQueue;

static void queue_init(SafeQueue* q) {
    q->head = 0; q->tail = 0; q->count = 0; q->is_stop = 0;
    pthread_mutex_init(&q->mutex, NULL);
    pthread_cond_init(&q->cond_not_empty, NULL);
    pthread_cond_init(&q->cond_not_full, NULL);
}

static void queue_destroy(SafeQueue* q) {
    pthread_mutex_destroy(&q->mutex);
    pthread_cond_destroy(&q->cond_not_empty);
    pthread_cond_destroy(&q->cond_not_full);
}

static void release_vpss_msg(void* ptr) {
    VpssFrameMsg* msg = (VpssFrameMsg*)ptr;
    if (msg) {
        ss_mpi_vpss_release_chn_frame(msg->vpss_grp, msg->vpss_chn, &msg->frame);
        free(msg);
    }
}

static void queue_push_overwrite(SafeQueue* q, void* item, void (*free_cb)(void*)) {
    pthread_mutex_lock(&q->mutex);
    if (q->count >= QUEUE_CAPACITY) {
        void* old_item = q->buffer[q->head];
        q->head = (q->head + 1) % QUEUE_CAPACITY;
        q->count--;
        if (free_cb) free_cb(old_item);
    }
    if (q->is_stop) { pthread_mutex_unlock(&q->mutex); return; }
    q->buffer[q->tail] = item;
    q->tail = (q->tail + 1) % QUEUE_CAPACITY;
    q->count++;
    pthread_cond_signal(&q->cond_not_empty);
    pthread_mutex_unlock(&q->mutex);
}

static void* queue_pop(SafeQueue* q) {
    pthread_mutex_lock(&q->mutex);
    while (q->count == 0 && !q->is_stop) {
        pthread_cond_wait(&q->cond_not_empty, &q->mutex);
    }
    if (q->count == 0 && q->is_stop) { pthread_mutex_unlock(&q->mutex); return NULL; }
    void* item = q->buffer[q->head];
    q->head = (q->head + 1) % QUEUE_CAPACITY;
    q->count--;
    pthread_cond_signal(&q->cond_not_full);
    pthread_mutex_unlock(&q->mutex);
    return item;
}

static void queue_stop(SafeQueue* q) {
    pthread_mutex_lock(&q->mutex);
    q->is_stop = 1;
    pthread_cond_broadcast(&q->cond_not_empty);
    pthread_cond_broadcast(&q->cond_not_full);
    pthread_mutex_unlock(&q->mutex);
}

// -----------------------------------------------------------------------
// 全局状态
// -----------------------------------------------------------------------
static SafeQueue g_queue_infer;
static SafeQueue g_queue_stream;
static yolo_result_s g_latest_result = {0};
static pthread_mutex_t g_result_lock = PTHREAD_MUTEX_INITIALIZER;

static ot_vb_pool_info g_svp_npu_vb_pool_info;
static td_void *g_svp_npu_vb_virt_addr = TD_NULL;
static ot_vb_pool_info g_svp_npu_base_vb_pool_info;
static td_void *g_svp_npu_base_vb_virt_addr = TD_NULL;

static pthread_t g_tid_capture, g_tid_inference, g_tid_stream;
static volatile td_bool g_pipeline_stop = TD_FALSE;
static td_bool g_svp_npu_thread_stop = TD_FALSE;
static pthread_t g_svp_npu_thread = 0;
static td_bool g_svp_npu_terminate_signal = TD_FALSE;

static sample_svp_npu_task_info g_svp_npu_task[SAMPLE_SVP_NPU_MAX_TASK_NUM] = {0};
static td_s32 g_svp_npu_dev_id = 0;
static sample_vi_cfg g_vi_config;
static ot_sample_svp_media_cfg g_svp_npu_media_cfg = {
    .svp_switch = {TD_TRUE},
    .pic_type = {PIC_2560X1440, PIC_CIF},
    .chn_num = OT_SVP_MAX_VPSS_CHN_NUM,
};

static sample_svp_npu_roi_info g_svp_npu_yolo_roi_info[12] = {
    {"reserve", "reserve"}, {"yolov1_nms", "yolov1_nms_"}, {"DetectionOut0_nms_3", "DetectionOut0_nms_3_"},
    {"detection_nms_2", "detection_nms_2_"}, {"detection_nms_2", "detection_nms_2_"}, {"output0_0", "output0_"},
    {"reserve", "reserve"}, {"output", "output_"}, {"output0_", "output0_0"}, {"reserve", "reserve"},
};

// -----------------------------------------------------------------------
// 辅助函数 (防止 undefined reference)
// -----------------------------------------------------------------------
static td_void sample_svp_npu_acl_terminate(td_void) {
    if (g_svp_npu_terminate_signal == TD_TRUE) printf("\033[0;31mprogram termination abnormally!\033[0;39m\n");
}

td_void sample_svp_npu_acl_handle_sig(td_void) {
    g_svp_npu_terminate_signal = TD_TRUE;
}

static td_void sample_svp_npu_acl_deinit(td_void) {
    svp_acl_rt_reset_device(g_svp_npu_dev_id);
    svp_acl_finalize();
    sample_common_svp_check_sys_exit();
}

static td_s32 sample_svp_npu_acl_init(const td_char *acl_config_path) {
    svp_acl_rt_run_mode run_mode;
    if (sample_common_svp_check_sys_init() != TD_TRUE) return TD_FAILURE;
    if (svp_acl_init(acl_config_path) != SVP_ACL_SUCCESS) return TD_FAILURE;
    if (svp_acl_rt_set_device(g_svp_npu_dev_id) != SVP_ACL_SUCCESS) { svp_acl_finalize(); return TD_FAILURE; }
    if (svp_acl_rt_get_run_mode(&run_mode) != SVP_ACL_SUCCESS || run_mode != SVP_ACL_DEVICE) {
        svp_acl_rt_reset_device(g_svp_npu_dev_id); svp_acl_finalize(); return TD_FAILURE;
    }
    return TD_SUCCESS;
}

static td_s32 sample_svp_npu_acl_dataset_init(td_u32 task_idx) {
    if (sample_common_svp_npu_create_input(&g_svp_npu_task[task_idx]) != TD_SUCCESS) return TD_FAILURE;
    if (sample_common_svp_npu_create_output(&g_svp_npu_task[task_idx]) != TD_SUCCESS) {
        sample_common_svp_npu_destroy_input(&g_svp_npu_task[task_idx]); return TD_FAILURE;
    }
    return TD_SUCCESS;
}

static td_void sample_svp_npu_acl_dataset_deinit(td_u32 task_idx) {
    sample_common_svp_npu_destroy_input(&g_svp_npu_task[task_idx]);
    sample_common_svp_npu_destroy_output(&g_svp_npu_task[task_idx]);
}

static td_void sample_svp_npu_acl_deinit_task(td_u32 task_num, td_u32 shared_work_buf_idx) {
    for (td_u32 task_idx = 0; task_idx < task_num; task_idx++) {
        sample_common_svp_npu_destroy_work_buf(&g_svp_npu_task[task_idx]);
        sample_common_svp_npu_destroy_task_buf(&g_svp_npu_task[task_idx]);
        sample_svp_npu_acl_dataset_deinit(task_idx);
        memset_s(&g_svp_npu_task[task_idx], sizeof(sample_svp_npu_task_cfg), 0, sizeof(sample_svp_npu_task_cfg));
    }
}

static td_s32 sample_svp_npu_acl_init_task(td_u32 task_num, td_bool is_share_work_buf, td_u32 shared_work_buf_idx) {
    for (td_u32 task_idx = 0; task_idx < task_num; task_idx++) {
        if (sample_svp_npu_acl_dataset_init(task_idx) != TD_SUCCESS) goto err;
        if (sample_common_svp_npu_create_task_buf(&g_svp_npu_task[task_idx]) != TD_SUCCESS) goto err;
        if (sample_common_svp_npu_create_work_buf(&g_svp_npu_task[task_idx]) != TD_SUCCESS) goto err;
    }
    return TD_SUCCESS;
err:
    sample_svp_npu_acl_deinit_task(task_num, shared_work_buf_idx); return TD_FAILURE;
}

static td_void sample_svp_npu_acl_set_detection_info(sample_svp_npu_detection_info *detection_info, td_u32 index) {
    detection_info->num_name = g_svp_npu_yolo_roi_info[index].roi_num_name;
    detection_info->roi_name = g_svp_npu_yolo_roi_info[index].roi_class_name;
    detection_info->has_background = TD_FALSE;
    g_svp_npu_media_cfg.pic_type[1] = PIC_BUTT;
    g_svp_npu_terminate_signal = TD_FALSE;
}

static td_void sample_svp_npu_acl_pause(td_void) {
    printf("---------------press Enter key to exit!---------------\n");
    if (g_svp_npu_terminate_signal == TD_TRUE) return;
    (td_void)getchar();
}

// -----------------------------------------------------------------------
// YOLO 算法函数
// -----------------------------------------------------------------------
static inline float sigmoid(float x) { return 1.0f / (1.0f + expf(-x)); }

static void parse_one_head(float *data, int grid_h, int grid_w, int stride,
                          const int *anchors, float conf_thresh,
                          yolo_result_s *res, int num_classes) {
    int num_anchors = 3;
    int step_w = 5 + num_classes;
    int step_h = grid_w * step_w;
    int step_a = grid_h * step_h;

    for (int a = 0; a < num_anchors; a++) {
        for (int y = 0; y < grid_h; y++) {
            for (int x = 0; x < grid_w; x++) {
                float *ptr = data + a * step_a + y * step_h + x * step_w;
                float obj_conf = sigmoid(ptr[4]);
                if (obj_conf < conf_thresh) continue;

                float max_cls_conf = 0; int max_cls_id = -1;
                for (int c = 0; c < num_classes; c++) {
                    float s = sigmoid(ptr[5 + c]);
                    if (s > max_cls_conf) { max_cls_conf = s; max_cls_id = c; }
                }

                float final_score = obj_conf * max_cls_conf;
                if (final_score < conf_thresh) continue;
                if (res->box_num >= 64) return;

                yolo_box_s *box = &res->boxes[res->box_num++];
                box->x = (sigmoid(ptr[0]) * 2.0f - 0.5f + x) * stride;
                box->y = (sigmoid(ptr[1]) * 2.0f - 0.5f + y) * stride;
                float bw = sigmoid(ptr[2]) * 2.0f; float bh = sigmoid(ptr[3]) * 2.0f;
                box->w = bw * bw * anchors[a * 2]; box->h = bh * bh * anchors[a * 2 + 1];
                box->score = final_score; box->class_id = max_cls_id;
            }
        }
    }
}

static float calc_iou(yolo_box_s *a, yolo_box_s *b) {
    float xx1 = fmaxf(a->x - a->w / 2, b->x - b->w / 2);
    float yy1 = fmaxf(a->y - a->h / 2, b->y - b->h / 2);
    float xx2 = fminf(a->x + a->w / 2, b->x + b->w / 2);
    float yy2 = fminf(a->y + a->h / 2, b->y + b->h / 2);
    float inter = fmaxf(0, xx2 - xx1) * fmaxf(0, yy2 - yy1);
    return inter / (a->w * a->h + b->w * b->h - inter + 1e-6);
}

static void yolo_nms(yolo_result_s *res, float iou_thresh) {
    if (res->box_num <= 0) return;
    for (int i = 0; i < res->box_num - 1; i++) {
        for (int j = 0; j < res->box_num - i - 1; j++) {
            if (res->boxes[j].score < res->boxes[j + 1].score) {
                yolo_box_s temp = res->boxes[j]; res->boxes[j] = res->boxes[j + 1]; res->boxes[j + 1] = temp;
            }
        }
    }
    int keep[64]; for (int i = 0; i < 64; i++) keep[i] = 1;
    int valid = 0; yolo_box_s final[64];
    for (int i = 0; i < res->box_num; i++) {
        if (!keep[i]) continue;
        final[valid++] = res->boxes[i];
        for (int j = i + 1; j < res->box_num; j++) {
            if (keep[j] && res->boxes[j].class_id == res->boxes[i].class_id && calc_iou(&res->boxes[i], &res->boxes[j]) > iou_thresh) keep[j] = 0;
        }
    }
    res->box_num = valid; memcpy(res->boxes, final, sizeof(yolo_box_s) * valid);
}

// -----------------------------------------------------------------------
// [线程] 采集 -> 推理 -> 推流
// -----------------------------------------------------------------------
static void* thread_capture(void* arg) {
    prctl(PR_SET_NAME, "Pipeline_Cap", 0, 0, 0);
    td_s32 ret;
    struct timeval start_time, end_time;

    printf("📸 [Capture] Thread Started.\n");
    while (!g_pipeline_stop) {
        gettimeofday(&start_time, NULL);

        VpssFrameMsg* msg_infer = malloc(sizeof(VpssFrameMsg));
        ret = ss_mpi_vpss_get_chn_frame(0, OT_VPSS_CHN1, &msg_infer->frame, 2000);
        if (ret != TD_SUCCESS) { free(msg_infer); continue; }
        msg_infer->vpss_grp = 0; msg_infer->vpss_chn = OT_VPSS_CHN1;

        VpssFrameMsg* msg_stream = malloc(sizeof(VpssFrameMsg));
        ret = ss_mpi_vpss_get_chn_frame(0, OT_VPSS_CHN0, &msg_stream->frame, 2000);
        if (ret != TD_SUCCESS) {
            ss_mpi_vpss_release_chn_frame(0, OT_VPSS_CHN1, &msg_infer->frame);
            free(msg_infer); free(msg_stream); continue;
        }
        msg_stream->vpss_grp = 0; msg_stream->vpss_chn = OT_VPSS_CHN0;

        queue_push_overwrite(&g_queue_stream, msg_stream, release_vpss_msg);
        queue_push_overwrite(&g_queue_infer, msg_infer, release_vpss_msg);

        gettimeofday(&end_time, NULL);
        long elapsed_us = (end_time.tv_sec - start_time.tv_sec) * 1000000 + (end_time.tv_usec - start_time.tv_usec);

        int fps = 25;
        pthread_mutex_lock(&g_app_ctx.mutex); fps = g_app_ctx.target_fps; pthread_mutex_unlock(&g_app_ctx.mutex);
        if (fps <= 0) fps = 25;
        long target_us = 1000000 / fps;

        if (elapsed_us < target_us) usleep(target_us - elapsed_us);
    }
    return NULL;
}

static void* thread_inference(void* arg) {
    prctl(PR_SET_NAME, "Pipeline_Infer", 0, 0, 0);
    td_s32 ret;
    td_void *virt_addr = TD_NULL;

    printf("🧠 [Inference] Thread Started.\n");
    svp_acl_rt_set_device(g_svp_npu_dev_id);

    const int anchors_p5[] = {116, 90, 156, 198, 373, 326};
    const int anchors_p4[] = {30, 61, 62, 45, 59, 119};
    const int anchors_p3[] = {10, 13, 16, 30, 33, 23};

    int correct_class_num = g_app_ctx.class_num;
    if (correct_class_num <= 0) correct_class_num = 80;

    while (!g_pipeline_stop) {
        VpssFrameMsg* input = (VpssFrameMsg*)queue_pop(&g_queue_infer);
        if (!input) break;

        float current_conf = 0.5f;
        float current_nms = 0.45f; // [New]
        pthread_mutex_lock(&g_app_ctx.mutex);
        current_conf = g_app_ctx.conf_threshold;
        current_nms = g_app_ctx.nms_threshold; // [New] 读取动态配置
        int is_running = g_app_ctx.is_running;
        pthread_mutex_unlock(&g_app_ctx.mutex);

        if (!is_running) {
            release_vpss_msg(input); continue;
        }

        td_u32 size = (td_u32)(input->frame.video_frame.height * input->frame.video_frame.stride[0] * 3 / 2);
        virt_addr = g_svp_npu_vb_virt_addr + (input->frame.video_frame.phys_addr[0] - g_svp_npu_vb_pool_info.pool_phy_addr);

        ret = sample_common_svp_npu_update_input_data_buffer_info(virt_addr, size, input->frame.video_frame.stride[0], 0, &g_svp_npu_task[0]);

        if (ret == TD_SUCCESS) {
            ret = sample_common_svp_npu_model_execute(&g_svp_npu_task[0]);
            if (ret == TD_SUCCESS) {
                yolo_result_s local_result = {0};
                svp_acl_mdl_dataset *ds = g_svp_npu_task[0].output_dataset;
                for (size_t i = 0; i < svp_acl_mdl_get_dataset_num_buffers(ds); i++) {
                    svp_acl_data_buffer *buf = svp_acl_mdl_get_dataset_buffer(ds, i);
                    float *data = (float *)svp_acl_get_data_buffer_addr(buf);
                    size_t len = svp_acl_get_data_buffer_size(buf);
                    if (len >= 600000) parse_one_head(data, 80, 80, 8, anchors_p3, current_conf, &local_result, correct_class_num);
                    else if (len >= 150000) parse_one_head(data, 40, 40, 16, anchors_p4, current_conf, &local_result, correct_class_num);
                    else parse_one_head(data, 20, 20, 32, anchors_p5, current_conf, &local_result, correct_class_num);
                }

                // [New] 使用动态 NMS 阈值
                yolo_nms(&local_result, current_nms);

                pthread_mutex_lock(&g_result_lock);
                g_latest_result = local_result;
                pthread_mutex_unlock(&g_result_lock);
            }
        }
        release_vpss_msg(input);
    }
    return NULL;
}

// [核心修复] thread_stream: 增加推流逻辑
static void* thread_stream(void* arg) {
    prctl(PR_SET_NAME, "Pipeline_Stream", 0, 0, 0);
    td_s32 ret;
    char json_buf[1024];

    // VENC 流相关变量
    ot_venc_stream stream;
    ot_venc_chn_status status;
    ot_venc_pack *pack;

    static int frame_count = 0;
    static struct timeval last_time;
    static float current_real_fps = 0.0f;
    gettimeofday(&last_time, NULL);

    printf("📡 [Stream] Thread Started.\n");

    while (!g_pipeline_stop) {
        VpssFrameMsg* msg = (VpssFrameMsg*)queue_pop(&g_queue_stream);
        if (!msg) break;

        // 1. 计算 FPS
        frame_count++;
        struct timeval now;
        gettimeofday(&now, NULL);
        double elapsed = (now.tv_sec - last_time.tv_sec) + (now.tv_usec - last_time.tv_usec) / 1000000.0;
        if (elapsed >= 1.0) {
            current_real_fps = frame_count / elapsed;
            frame_count = 0;
            last_time = now;
        }

        // 2. 获取 AI 结果并画框
        yolo_result_s current_result;
        pthread_mutex_lock(&g_result_lock);
        current_result = g_latest_result;
        pthread_mutex_unlock(&g_result_lock);

        if (g_svp_npu_base_vb_virt_addr && current_result.box_num > 0) {
             unsigned char *base_addr = (unsigned char *)g_svp_npu_base_vb_virt_addr +
                (msg->frame.video_frame.phys_addr[0] - g_svp_npu_base_vb_pool_info.pool_phy_addr);

             td_u32 width = msg->frame.video_frame.width ? msg->frame.video_frame.width : 2560;
             td_u32 height = msg->frame.video_frame.height ? msg->frame.video_frame.height : 1440;
             float sx = (float)width/640.0f; float sy = (float)height/640.0f;

             for (int i=0; i<current_result.box_num; i++) {
                 yolo_box_s *b = &current_result.boxes[i];
                 YUV_DrawBox(base_addr, msg->frame.video_frame.stride[0], height,
                    (int)((b->x - b->w/2)*sx), (int)((b->y - b->h/2)*sy), (int)(b->w*sx), (int)(b->h*sy));
             }
        }

        // 3. 发送 JSON
        int sock = -1;
        pthread_mutex_lock(&g_app_ctx.mutex);
        sock = g_app_ctx.cmd_sock;
        pthread_mutex_unlock(&g_app_ctx.mutex);

        if (sock > 0 && current_result.box_num > 0) {
            int off = snprintf(json_buf, sizeof(json_buf), "{\"fps\":%.1f, \"objs\":[", current_real_fps);
            for(int i=0; i<current_result.box_num; i++) {
                yolo_box_s *b = &current_result.boxes[i];
                int x = (int)(b->x - b->w/2);
                int y = (int)(b->y - b->h/2);

                off += snprintf(json_buf+off, sizeof(json_buf)-off,
                    "{\"id\":%d,\"prob\":%.2f,\"rect\":[%d,%d,%d,%d]}%s",
                    b->class_id, b->score, x, y, (int)b->w, (int)b->h,
                    (i == current_result.box_num - 1) ? "" : ",");
            }
            snprintf(json_buf+off, sizeof(json_buf)-off, "]}\n");
            send(sock, json_buf, strlen(json_buf), MSG_NOSIGNAL);
        }

        // 4. 发送视频流到 VENC 并获取结果
        if (g_svp_npu_media_cfg.svp_switch.is_venc_open) {
            // A. 发送 Raw 帧
            ret = ss_mpi_venc_send_frame(0, &msg->frame, 0);
            if (ret != TD_SUCCESS) {
                // quiet error
            }

            // B. [Fix] 获取编码后的流并发送 TCP
            int video_sock = -1;
            pthread_mutex_lock(&g_app_ctx.mutex); video_sock = g_app_ctx.video_sock; pthread_mutex_unlock(&g_app_ctx.mutex);

            // 无论有没有客户端，都要 drain，防止 buffer 满
            stream.pack = NULL;
            ret = ss_mpi_venc_query_status(0, &status);
            if (ret == TD_SUCCESS && status.cur_packs > 0) {
                stream.pack = (ot_venc_pack *)malloc(sizeof(ot_venc_pack) * status.cur_packs);
                stream.pack_cnt = status.cur_packs;

                ret = ss_mpi_venc_get_stream(0, &stream, 20); // 20ms wait
                if (ret == TD_SUCCESS) {
                    if (video_sock > 0) {
                        for (int i = 0; i < stream.pack_cnt; i++) {
                            pack = &stream.pack[i];
                            int len = pack->len - pack->offset;
                            send(video_sock, pack->addr + pack->offset, len, MSG_NOSIGNAL);
                        }
                    }
                    ss_mpi_venc_release_stream(0, &stream);
                }
                free(stream.pack);
            }
        }
        release_vpss_msg(msg);
    }
    printf("📡 [Stream] Thread Exit.\n");
    return NULL;
}

td_void* sample_svp_pipeline_entry(td_void* args) {
    td_u32 size, stride; td_u8 *data = TD_NULL;
    printf("🚀 [Pipeline] Initializing (Async Mode)...\n");
    svp_acl_rt_set_device(g_svp_npu_dev_id);

    // 启动 VENC 通道
    ot_venc_start_param start_param;
    start_param.recv_pic_num = -1;
    td_s32 ret = ss_mpi_venc_start_chn(0, &start_param);
    if (ret != TD_SUCCESS) printf("⚠️ VENC Start Ret: %#x\n", ret);
    else printf("✅ VENC Channel 0 Started.\n");

    if (!g_svp_npu_vb_virt_addr) {
        ss_mpi_vb_get_pool_info(g_svp_npu_media_cfg.vb_pool[OT_VPSS_CHN1], &g_svp_npu_vb_pool_info);
        g_svp_npu_vb_virt_addr = ss_mpi_sys_mmap(g_svp_npu_vb_pool_info.pool_phy_addr, g_svp_npu_vb_pool_info.pool_size);
    }
    if (!g_svp_npu_base_vb_virt_addr) {
        ss_mpi_vb_get_pool_info(g_svp_npu_media_cfg.vb_pool[OT_VPSS_CHN0], &g_svp_npu_base_vb_pool_info);
        g_svp_npu_base_vb_virt_addr = ss_mpi_sys_mmap(g_svp_npu_base_vb_pool_info.pool_phy_addr, g_svp_npu_base_vb_pool_info.pool_size);
    }
    if (sample_common_svp_npu_get_input_data_buffer_info(&g_svp_npu_task[0], 0, &data, &size, &stride) != TD_SUCCESS) return NULL;

    queue_init(&g_queue_infer);
    queue_init(&g_queue_stream);
    g_pipeline_stop = TD_FALSE;

    pthread_create(&g_tid_capture, NULL, thread_capture, NULL);
    pthread_create(&g_tid_inference, NULL, thread_inference, NULL);
    pthread_create(&g_tid_stream, NULL, thread_stream, NULL);

    while (g_svp_npu_thread_stop == TD_FALSE) usleep(100000);

    g_pipeline_stop = TD_TRUE;
    queue_stop(&g_queue_infer);
    queue_stop(&g_queue_stream);
    pthread_join(g_tid_capture, NULL);
    pthread_join(g_tid_inference, NULL);
    pthread_join(g_tid_stream, NULL);
    queue_destroy(&g_queue_infer);
    queue_destroy(&g_queue_stream);

    sample_common_svp_npu_update_input_data_buffer_info(data, size, stride, 0, &g_svp_npu_task[0]);
    if (g_svp_npu_vb_virt_addr) ss_mpi_sys_munmap(g_svp_npu_vb_virt_addr, g_svp_npu_vb_pool_info.pool_size);
    if (g_svp_npu_base_vb_virt_addr) ss_mpi_sys_munmap(g_svp_npu_base_vb_virt_addr, g_svp_npu_base_vb_pool_info.pool_size);
    svp_acl_rt_reset_device(g_svp_npu_dev_id);
    return NULL;
}

td_void sample_svp_npu_acl_e2e_yolo(td_u32 index) {
    td_s32 ret;
    td_char om_model_path[256] = {0};
    sample_svp_npu_detection_info detection_info = {0};

    // 使用全局配置中的路径 (防止硬编码)
    strncpy(om_model_path, g_app_ctx.model_path, 255);

    sample_svp_npu_acl_set_detection_info(&detection_info, index);

    if (g_svp_npu_terminate_signal == TD_FALSE) {
        if (sample_svp_npu_acl_init(TD_NULL) != TD_SUCCESS) return;
        if (sample_common_svp_npu_load_model(om_model_path, 0, TD_FALSE) != TD_SUCCESS) goto end0;
        if (sample_common_svp_npu_get_input_resolution(0, 0, &g_svp_npu_media_cfg.pic_size[1]) != TD_SUCCESS) goto end1;
        if (sample_common_svp_npu_start_vi_vpss_venc(&g_vi_config, &g_svp_npu_media_cfg) != TD_SUCCESS) goto end1;

        // 解绑 + 杀线程 + 恢复 Chn0
        {
            ot_mpp_chn src = {OT_ID_VPSS, 0, 0};
            ot_mpp_chn dst = {OT_ID_VENC, 0, 0};
            ss_mpi_sys_unbind(&src, &dst);
        }
        sample_comm_venc_stop_get_stream(0);
        sample_comm_venc_stop_get_stream(1);

        g_svp_npu_task[0].cfg.max_batch_num = 1;
        g_svp_npu_task[0].cfg.dynamic_batch_num = 1;
        g_svp_npu_task[0].cfg.total_t = 0;
        g_svp_npu_task[0].cfg.is_cached = TD_TRUE;
        g_svp_npu_task[0].cfg.model_idx = 0;
        if (sample_svp_npu_acl_init_task(1, TD_FALSE, 0) != TD_SUCCESS) goto end2;

        g_svp_npu_thread_stop = TD_FALSE;
        if (pthread_create(&g_svp_npu_thread, 0, sample_svp_pipeline_entry, NULL) != 0) goto end3;

        printf("---------------press Enter key to exit!---------------\n");
        getchar();

        g_svp_npu_thread_stop = TD_TRUE;
        pthread_join(g_svp_npu_thread, TD_NULL);
    }
end3: sample_svp_npu_acl_deinit_task(1, 0);
end2: sample_common_svp_destroy_vb_stop_vi_vpss_venc(&g_vi_config, &g_svp_npu_media_cfg);
end1: sample_common_svp_npu_unload_model(0);
end0: sample_svp_npu_acl_deinit(); sample_svp_npu_acl_terminate();
}

ot_sample_svp_media_cfg *sample_svp_npu_get_media_cfg(td_void) { return &g_svp_npu_media_cfg; }
td_s32 *sample_svp_npu_get_device_id(td_void) { return &g_svp_npu_dev_id; }
sample_svp_npu_task_info *sample_svp_npu_get_task_info(int task_idx) { return &g_svp_npu_task[task_idx]; }
td_void sample_svp_npu_acl_resnet50(td_void) {}
td_void sample_svp_npu_acl_resnet50_multi_thread(td_void) {}
td_void sample_svp_npu_acl_resnet50_dynamic_batch(td_void) {}
td_void sample_svp_npu_acl_lstm(td_void) {}
td_void sample_svp_npu_acl_preemption(td_void) {}
td_void sample_svp_npu_acl_aipp(td_void) {}
td_void sample_svp_min_capture_stream(td_void) {}