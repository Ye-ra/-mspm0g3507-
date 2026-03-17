/**
 * @file PID.c
 * @brief 智能小车 ---> PID控制算法实现 
 * @details 实现位置式PID、增量式PID以及 PID控制 plus 
 *          包括积分分离、抗积分饱和、变积分PID等
 * @author R.an
 * @version 2.0
 * @date 2025.7.30
 * 
 * 使用：
 * 在main.c中被调用：         PID参数设置和控制
 * 在control.c中被调用：      核心控制算法
 * 在motor.c中被调用：        电机速度闭环控制
 *
 * KP，KI，KD三个参数的作用：
 * P:比例控制 -> 系统快速响应，快速接近于目标值，但是存在静态误差
 * I:积分控制 -> 系统的准确性，消除累积的误差，输出到达目标值
 * D:微分控制 -> 系统的稳定性，具有超前的控制作用，防止输出超过目标
 */
#include "PID.h"
#include <math.h>              // 数学库：fabs、sqrt等数学函数

/**
 * @brief PID控制器初始化函数
 * @details 初始化PID控制器的所有参数和历史数据
 * @param pid PID结构体指针
 * @param target_val 目标值
 * @param Kp 比例系数
 * @param Ki 积分系数  
 * @param Kd 微分系数
 * @param MAX 输出最大值
 * @param MIN 输出最小值
 * @param integral_max 积分限幅值
 */
void PID_init(tPid *pid, float target_val, float Kp, float Ki, float Kd, float MAX, float MIN, float integral_max)
{
    pid->target_val = target_val;
    pid->Kp = Kp;
    pid->Ki = Ki;
    pid->Kd = Kd;
    pid->MAX = MAX;
    pid->MIN = MIN;
    pid->integral_max = integral_max;
   
   
    // 清零历史数据，避免启动时的冲击
    pid->err = 0;
    pid->err_last = 0;
    pid->err_sum = 0;
    pid->output = 0;
}

/**
 * @brief 位置式PID控制算法实现
 * @details 经典的位置式PID控制，输出绝对控制量
 *          增加了积分分离、微分滤波等优化策略
 *          公式: u(k) = Kp*e(k) + Ki*∑e(k) + Kd*[e(k)-e(k-1)]
 * @param pid PID结构体指针
 * @param actual_val 实际值(反馈值)
 * @return float 控制输出值
 */
float PID_realize(tPid *pid, float actual_val)
{
       // 计算当前误差
    pid->err = pid->target_val - actual_val;
   
    /*************************************************************
     * @brief 积分分离策略
     * @details 根据误差大小动态调整积分作用，避免大误差时的积分饱和
     * 误差小时：正常积分，保证稳态精度
     * 误差大时：减小积分增益，避免超调
     *************************************************************/
    float limit_threshold = (pid->MAX - pid->MIN) * 0.3f; // 动态阈值
    
    if (fabs(pid->err) < limit_threshold) 
    {
        // 误差在阈值范围内，使用正常积分
        pid->err_sum += pid->err;
    } 
    else 
    {
        // 误差过大时，减小积分增益至10%，避免积分饱和
        pid->err_sum += pid->err * 0.1f;
    }

    // 积分限幅，防止积分饱和
    if(pid->err_sum > pid->integral_max) pid->err_sum = pid->integral_max;
    if(pid->err_sum < -pid->integral_max) pid->err_sum = -pid->integral_max;

    /*************************************************************
     * @brief 微分项滤波处理
     * @details 对微分项进行低通滤波，减少高频噪声对控制系统的影响
     * 采用0.8的新值权重和0.2的历史值权重进行滤波
     *************************************************************/
    static float last_d_term = 0; // 保存上次的微分项用于滤波
    float d_term = pid->err - pid->err_last;
    d_term = 0.8f * d_term + 0.2f * last_d_term; // 微分项低通滤波
    last_d_term = d_term;

    // PID计算：比例项 + 积分项 + 滤波后的微分项
    pid->output = pid->Kp * pid->err
                + pid->Ki * pid->err_sum
                + pid->Kd * d_term;

    // 更新误差历史
    pid->err_last = pid->err;

    // 输出限幅
    if(pid->output > pid->MAX) pid->output = pid->MAX;
    if(pid->output < pid->MIN) pid->output = pid->MIN;

    return pid->output;
}

/**
 * @brief 增量式PID控制算法
 * @details 增量式PID控制，输出控制增量而非绝对值
 *          公式: Δu(k) = Kp*[e(k)-e(k-1)] + Ki*e(k) + Kd*[e(k)-2e(k-1)+e(k-2)]
 * @param pid PID结构体指针 (复用tPid结构，err_last作为err_last1使用)
 * @param actual_val 实际值(反馈值)
 * @return float 控制输出值
 * @note 适用场景：实时控制、抗积分饱和、执行器有惯性的系统
 */
float PID_incremental(tPid *pid, float actual_val)
{
    static float err_last2 = 0; // 上上次误差(增量式PID专用)
    static float last_increment = 0; // 上次增量，用于滤波
    
    // 计算当前误差
    float err = pid->target_val - actual_val;
    
    /*********************************************
     * @brief 死区处理
     * @details 当误差小于设定阈值时，将误差置零
     * 消除因传感器噪声或执行器死区造成的微小抖动
     *********************************************/
    if (fabs(err) < 0.2f) 
    {
        err = 0;    // 小于0.2的误差认为是噪声，置零处理
    }
    
    /**************************************************
     * @brief 微分项计算与滤波
     * @details 计算标准的二阶微分项，并进行低通滤波处理
     * 滤波可以有效减少高频噪声对控制输出的影响
     **************************************************/
    float d_term = err - 2 * pid->err_last + err_last2;  // 二阶微分
    d_term = 0.8f * d_term + 0.2f * last_increment;      // 微分项低通滤波
    
    // 增量式PID计算
    float increment = pid->Kp * (err - pid->err_last)    // 比例项增量
                    + pid->Ki * err                      // 积分项  
                    + pid->Kd * d_term;                  // 滤波后的微分项
    
    /************************************************
     * @brief 增量限幅
     * @details 限制单次控制增量，避免系统出现剧烈变化
     * 增量限制为总限制的1/5，保证系统稳定性
     ***********************************************/
    float increment_limit = (pid->MAX - pid->MIN) / 5.0f;
    if (increment >  increment_limit) increment =  increment_limit;
    if (increment < -increment_limit) increment = -increment_limit;
    
    // 累积控制增量
    pid->output += increment;
    last_increment = increment; // 保存增量用于下次滤波
    
    // 更新误差历史记录
    err_last2 = pid->err_last;
    pid->err_last = err;
    
    // 输出限幅
    if(pid->output > pid->MAX) pid->output = pid->MAX;
    if(pid->output < pid->MIN) pid->output = pid->MIN;
    
    return pid->output;
}

/**
 * @brief 重置PID控制器
 * @details 清零PID控制器的历史数据，用于模式切换或重新启动
 * @param pid PID结构体指针
 */
void PID_reset(tPid *pid)
{
    pid->err = 0;
    pid->err_last = 0;
    pid->err_sum = 0;
    pid->output = 0;
}

/**
 * @brief 设置PID目标值
 * @details 动态设置PID控制器的目标值
 * @param pid PID结构体指针
 * @param target 新的目标值
 */
void PID_set_target(tPid *pid, float target)
{
    pid->target_val = target;
}

/**
 * @brief 获取PID当前误差
 * @details 获取PID控制器的当前误差值，用于监控和调试
 * @param pid PID结构体指针
 * @return float 当前误差值
 */
float PID_get_error(tPid *pid)
{
    return pid->err;
}

/**
 * @brief 获取PID当前输出
 * @details 获取PID控制器的当前输出值
 * @param pid PID结构体指针
 * @return float 当前输出值
 */
float PID_get_output(tPid *pid)
{
    return pid->output;
}

