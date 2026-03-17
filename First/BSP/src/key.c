#include "key.h"
#include "Sensor.h"
#include "bsp_tb6612.h"
#include "lcd_display.h"


/*
启动循迹: 按 KEY1，小车开始按设定圈数循迹
停止循迹: 再次按 KEY1，或小车完成设定圈数后自动停止
设置圈数: 在停止状态下按 KEY2，圈数在1-5之间循环
重置计数: 按 KEY3 重置当前圈数计数
*/

// 按键状态结构体
typedef struct {
    bool current_state;          // 当前电平状态
    bool last_state;            // 上次电平状态
    uint16_t press_count;       // 按下计数器
    uint16_t release_count;     // 释放计数器
    key_state_t debounced_state; // 去抖后的状态
    bool processed;             // 是否已处理
} key_info_t;

// 全局变量
static key_info_t keys[KEY_ID_MAX];
static track_control_state_t track_state = TRACK_STOPPED;
static uint8_t circle_count_setting = 1;  // 默认1圈
static uint8_t current_circle_count = 0;

// 按键GPIO读取函数
static bool read_key_gpio(key_id_t key_id)
{
    switch(key_id) {
        case KEY_ID_1:
            return DL_GPIO_readPins(KEY_KEY1_PORT, KEY_KEY1_PIN) != 0;
        case KEY_ID_2:
            return DL_GPIO_readPins(KEY_KEY2_PORT, KEY_KEY2_PIN) != 0;
        case KEY_ID_3:
            return DL_GPIO_readPins(KEY_KEY3_PORT, KEY_KEY3_PIN) != 0;
        case KEY_ID_4:
            return DL_GPIO_readPins(KEY_KEY4_PORT, KEY_KEY4_PIN) != 0;
        default:
            return false;
    }
}

// 按键控制初始化
void key_control_init(void)
{
    // 初始化按键状态
    for(int i = 0; i < KEY_ID_MAX; i++)
     {
        keys[i].current_state = false;
        keys[i].last_state = false;
        keys[i].press_count = 0;
        keys[i].release_count = 0;
        keys[i].debounced_state = KEY_RELEASED;
        keys[i].processed = true;
    }
    
    // 初始化控制状态
    track_state = TRACK_STOPPED;
    circle_count_setting = 1;
    current_circle_count = 0;
}

// 按键扫描任务（在定时器中断中调用）
void key_scan_task(void)
{
    static uint16_t scan_counter = 0;
    scan_counter++;
    
    // 每KEY_SCAN_PERIOD ms扫描一次
    if(scan_counter >= (KEY_SCAN_PERIOD / 10))
     {  // 定时器中断10ms调用一次
        scan_counter = 0;
        
        for(key_id_t i = 0; i < KEY_ID_MAX; i++) {
            key_info_t *key = &keys[i];
            
            // 读取当前状态
            key->current_state = read_key_gpio(i);
            
            // 去抖处理
            if(key->current_state == key->last_state) {
                if(key->current_state) {
                    // 按键按下
                    key->press_count++;
                    key->release_count = 0;
                    
                    if(key->press_count >= (KEY_DEBOUNCE_TIME / KEY_SCAN_PERIOD)) {
                        if(key->debounced_state == KEY_RELEASED) {
                            key->debounced_state = KEY_PRESSED;
                            key->processed = false;
                        }
                        // 检查长按
                        else if(key->press_count >= (KEY_LONG_PRESS_TIME / KEY_SCAN_PERIOD)) {
                            if(key->debounced_state == KEY_PRESSED) {
                                key->debounced_state = KEY_LONG_PRESSED;
                                key->processed = false;
                            }
                        }
                    }
                } else {
                    // 按键释放
                    key->release_count++;
                    key->press_count = 0;
                    
                    if(key->release_count >= (KEY_DEBOUNCE_TIME / KEY_SCAN_PERIOD)) {
                        if(key->debounced_state != KEY_RELEASED) {
                            key->debounced_state = KEY_RELEASED;
                            key->processed = false;
                        }
                    }
                }
            } else {
                // 状态发生变化，重置计数器
                key->press_count = 0;
                key->release_count = 0;
            }
            
            key->last_state = key->current_state;
            
            // 处理按键事件
            if(!key->processed) {
                key_process_handler(i, key->debounced_state);
                key->processed = true;
            }
        }
    }
}

// 按键事件处理
void key_process_handler(key_id_t key_id, key_state_t state)
{
    if(state == KEY_PRESSED) {
        switch(key_id) {
            case KEY_ID_1:
                // KEY1: 控制循迹启停
                if(track_state == TRACK_STOPPED) {
                    start_track_control();
                } else {
                    stop_track_control();
                }
                break;
                
            case KEY_ID_2:
                // KEY2: 设置圈数（1-5）
                if(track_state == TRACK_STOPPED) {  // 只在停止状态下可以设置
                    circle_count_setting++;
                    if(circle_count_setting > MAX_CIRCLE_COUNT) {
                        circle_count_setting = MIN_CIRCLE_COUNT;
                    }
                }
                break;
                
            case KEY_ID_3:
                // KEY3: 重置圈数计数
                reset_circle_count();
                break;
                
            case KEY_ID_4:
                // KEY4: 预留
                break;
                
            default:
                break;
        }
    }
}

// 启动循迹控制
void start_track_control(void)
{
    track_state = TRACK_RUNNING;
    current_circle_count = 0;
    // 循迹启动函数

}

// 停止循迹控制
void stop_track_control(void)
{
    track_state = TRACK_STOPPED;
    // 循迹停止函数
     TB6612_Motor_Stop();
}

// 重置圈数计数
void reset_circle_count(void)
{
    current_circle_count = 0;
}

// 增加圈数计数
void increment_circle_count(void)
{
    if(current_circle_count < 255)
    {  // 防止溢出
        current_circle_count++;
    }
    
    // 检查是否达到设定圈数
    if(current_circle_count >= circle_count_setting)
    {
        stop_track_control();
    }
}

// 状态获取函数
track_control_state_t get_track_control_state(void)
{
    return track_state;
}

uint8_t get_circle_count_setting(void)
{
    return circle_count_setting;
}

uint8_t get_current_circle_count(void)
{
    return current_circle_count;
}
