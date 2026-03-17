#include "Sensor.h"
#include"PID.h"
#include"bsp_tb6612.h"
#include "key.h"
#include <stdlib.h>

/***************后驱万向轮小车专用调参************************* 
=== 小车配置 ===
• 头重脚轻，前置万向轮，后轮双驱
• 基础速度250，1米直线3秒完成
• 主要路况：直线 + 90度左转

=== 核心参数 ===
BaseSpeed: 250 (匹配您的性能指标)
MaxSpeed: 800 (提升速度上限)
PID参数: P=35, I=0.15, D=4.0 (快速响应，减少震荡)

=== 时序优化 ===
转角检测: >25 (0.25秒，适应高速)
转角准备: >12 (0.12秒，快速进入)
转弯时间: 30-35 (0.3-0.35秒，精确90度)

=== 后驱车专用控制 ===
速度差限制: ≤80%基础速度 (防止失控)
平滑系数: 2 (快速响应)
最大变化: 50 (适应后驱特性)

=== 问题解决 ===
卡顿 → 检查按键状态、初始化顺序
转弯不足 → 增加转弯时间
转弯过度 → 减少速度差
震荡 → 调整PID参数
**************************************************************/

uint8_t sensor_arr[8] = {0};
int Duty_L = 0, Duty_R = 0;
int BaseSpeed = 250, MaxSpeed = 800;  // 匹配您的小车性能
tPid pid_steer;

// 平滑控制变量
static int last_Duty_L = 0, last_Duty_R = 0;
static uint8_t smooth_factor = 2;  // 快速响应，适合万向轮

// 正方形循迹状态变量
static SquareState square_state = SQUARE_STRAIGHT;
static uint8_t corner_count = 0;
static uint32_t straight_counter = 0;
static uint32_t turn_counter = 0;
static uint8_t corner_detected = 0;

// 启动状态检查（解决卡顿问题）
static uint8_t system_ready = 0;
static uint8_t startup_counter = 0;
static uint8_t startup_buffer_counter = 0;  // 启动缓冲计数器（用于前50ms缓冲）
//初始化 - 后驱车专用PID
void pid_setup(void)
{
    // 后驱万向轮专用PID参数
    PID_init(&pid_steer, 0, 20, 0.2, 3.0, MaxSpeed, -MaxSpeed, 300);
    system_ready = 1;  // 标记系统准备就绪
}

void sensor_read()
{
    sensor_arr[0] = DL_GPIO_readPins(Sensor_Sensor1_PORT, Sensor_Sensor1_PIN) ? 1 : 0;  
    sensor_arr[1] = DL_GPIO_readPins(Sensor_Sensor2_PORT, Sensor_Sensor2_PIN) ? 1 : 0;
    sensor_arr[2] = DL_GPIO_readPins(Sensor_Sensor3_PORT, Sensor_Sensor3_PIN) ? 1 : 0;
    sensor_arr[3] = DL_GPIO_readPins(Sensor_Sensor4_PORT, Sensor_Sensor4_PIN) ? 1 : 0;
    sensor_arr[4] = DL_GPIO_readPins(Sensor_Sensor5_PORT, Sensor_Sensor5_PIN) ? 1 : 0;
    sensor_arr[5] = DL_GPIO_readPins(Sensor_Sensor6_PORT, Sensor_Sensor6_PIN) ? 1 : 0;
    sensor_arr[6] = DL_GPIO_readPins(Sensor_Sensor7_PORT, Sensor_Sensor7_PIN) ? 1 : 0;
    sensor_arr[7] = DL_GPIO_readPins(Sensor_Sensor8_PORT, Sensor_Sensor8_PIN) ? 1 : 0;
}

// 黑线数量统计
uint8_t track_black_count(void)
{
    uint8_t count = 0;
    for (int i = 0; i < 8; i++) 
    {
        if (sensor_arr[i] == 1) count++;
    }
    return count;
}

// 计算黑线位置权重
float get_line_position(void)
{
    int sum = 0, count = 0;
    for (int i = 0; i < 8; i++)
    {
        if(sensor_arr[i])
        {
            sum += i;
            count++;
        }
    }
    if(count == 0) return 3.5f;  // 中心位置
    return (float)sum / count;
}

// 后驱车专用平滑输出函数
void smooth_motor_output(int *duty_l, int *duty_r)
{
    // 快速响应的加权平均
    *duty_l = (last_Duty_L * smooth_factor + *duty_l) / (smooth_factor + 1);
    *duty_r = (last_Duty_R * smooth_factor + *duty_r) / (smooth_factor + 1);
    
    // 后驱车速度变化率控制
    int max_change = 50;  // 适应后驱特性的变化率
    
    if(*duty_l - last_Duty_L > max_change) *duty_l = last_Duty_L + max_change;
    if(*duty_l - last_Duty_L < -max_change) *duty_l = last_Duty_L - max_change;
    
    if(*duty_r - last_Duty_R > max_change) *duty_r = last_Duty_R + max_change;
    if(*duty_r - last_Duty_R < -max_change) *duty_r = last_Duty_R - max_change;
    
    // 后驱车稳定性控制：限制速度差
    int speed_diff = abs(*duty_l - *duty_r);
    int max_diff = BaseSpeed * 0.8f;  // 速度差不超过基础速度的80%
    
    if(speed_diff > max_diff)
    {
        if(*duty_l > *duty_r)
        {
            *duty_l = *duty_r + max_diff;
        }
        else
        {
            *duty_r = *duty_l + max_diff;
        }
    }
    
    // 更新历史值
    last_Duty_L = *duty_l;
    last_Duty_R = *duty_r;
}

// 转角检测（降低门槛，提高灵敏度）
uint8_t detect_corner(void)
{
    uint8_t black_count = track_black_count();
    // 4个以上传感器检测到黑线即认为是转角
    if(black_count >= 4)
    {
        return 1;
    }
    
    return 0;
}

// 路况识别
TrackCase detect_track_case(void)
{
    uint8_t black_count = track_black_count();
    float line_pos = get_line_position();
    
    if(black_count == 0) return TRACK_LOST;
    if(detect_corner()) return TRACK_CROSS;
    if(line_pos < 2.5f && black_count >= 2) return TRACK_RIGHT_TURN;
    if(line_pos > 4.5f && black_count >= 2) return TRACK_LEFT_TURN;
    
    return TRACK_STRAIGHT;
}

// PID误差计算（权重法）
float track_error(void)
{
    int weight[8] = {-7,-5,-3,-1,1,3,5,7};
    int sum = 0, count = 0;
    
    for(int i = 0; i < 8; i++) 
    {
        if(sensor_arr[i])
        {
            sum += weight[i];
            count++;
        }
    }
    
    if(count == 0) return 0.0f;
    
    float error = (float)sum / count;
    
    // 误差限幅
    if(error > 7.0f) error = 7.0f;
    if(error < -7.0f) error = -7.0f;
    
    return error;
}

// 正方形循迹初始化
void square_track_init(void)
{
    square_state = SQUARE_STRAIGHT;
    corner_count = 0;
    straight_counter = 0;
    turn_counter = 0;
    corner_detected = 0;
    startup_counter = 0;
}

// 正方形循迹主处理函数
void square_track_handle(void)
{
    // 系统就绪检查，防止未初始化就运行
    if(!system_ready) return;
    
    sensor_read();
    
    // 启动缓冲，防止上电卡顿
    if(startup_counter < 10)
    {
        startup_counter++;
        Set_Speed(MOTOR_LEFT, 0);
        Set_Speed(MOTOR_RIGHT, 0);
        return;
    }
    
    switch(square_state)
    {
        case SQUARE_STRAIGHT:
        {
            float error = track_error();
            uint8_t black_count = track_black_count();
            int adaptive_speed = calc_adaptive_speed(error, black_count);


            // 极端掉线修正
            if(sensor_arr[0] && black_count == 1) error = -7.0f; // 只右侧，纠正向左
            if(sensor_arr[7] && black_count == 1) error = 7.0f;  // 只左侧，纠正向右

            float pid_out = PID_incremental(&pid_steer, error);


         // PID输出动态调整
            if(fabs(error) < 0.3f) pid_out *= 0.2f;
            else if(fabs(error) < 1.0f) pid_out *= 0.5f;
            else if(fabs(error) < 2.5f) pid_out *= 0.7f;
            else pid_out *= 0.9f;
            
            Duty_L = BaseSpeed + pid_out;
            Duty_R = BaseSpeed - pid_out;
            
            // 应用后驱车平滑控制
            smooth_motor_output(&Duty_L, &Duty_R);
            
            // 限幅
            XianFu_TT(&Duty_L, &Duty_R, MaxSpeed, -MaxSpeed);
            
            Set_Speed(MOTOR_LEFT,  Duty_L);
            Set_Speed(MOTOR_RIGHT, Duty_R);
            
             // 左右连续黑线提前减速（转弯预判，可选增强）
            if(left_black_count() >= 2 || right_black_count() >= 2) {
                Duty_L *= 0.8f; Duty_R *= 0.8f;
            }

            // 转角检测（适应高速运行）
            if(detect_corner() && !corner_detected && straight_counter > 25)
            {
                corner_detected = 1;
                straight_counter = 0;
                square_state = SQUARE_CORNER;
            }
            
            straight_counter++;
            break;
        }
        
        case SQUARE_CORNER:
        {
            // 转角准备阶段
            straight_counter++;
            
            // 适度减速，防止万向轮失控
            Set_Speed(MOTOR_LEFT, BaseSpeed - 200);
            Set_Speed(MOTOR_RIGHT, BaseSpeed - 200);
            
            // 快速进入转弯（高速下需要及时响应）
            if(straight_counter > 12)
            {
                square_state = SQUARE_TURNING;
                turn_counter = 0;
            }
            break;
        }
        
        case SQUARE_TURNING:
        {
            // 90度左转执行
            turn_counter++;
            
            // 动态转弯时间（适应后驱特性）
            uint8_t required_turn_time = 40;  // 基础时间
            
            if(corner_count == 0 || corner_count == 2)
            {
                required_turn_time = 45;  // 特殊转角需要更多时间
            }
            
            // 后驱车转弯速度优化
            Set_Speed(MOTOR_LEFT,  -170);           // 左轮反转
            Set_Speed(MOTOR_RIGHT, BaseSpeed + 220); // 右轮加速（减小幅度防失控）
            
            if(turn_counter > required_turn_time)
            {
                corner_count++;
                corner_detected = 0;
                straight_counter = 0;
                
                if(corner_count >= 4)
                {
                    square_state = SQUARE_COMPLETE;
                    increment_circle_count();
                    corner_count = 0;
                    square_state = SQUARE_STRAIGHT;
                }
                else
                {
                    square_state = SQUARE_STRAIGHT;
                }
            }
            break;
        }
        
        case SQUARE_COMPLETE:
        {
            // 完成停车
            Set_Speed(MOTOR_LEFT,  0);
            Set_Speed(MOTOR_RIGHT, 0);
            break;
        }
    }
}

// 主循迹处理函数
void track_handle(void)
{
 if(get_track_control_state() == TRACK_RUNNING && system_ready)
    {
        if(startup_buffer_counter < 5) // 前50ms缓冲
        {
            startup_buffer_counter++;
            TB6612_Motor_Stop();
            return;
        }
        square_track_handle();
    }
    else
    {
        TB6612_Motor_Stop();
        Duty_L = 0;
        Duty_R = 0;
        startup_counter = 0;
        startup_buffer_counter = 0; // 重置
    }
}

// 状态获取函数
SquareState get_square_state(void) { return square_state; }
uint8_t get_corner_count(void) { return corner_count; }
float get_line_error(void) { return track_error(); }
int is_on_line(void) 
{ 
    for (int i = 0; i < 8; i++) 
        if (sensor_arr[i] == 1) return 1; 
    return 0; 
}
// 辅助：左侧黑线数（传感器6~8，sensor_arr[5-7]）
uint8_t left_black_count(void) {
    return sensor_arr[5] + sensor_arr[6] + sensor_arr[7];
}
// 辅助：右侧黑线数（传感器1~3，sensor_arr[0-2]）
uint8_t right_black_count(void) {
    return sensor_arr[0] + sensor_arr[1] + sensor_arr[2];
}
// 进一步精细化的自适应速度控制
int calc_adaptive_speed(float error, uint8_t black_count) {
    int speed = BaseSpeed;

    // 完全掉线时，强制低速保安全
    if (black_count == 0) {
        speed = BaseSpeed / 3; // 更低速，便于找回线路
    }
    // 极端偏离（只最右/最左有黑线，或误差极大），强制低速
    else if ((sensor_arr[0] && black_count == 1) || (sensor_arr[7] && black_count == 1) || fabs(error) > 5.5f) {
        speed = BaseSpeed / 2;
    }
    // 居中且黑线数较多，适当提速
    else if (fabs(error) < 1.0f && black_count >= 3) {
        speed = BaseSpeed + 80;
    }
    //  正常循迹，误差适中，维持基础速度
    else if (fabs(error) < 3.0f) {
        speed = BaseSpeed;
    }
    //  误差较大但没极端掉线，适度降速
    else {
        speed = BaseSpeed - 80;
    }

    //  左右连片黑线提前减速（弯道预判）
    if (left_black_count() >= 2 || right_black_count() >= 2) {
        speed -= 40;
    }

    // 限幅保护
    if (speed > MaxSpeed) speed = MaxSpeed;
    if (speed < 50) speed = 50; // 防止电机死机

    return speed;
}