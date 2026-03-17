#include "bsp_tb6612.h"

/******************************************************************
 * 函 数 名 称：TB6612_Motor_Stop
 * 函 数 说 明：A端和B端电机停止
 * 函 数 形 参：无
 * 函 数 返 回：无
 * 作       者：LCKFB
 * 备       注：无
******************************************************************/
void TB6612_Motor_Stop(void)
{
    AIN1_OUT(1);
    AIN2_OUT(1);
    BIN1_OUT(1);
    BIN2_OUT(1);
}

/******************************************************************
 * 函 数 名 称：Set_Speed
 * 函 数 说 明：设置左右电机速度及方向（增强版，用枚举区分左右电机）
 * 函 数 形 参：side - 左/右；speed - 正负代表转向，绝对值代表速度
 * 函 数 返 回：无
******************************************************************/
void Set_Speed(MOTOR_SIDE side, int speed)
{
    int dir = (speed >= 0)?1:-1;
    uint32_t abs_speed = (speed > 0) ? speed : -speed;
    if(abs_speed > TB6612_MAX_SPEED) abs_speed = TB6612_MAX_SPEED;
    if(abs_speed < TB6612_MIN_SPEED) abs_speed = TB6612_MIN_SPEED;
    
    if(side == MOTOR_LEFT)
     {
        if(dir == 1)
         {    
            AIN1_OUT(1); AIN2_OUT(0);
         } 
        else 
        {  
            AIN1_OUT(0); AIN2_OUT(1);  
        }
        DL_TimerA_setCaptureCompareValue(PWM_INST, abs_speed, GPIO_PWM_C1_IDX); // 左PWM通道
    }
     else 
     {
        if(dir == 1) 
        {
            BIN1_OUT(1); BIN2_OUT(0);
        } 
        else
        {
            BIN1_OUT(0); BIN2_OUT(1);
        }
        DL_TimerA_setCaptureCompareValue(PWM_INST, abs_speed, GPIO_PWM_C0_IDX); // 右PWM通道
    }
}
/******************************************************************
 * 函 数 名 称：Set_Speed_percent
 * 函 数 说 明：用百分比控制速度（-1.0～1.0），更方便上层调用
 * 函 数 形 参：side - 左/右；percent - [-1.0, 1.0]
 * 函 数 返 回：无
******************************************************************/
void Set_Speed_percent(MOTOR_SIDE side, float percent)
{
    if(percent > 1.0f) percent = 1.0f;
    if(percent < -1.0f) percent = -1.0f;
    int speed = (int)(percent * TB6612_MAX_SPEED);
    Set_Speed(side, speed);
}


// 限幅处理
void XianFu_TT(int *speedL, int *speedR, int maxSpeed, int minSpeed)
{
    if(*speedL > maxSpeed) *speedL = maxSpeed;
    if(*speedL < minSpeed) *speedL = minSpeed;
    if(*speedR > maxSpeed) *speedR = maxSpeed;
    if(*speedR < minSpeed) *speedR = minSpeed;
}