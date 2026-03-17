#ifndef _KEY_H_
#define _KEY_H_

#include "ti_msp_dl_config.h"
#include <stdint.h>
#include <stdbool.h>

// 按键状态定义
typedef enum {
    KEY_RELEASED = 0,
    KEY_PRESSED = 1,
    KEY_LONG_PRESSED = 2
} key_state_t;

// 按键ID定义
typedef enum {
    KEY_ID_1 = 0,
    KEY_ID_2 = 1,
    KEY_ID_3 = 2,
    KEY_ID_4 = 3,
    KEY_ID_MAX = 4
} key_id_t;

// 循迹控制状态
typedef enum {
    TRACK_STOPPED = 0,
    TRACK_RUNNING = 1
} track_control_state_t;

// 按键配置参数
#define KEY_DEBOUNCE_TIME    20   // 去抖时间 (ms)
#define KEY_LONG_PRESS_TIME  100  // 长按时间 (ms)
#define KEY_SCAN_PERIOD      10    // 按键扫描周期 (ms)

// 圈数设置范围
#define MIN_CIRCLE_COUNT     1
#define MAX_CIRCLE_COUNT     5

// 按键处理函数
void key_control_init(void);
void key_scan_task(void);
void key_process_handler(key_id_t key_id, key_state_t state);

// 状态获取函数
track_control_state_t get_track_control_state(void);
uint8_t get_circle_count_setting(void);
uint8_t get_current_circle_count(void);

// 控制函数
void start_track_control(void);
void stop_track_control(void);
void reset_circle_count(void);
void increment_circle_count(void);

#endif
