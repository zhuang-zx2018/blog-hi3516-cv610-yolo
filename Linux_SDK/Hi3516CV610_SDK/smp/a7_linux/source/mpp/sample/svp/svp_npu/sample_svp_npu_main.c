/*
  Copyright (c), 2001-2024, Shenshu Tech. Co., Ltd.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <errno.h>
#include <stdbool.h> // 引入 bool

#include "securec.h"
#include "sample_svp_npu_process.h"

// [Config] 统一配置文件路径
#define CONFIG_PATH "/root/module_config.txt"

// 占位符，防止链接错误
#include "rtsp_demo.h"
rtsp_demo_handle g_rtsplive = NULL;
rtsp_session_handle session = NULL;

// =======================================================================
// [Context] 全局共享上下文
// =======================================================================
// ⚠️ 注意：请确保此结构体与 process.c 中的定义完全一致！
typedef struct {
    char model_path[256];
    int class_num;
    char label_path[256];
    char target_ip[64];
    int mode;

    float conf_threshold;   // 置信度阈值
    float nms_threshold;    // [New] NMS 阈值
    int target_fps;         // 目标 FPS
    int is_running;         // 运行开关 (1=Running, 0=Paused)

    int cmd_sock;           // 指令 Socket FD
    int video_sock;         // 视频 Socket FD
    pthread_mutex_t mutex;  // 保护锁
} AppContext;

// 全局实例初始化
AppContext g_app_ctx = {
    .conf_threshold = 0.5f,
    .nms_threshold = 0.45f, // 默认 NMS
    .target_fps = 25,
    .is_running = 1,
    .cmd_sock = -1,
    .video_sock = -1,
    .mode = 3
};

// =======================================================================
// [配置持久化] Load / Save
// =======================================================================
void save_config() {
    FILE *fp = fopen(CONFIG_PATH, "w");
    if (fp) {
        pthread_mutex_lock(&g_app_ctx.mutex);
        fprintf(fp, "conf=%.2f\n", g_app_ctx.conf_threshold);
        fprintf(fp, "nms=%.2f\n", g_app_ctx.nms_threshold);
        fprintf(fp, "fps=%d\n", g_app_ctx.target_fps);
        // 可以根据需要添加更多字段
        pthread_mutex_unlock(&g_app_ctx.mutex);
        fclose(fp);
        printf("💾 [Config] Saved to %s\n", CONFIG_PATH);
    } else {
        perror("❌ [Config] Save failed");
    }
}

void load_config() {
    FILE *fp = fopen(CONFIG_PATH, "r");
    if (fp) {
        char line[128];
        pthread_mutex_lock(&g_app_ctx.mutex);
        while (fgets(line, sizeof(line), fp)) {
            float val_f; int val_i;
            if (sscanf(line, "conf=%f", &val_f) == 1) g_app_ctx.conf_threshold = val_f;
            else if (sscanf(line, "nms=%f", &val_f) == 1) g_app_ctx.nms_threshold = val_f;
            else if (sscanf(line, "fps=%d", &val_i) == 1) g_app_ctx.target_fps = val_i;
        }
        pthread_mutex_unlock(&g_app_ctx.mutex);
        fclose(fp);
        printf("📂 [Config] Loaded: Conf=%.2f, NMS=%.2f, FPS=%d\n",
               g_app_ctx.conf_threshold, g_app_ctx.nms_threshold, g_app_ctx.target_fps);
    } else {
        printf("⚠️ [Config] Not found, using defaults.\n");
        save_config(); // 创建默认文件
    }
}

// =======================================================================
// [网络] 基础函数
// =======================================================================
static int create_server_socket(int port) {
    int server_fd;
    struct sockaddr_in address;
    int opt = 1;

    if ((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0) {
        perror("socket failed");
        return -1;
    }
    // 端口复用
    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt))) {
        perror("setsockopt");
        close(server_fd);
        return -1;
    }
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("bind failed");
        close(server_fd);
        return -1;
    }
    if (listen(server_fd, 3) < 0) {
        perror("listen");
        close(server_fd);
        return -1;
    }
    return server_fd;
}

// [线程 1] 8889: 文本交互 (CMD)
// 负责接收指令，更新 g_app_ctx
static void* tcp_command_thread(void* arg) {
    int server_fd = create_server_socket(8889);
    if (server_fd < 0) return NULL;

    printf("🚀 [CMD] Listening on 8889...\n");
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buffer[1024] = {0};

    while (1) {
        // 阻塞等待连接
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) { usleep(100000); continue; }

        printf("🔗 [CMD] Client connected\n");

        // 更新全局 FD
        pthread_mutex_lock(&g_app_ctx.mutex);
        g_app_ctx.cmd_sock = new_socket;
        pthread_mutex_unlock(&g_app_ctx.mutex);

        while(1) {
            memset(buffer, 0, 1024);
            int valread = recv(new_socket, buffer, 1024, 0);

            if (valread <= 0) {
                printf("🔌 [CMD] Client disconnected\n");
                close(new_socket);
                pthread_mutex_lock(&g_app_ctx.mutex);
                g_app_ctx.cmd_sock = -1;
                pthread_mutex_unlock(&g_app_ctx.mutex);
                break;
            }

            // === 指令解析逻辑 ===
            char response[256] = {0};
            char *p = NULL;
            bool config_changed = false;

            // (1) set_conf
            if ((p = strstr(buffer, "\"set_conf\"")) && (p = strstr(buffer, "\"val\":"))) {
                float val = atof(p + 6);
                if (val > 0.0 && val <= 1.0) {
                    pthread_mutex_lock(&g_app_ctx.mutex);
                    g_app_ctx.conf_threshold = val;
                    pthread_mutex_unlock(&g_app_ctx.mutex);
                    config_changed = true;
                    fprintf(stderr, "⚙️ [CMD] Conf set to %.2f\n", val);
                    snprintf(response, sizeof(response), "{\"ack\":\"set_conf\",\"val\":%.2f}\n", val);
                }
            }
            // (2) set_nms
            else if ((p = strstr(buffer, "\"set_nms\"")) && (p = strstr(buffer, "\"val\":"))) {
                float val = atof(p + 6);
                if (val > 0.0 && val <= 1.0) {
                    pthread_mutex_lock(&g_app_ctx.mutex);
                    g_app_ctx.nms_threshold = val;
                    pthread_mutex_unlock(&g_app_ctx.mutex);
                    config_changed = true;
                    fprintf(stderr, "⚙️ [CMD] NMS set to %.2f\n", val);
                    snprintf(response, sizeof(response), "{\"ack\":\"set_nms\",\"val\":%.2f}\n", val);
                }
            }
            // (3) set_fps
            else if ((p = strstr(buffer, "\"set_fps\"")) && (p = strstr(buffer, "\"val\":"))) {
                int val = atoi(p + 6);
                if (val >= 1 && val <= 60) {
                    pthread_mutex_lock(&g_app_ctx.mutex);
                    g_app_ctx.target_fps = val;
                    pthread_mutex_unlock(&g_app_ctx.mutex);
                    config_changed = true;
                    fprintf(stderr, "⚙️ [CMD] FPS set to %d\n", val);
                    snprintf(response, sizeof(response), "{\"ack\":\"set_fps\",\"val\":%d}\n", val);
                }
            }
            // (4) stop/start (val=1: stop/pause, val=0: start/resume)
            else if ((p = strstr(buffer, "\"stop\"")) && (p = strstr(buffer, "\"val\":"))) {
                int val = atoi(p + 6);
                int is_running = (val == 1) ? 0 : 1;

                pthread_mutex_lock(&g_app_ctx.mutex);
                g_app_ctx.is_running = is_running;
                pthread_mutex_unlock(&g_app_ctx.mutex);

                fprintf(stderr, "⚙️ [CMD] Inference %s\n", is_running ? "RESUMED" : "PAUSED");
                snprintf(response, sizeof(response), "{\"ack\":\"stop\",\"val\":%d}\n", val);
            }
            // (5) reboot
            else if (strstr(buffer, "\"cmd\":\"reboot\"")) {
                const char* msg = "{\"ack\":\"rebooting\"}\n";
                send(new_socket, msg, strlen(msg), MSG_NOSIGNAL);
                fprintf(stderr, "⚠️ [CMD] Rebooting system...\n");
                sleep(1);
                system("sync; reboot");
            }
            // (6) ping
            else if (strstr(buffer, "\"cmd\":\"ping\"")) {
                snprintf(response, sizeof(response), "{\"ack\":\"pong\",\"conf\":%.2f,\"nms\":%.2f,\"fps\":%d}\n",
                         g_app_ctx.conf_threshold, g_app_ctx.nms_threshold, g_app_ctx.target_fps);
            }

            // 保存配置
            if (config_changed) {
                save_config();
            }

            // 发送回应
            if (strlen(response) > 0) {
                send(new_socket, response, strlen(response), MSG_NOSIGNAL);
            }
        }
    }
    return NULL;
}

// [线程 2] 8888: 视频流连接管理 (Video Manager)
// 注意：这个线程只负责 accept 连接，不负责发送数据！
// 数据发送由主循环 (process.c) 通过 g_app_ctx.video_sock 完成
static void* tcp_video_thread(void* arg) {
    int server_fd = create_server_socket(8888);
    if (server_fd < 0) return NULL;

    printf("🎥 [Video] Listening on 8888...\n");
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    while (1) {
        int new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (new_socket < 0) { usleep(100000); continue; }

        printf("🔗 [Video] Client connected\n");

        // 增大发送缓冲区，减少阻塞概率
        int sndbuf = 1024 * 1024; // 1MB
        setsockopt(new_socket, SOL_SOCKET, SO_SNDBUF, &sndbuf, sizeof(sndbuf));

        // 更新全局 FD，通知主循环开始推流
        pthread_mutex_lock(&g_app_ctx.mutex);
        g_app_ctx.video_sock = new_socket;
        pthread_mutex_unlock(&g_app_ctx.mutex);

        // 阻塞读取，直到断开 (recv 返回 0 或 -1)
        // 我们不需要读取客户端发来的任何数据，只需要知道它什么时候断开
        char probe;
        while (recv(new_socket, &probe, 1, MSG_PEEK) > 0) {
            sleep(1); // 每秒检查一次连接状态
        }

        printf("🔌 [Video] Client disconnected\n");
        close(new_socket);

        // 更新全局 FD，通知主循环停止推流
        pthread_mutex_lock(&g_app_ctx.mutex);
        g_app_ctx.video_sock = -1;
        pthread_mutex_unlock(&g_app_ctx.mutex);
    }
    return NULL;
}

// [线程 3] 9000: OTA 升级
// 独立运行，不干扰主业务
static void* tcp_ota_thread(void* arg) {
    int server_fd = create_server_socket(9000);
    if (server_fd < 0) return NULL;

    printf("📦 [OTA] Listening on 9000...\n");
    struct sockaddr_in address;
    int addrlen = sizeof(address);
    char buf[4096];
    const char* ota_temp_path = "/mnt/update_temp.tar";

    while (1) {
        int client_sock = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen);
        if (client_sock < 0) continue;

        printf("🔗 [OTA] Receiving update...\n");
        FILE *fp = fopen(ota_temp_path, "wb");
        if (!fp) {
            perror("OTA File open failed");
            close(client_sock);
            continue;
        }

        int total_bytes = 0;
        while(1) {
            int len = recv(client_sock, buf, sizeof(buf), 0);
            if (len <= 0) break;
            fwrite(buf, 1, len, fp);
            total_bytes += len;
        }
        fclose(fp);
        close(client_sock);

        printf("✅ [OTA] Received %d bytes. Installing...\n", total_bytes);

        if (total_bytes > 10240) {
            // 简单的解压脚本
            char cmd[256];
            snprintf(cmd, sizeof(cmd), "tar -xvf %s -C /", ota_temp_path);
            system(cmd);

            // 赋予权限并重启
            system("chmod +x /root/sample_svp_npu_main");
            remove(ota_temp_path);

            printf("✅ [OTA] Installed. Rebooting...\n");
            sleep(2);
            system("reboot");
        } else {
            printf("❌ [OTA] File too small.\n");
            remove(ota_temp_path);
        }
    }
    return NULL;
}

#ifndef __LITEOS__
static td_void sample_svp_npu_handle_sig(td_s32 signo) {
    if (signo == SIGINT || signo == SIGTERM) sample_svp_npu_acl_handle_sig();
}
#endif

int main(int argc, char *argv[]) {
#ifndef __LITEOS__
    struct sigaction sa;
    (td_void)memset_s(&sa, sizeof(struct sigaction), 0, sizeof(struct sigaction));
    sa.sa_handler = sample_svp_npu_handle_sig;
    sa.sa_flags = 0;
    sigaction(SIGINT, &sa, NULL);
    sigaction(SIGTERM, &sa, NULL);
#endif

    if (argc != 6) {
        printf("Usage: %s <model_path> <class_num> <label_path> <target_ip> <mode>\n", argv[0]);
        return -1;
    }

    // 1. 初始化配置
    pthread_mutex_init(&g_app_ctx.mutex, NULL);
    strncpy(g_app_ctx.model_path, argv[1], sizeof(g_app_ctx.model_path)-1);
    g_app_ctx.class_num = atoi(argv[2]); // 这里是 3
    strncpy(g_app_ctx.label_path, argv[3], sizeof(g_app_ctx.label_path)-1);
    strncpy(g_app_ctx.target_ip, argv[4], sizeof(g_app_ctx.target_ip)-1);
    g_app_ctx.mode = atoi(argv[5]);

    // [New] 加载配置文件，覆盖默认值
    load_config();

    printf("🛠️ [Config] Model: %s, Classes: %d, Mode: %d\n", g_app_ctx.model_path, g_app_ctx.class_num, g_app_ctx.mode);

    // 2. 启动辅助线程 (CMD, VideoMgr, OTA)
    if (g_app_ctx.mode == 3) {
        pthread_t tid_cmd, tid_video, tid_ota;
        pthread_attr_t attr;
        pthread_attr_init(&attr);
        pthread_attr_setstacksize(&attr, 64 * 1024); // 节省内存

        pthread_create(&tid_cmd, &attr, tcp_command_thread, NULL);
        pthread_detach(tid_cmd); // 分离线程，主线程不需要 join 它们

        pthread_create(&tid_video, &attr, tcp_video_thread, NULL);
        pthread_detach(tid_video);

        pthread_create(&tid_ota, &attr, tcp_ota_thread, NULL);
        pthread_detach(tid_ota);

        pthread_attr_destroy(&attr);
        printf("✅ Services Started (8888/8889/9000).\n");
    }

    // 3. 进入主业务
    sample_svp_npu_acl_e2e_yolo(0);

    return 0;
}