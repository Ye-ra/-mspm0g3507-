#ifndef _SENSOR_H
#define _SENSOR_H

#include "board.h"

float get_line_error(void);
int is_on_line(void);

extern uint8_t sensor_arr[8]; // 8路灰度/红外传感器状态数组（从右到左 1~8）
void sensor_read(void);       // 传感器读取
float track_error(void);      // 计算循迹误差

typedef enum
{
    TRACK_STRAIGHT = 0,
    TRACK_LEFT_TURN,
    TRACK_RIGHT_TURN,
    TRACK_LOST,
    TRACK_HORIZONTAL,
    TRACK_CROSS,
    TRACK_EDGE_LEFT,
    TRACK_EDGE_RIGHT,
    TRACK_UNKNOWN
} TrackCase;

// 正方形循迹状态
typedef enum
{
    SQUARE_STRAIGHT = 0,
    SQUARE_CORNER,
    SQUARE_TURNING,
    SQUARE_COMPLETE
} SquareState;

// 路况识别
TrackCase detect_track_case(void);

// 获取黑线数量
uint8_t track_black_count(void);
// 处理主逻辑（可在主循环中调用）
void track_handle(void);
void pid_setup(void);

// 正方形循迹函数
void square_track_init(void);
void square_track_handle(void);
SquareState get_square_state(void);
uint8_t get_corner_count(void);

// 自适应和分布判断辅助
int calc_adaptive_speed(float error, uint8_t black_count);
uint8_t left_black_count(void);
uint8_t right_black_count(void);

#endif