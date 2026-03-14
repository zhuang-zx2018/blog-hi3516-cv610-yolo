#include "yolo_common.h"


// 辅助函数：画水平线 (只修改 Y 分量，即修改亮度)
static void draw_hline(unsigned char *y_ptr, int stride, int x, int y, int len, unsigned char color) {
    int i;
    // 简单的防越界
    if (y < 0) return;
    
    int offset = y * stride + x;
    for (i = 0; i < len; i++) {
        // 假设传入的 y_ptr 是足够大的，这里不做严格的 width 检查以减少依赖
        y_ptr[offset + i] = color;
    }
}
// 辅助函数：画垂直线
static void draw_vline(unsigned char *y_ptr, int stride, int x, int y, int len, unsigned char color) {
    int i;
    if (x < 0) return;
    
    for (i = 0; i < len; i++) {
        int offset = (y + i) * stride + x;
        y_ptr[offset] = color;
    }
}
/**
 * 核心接口：在 YUV 虚拟地址上画框
 * virt_addr: Y 分量的起始虚拟地址 (unsigned char*)
 * stride:    图像的跨度 (通常是 640 或 768，取决于对齐)
 * height:    图像高度
 * x,y,w,h:   框的坐标
 */
void YUV_DrawBox(unsigned char *virt_addr, int stride, int height, int x, int y, int w, int h) {
    unsigned char color = 0xFF; // 255 = 白色
    
    // 基础参数检查
    if (!virt_addr) return;

    // 坐标修正，防止画出界
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    if (x + w > stride) w = stride - x; // 注意这里用 stride 简单代替 width
    if (y + h > height) h = height - y;

    if (w <= 0 || h <= 0) return;

    // 画四条边
    draw_hline(virt_addr, stride, x, y, w, color);         // 上边
    draw_hline(virt_addr, stride, x, y + h - 1, w, color); // 下边
    draw_vline(virt_addr, stride, x, y, h, color);         // 左边
    draw_vline(virt_addr, stride, x + w - 1, y, h, color); // 右边
}