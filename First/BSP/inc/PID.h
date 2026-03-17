#ifndef __PID_H__
#define __PID_H__

typedef struct 
{
    float target_val;      // 期望值
    float output;          // PID输出
    float err;             // 当前误差
    float err_last;        // 上一次误差
    float err_sum;         // 误差积分
    float Kp, Ki, Kd;      // PID参数
    float MAX;             // 输出最大值
    float MIN;             // 输出最小值
    float integral_max;    // 积分最大值
} tPid;

void PID_init(tPid *pid, float target_val, float Kp, float Ki, float Kd, float MAX, float MIN, float integral_max);
float PID_realize(tPid *pid, float actual_val);

float PID_incremental(tPid *pid, float actual_val);
void PID_reset(tPid *pid);
void PID_set_target(tPid *pid, float target);
float PID_get_error(tPid *pid);
float PID_get_output(tPid *pid);


#endif
