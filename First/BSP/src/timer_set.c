#include "ti_msp_dl_config.h"
#include "timer_set.h"
#include "Sensor.h"
#include "lcd_display.h"
#include "key.h"
#include <stdint.h>




// 定时器回调函数指针
static timer_callback_t carctrl_timer_callback = 0;
static timer_callback_t speed_timer_callback = 0;  // 添加速度监控回调
static timer_callback_t buzzer_callback = 0;

//注册回调
void timer_register_carctrl_callback(timer_callback_t cb)   { carctrl_timer_callback = cb; }
void timer_register_speed_callback(timer_callback_t cb)    { speed_timer_callback = cb; }  // 速度回调注册函数
void timer_register_buzzer_callback(timer_callback_t cb)    { buzzer_callback = cb; }

void speed_monitor_callback(void)
{
    sensor_read();
}

// 定时器初始化（在main初始化调用）
void timer_init(void)
{
    // 定时器初始化由 SysConfig配置，这里只做回调指针初始化，说人话就是 -- 清空回调指针
    carctrl_timer_callback = 0;
    buzzer_callback = 0;
    speed_timer_callback = 0;
}

// 循迹控制回调函数
void track_control_callback(void)
{
    track_handle();
}

// 初始化循迹控制
void track_control_init(void)
{
    // 初始化循迹PID
    pid_setup();   
    // 注册循迹回调到carctrl定时器
    timer_register_carctrl_callback(track_control_callback);
    
    // 注册速度监控回调
    timer_register_speed_callback(speed_monitor_callback);
   
    key_control_init();
}

// // 各定时器启动/停止
void timer_start_carctrl(void)  
{ 
    /* 启动TIMER_CarCtrl */
    DL_TimerG_startCounter(TIMER_CarCtrl_INST); 
}
void timer_stop_carctrl(void) 
{ 
    /* 停止TIMER_CarCtrl */ 
    DL_TimerG_stopCounter(TIMER_CarCtrl_INST);
}
void timer_start_speed(void)     
{
     /* 启动TIMER_speed */
     DL_TimerA_startCounter(TIMER_speed_INST);
}
void timer_stop_speed(void)      
{
     /* 停止TIMER_speed */
     DL_TimerA_stopCounter (TIMER_speed_INST);
}


void timer_start_dingshi(void)   
{
     /* 启动TIMER_dingshi */ 
    DL_TimerG_startCounter(TIMER_dingshi_INST);
}
void timer_stop_dingshi(void)    
{
     /* 停止TIMER_dingshi */
     DL_TimerG_stopCounter(TIMER_dingshi_INST); 
}



// ===================== 中断服务函数 =====================
void TIMER_CarCtrl_INST_IRQHandler(void)
{
    DL_TimerG_clearInterruptStatus(TIMER_CarCtrl_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);
    if(carctrl_timer_callback) carctrl_timer_callback();

    key_scan_task();
}

void TIMER_dingshi_INST_IRQHandler(void)
{
    DL_TimerG_clearInterruptStatus(TIMER_dingshi_INST, DL_TIMERG_INTERRUPT_ZERO_EVENT);

}

void TIMER_speed_INST_IRQHandler(void)
{
    DL_TimerA_clearInterruptStatus(TIMER_speed_INST, DL_TIMERA_INTERRUPT_ZERO_EVENT);
    if(speed_timer_callback) speed_timer_callback();
}

