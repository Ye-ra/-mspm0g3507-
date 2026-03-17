#ifndef __TIMER_SET_H__
#define __TIMER_SET_H__



typedef void(*timer_callback_t)(void) ;

void timer_init(void);

//定时器启停
void timer_start_carctrl(void);
void timer_stop_carctrl(void);

void timer_start_speed(void);
void timer_stop_speed(void);

void timer_start_buzzer(void);
void timer_stop_buzzer(void);

void timer_start_dingshi(void);
void timer_stop_dingshi(void);

// 循迹控制回调函数
void track_control_callback(void);

// 初始化循迹控制
void track_control_init(void);


//回调
void timer_register_carctrl_callback(timer_callback_t cb);

void timer_register_speed_callback(timer_callback_t cb);

void timer_register_buzzer_callback(timer_callback_t cb);

void speed_monitor_callback(void);

#endif