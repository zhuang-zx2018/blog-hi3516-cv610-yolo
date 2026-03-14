#ifndef _YOLO_COMMON_H_
#define _YOLO_COMMON_H_



// 1. 定义识别类别数量 (根据你的需求文档是3类: Clogs, Shoes, Socks)
#define YOLO_CLASS_NUM 3

// 2. 定义单个检测框
typedef struct {
    float x;        // 中心点 x
    float y;        // 中心点 y
    float w;        // 宽
    float h;        // 高
    float score;    // 置信度
    int class_id;   // 类别索引
} yolo_box_s;

// 3. 定义一帧的检测结果集合
typedef struct {
    int box_num;                // 这一帧检测到了多少个目标
    yolo_box_s boxes[64];       // 最多支持64个目标 (嵌入式内存有限，定长数组最安全)
} yolo_result_s;

#endif