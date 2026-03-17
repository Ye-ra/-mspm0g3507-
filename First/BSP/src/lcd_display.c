#include "lcd_display.h"
#include "lcd.h"
#include "lcd_init.h"
#include "Sensor.h"
#include "key.h"

#include "PID.h"
#include <stdio.h>
#include <string.h>



// 保存上次显示的数据，用于对比变化
static uint8_t last_sensor_arr[8] = {0};
static char last_pid_error[16] = {0};
static char last_duty_info[16] = {0};
static TrackCase last_track_case = TRACK_UNKNOWN;
static SquareState last_square_state = SQUARE_STRAIGHT;
static uint8_t last_corner_count = 0;

// 按键控制状态变量
static track_control_state_t last_track_state = TRACK_STOPPED;
static uint8_t last_circle_setting = 0;
static uint8_t last_current_circles = 0;

// 初始化LCD显示
void lcd_display_init(void)
{
    LCD_Init();
    LCD_Fill(0, 0, LCD_W, LCD_H, WHITE);
    
    // 显示标题和固定标签 - 紧凑布局
    LCD_ShowString(2, 0, (const uint8_t *)" tiao can xian ren ", BLACK, WHITE, 12, 0);
    LCD_ShowString(2, 15, (const uint8_t *)"Sensors:", BLACK, WHITE, 12, 0);
    LCD_ShowString(2, 55, (const uint8_t *)"Track:", BLACK, WHITE, 12, 0);
    LCD_ShowString(2, 65, (const uint8_t *)"State:", BLACK, WHITE, 12, 0);
    LCD_ShowString(2, 85, (const uint8_t *)"Corner:", BLACK, WHITE, 12, 0);
    LCD_ShowString(2, 105, (const uint8_t *)"PID:", BLACK, WHITE, 12, 0);
    LCD_ShowString(2, 125, (const uint8_t *)"Ctrl:", BLACK, WHITE, 12, 0);
    LCD_ShowString(2, 140, (const uint8_t *)"Circles:", BLACK, WHITE, 12, 0);
    
    
    // 清空历史数据
    memset(last_sensor_arr, 0xFF, sizeof(last_sensor_arr)); // 设置为不同的初值
}


// 只更新传感器状态（仅变化的部分）
// 只更新传感器状态（修正显示顺序）
void update_sensor_display(void)
{
    for(int i = 0; i < 8; i++)
    {
        if(sensor_arr[i] != last_sensor_arr[i])
        {
            // 传感器状态发生变化，更新显示
            uint16_t color = (sensor_arr[i] == 1) ? WHITE : BLACK;      // 黑线为白字
            uint16_t bg_color = (sensor_arr[i] == 1) ? BLACK : WHITE;   // 黑线为黑底
            
            char sensor_str[2];
            sprintf(sensor_str, "%d", sensor_arr[i]);
            
            // 反转显示顺序：sensor_arr[0]显示在最左边，sensor_arr[7]显示在最右边
            LCD_ShowString(8 + (7-i)*12, 35, (const uint8_t *)sensor_str, color, bg_color, 12, 0);
            
            // 更新历史记录
            last_sensor_arr[i] = sensor_arr[i];
        }
    }
}
// 更新路况识别显示
void update_track_case_display(void)
{
    const char* case_names[] = {
        "STRAIGHT",
        "LEFT    ", 
        "RIGHT   ",
        "LOST    ",
        "HORIZON ",
        "CROSS   ",
        "EDGE_L  ",
        "EDGE_R  ",
        "UNKNOWN "
    };
    
    TrackCase current_case = detect_track_case();
    
    if(current_case != last_track_case)
    {
        LCD_Fill(50, 55, 128, 70, WHITE);  // 清除原显示区域
        LCD_ShowString(50, 55, (const uint8_t *)case_names[current_case], BLACK, WHITE, 12, 0);
        last_track_case = current_case;
    }
}


// 更新正方形循迹状态显示
void update_square_state_display(void)
{
    const char* state_names[] = {
        "STRAIGHT",
        "CORNER  ", 
        "TURNING ",
        "COMPLETE"
    };
    
    SquareState current_state = get_square_state();
    
    if(current_state != last_square_state)
    {
        LCD_Fill(50, 65, 128, 95, WHITE);  // 清除原显示区域
        LCD_ShowString(50, 65, (const uint8_t *)state_names[current_state], BLACK, WHITE, 12, 0);
        last_square_state = current_state;
    }
}


// 更新转角计数显示
void update_corner_count_display(void)
{
    uint8_t current_count = get_corner_count();
    
    if(current_count != last_corner_count)
    {
        char count_str[16];
        sprintf(count_str, "%d/4", current_count);
        LCD_Fill(65, 85, 128, 120, WHITE);  // 清除原显示区域
        LCD_ShowString(65, 85, (const uint8_t *)count_str, BLACK, WHITE, 12, 0);
        last_corner_count = current_count;
    }
}



// 更新PID信息显示
void update_pid_display(void)
{
    char pid_str[16];
    extern tPid pid_steer;  // 从Sensor.c获取PID结构体
    
    // PID误差
    sprintf(pid_str, "%.1f", pid_steer.err);
    if(strcmp(pid_str, last_pid_error) != 0)
    {
        LCD_Fill(35, 105, 128, 145, WHITE);  // 清除原显示区域
        LCD_ShowString(35, 105, (const uint8_t *)pid_str, BLACK, WHITE, 12, 0);
        strcpy(last_pid_error, pid_str);
    }
}




// 主显示更新函数（针对竖屏优化）
void update_lcd_display(void)
{
    static uint8_t update_counter = 0;
    
    switch(update_counter % 7) 
    {
        case 0:
            update_sensor_display();
            break;
        case 1:
            update_track_case_display();
            break;
        case 2:
            update_square_state_display();
            break;
        case 3:
            update_corner_count_display();
            break;
        case 4:
            update_pid_display();
            break;
        case 5:
            update_control_state_display();
            break;
        case 6:
            update_circle_count_display();
            break;
    }
    
    update_counter++;
}

// 强制刷新所有显示内容
void force_refresh_lcd(void)
{
    // 清空历史记录，强制下次更新
    memset(last_sensor_arr, 0xFF, sizeof(last_sensor_arr));
    memset(last_pid_error, 0, sizeof(last_pid_error));
    memset(last_duty_info, 0, sizeof(last_duty_info));
    last_track_case = TRACK_UNKNOWN;
    last_square_state = SQUARE_STRAIGHT;
    last_track_state = TRACK_STOPPED;
    last_circle_setting = 0xFF;
    last_current_circles = 0xFF;
}



// 更新控制状态显示
void update_control_state_display(void)
{
    track_control_state_t current_state = get_track_control_state();
    if(current_state != last_track_state)
    {
        char state_str[16];
        if(current_state == TRACK_RUNNING)
        {
            strcpy(state_str, "RUNNING");
        }
        else
        {
            strcpy(state_str, "STOPPED");
        }
        
        // 清除旧内容并显示新状态
        LCD_Fill(65, 125, 130, 168, WHITE);
        LCD_ShowString(65, 125, (const uint8_t *)state_str, BLACK, WHITE, 12, 0);
        last_track_state = current_state;
    }
}

// 更新圈数显示
void update_circle_count_display(void)
{
    uint8_t setting = get_circle_count_setting();
    uint8_t current = get_current_circle_count();
    
    if(setting != last_circle_setting || current != last_current_circles)
    {
        char circle_str[16];
        snprintf(circle_str, sizeof(circle_str), "%d/%d", current, setting);
        
        // 清除旧内容并显示新圈数
        LCD_Fill(65, 140, 130, 188, WHITE);
        LCD_ShowString(65, 140, (const uint8_t *)circle_str, BLACK, WHITE, 12, 0);
        
        last_circle_setting = setting;
        last_current_circles = current;
    }
}

