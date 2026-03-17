/*
 * Copyright (c) 2021, Texas Instruments Incorporated
 * All rights reserved.
 *
 * Redistribution and use in source and binary forms, with or without
 * modification, are permitted provided that the following conditions
 * are met:
 *
 * *  Redistributions of source code must retain the above copyright
 *    notice, this list of conditions and the following disclaimer.
 *
 * *  Redistributions in binary form must reproduce the above copyright
 *    notice, this list of conditions and the following disclaimer in the
 *    documentation and/or other materials provided with the distribution.
 *
 * *  Neither the name of Texas Instruments Incorporated nor the names of
 *    its contributors may be used to endorse or promote products derived
 *    from this software without specific prior written permission.
 *
 * THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS"
 * AND ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO,
 * THE IMPLIED WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR
 * PURPOSE ARE DISCLAIMED. IN NO EVENT SHALL THE COPYRIGHT OWNER OR
 * CONTRIBUTORS BE LIABLE FOR ANY DIRECT, INDIRECT, INCIDENTAL, SPECIAL,
 * EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING, BUT NOT LIMITED TO,
 * PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE, DATA, OR PROFITS;
 * OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF LIABILITY,
 * WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE OR
 * OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE,
 * EVEN IF ADVISED OF THE POSSIBILITY OF SUCH DAMAGE.
 */

#include "ti_msp_dl_config.h"
#include "timer_set.h"
#include "board.h"
#include "bsp_tb6612.h"
#include "Sensor.h"
#include "time.h"
#include "key.h"
#include "PID.h"
#include "lcd_init.h"
#include "lcd.h"
#include "pic.h"
#include "lcd_display.h"
#include <stdint.h>



static uint32_t lcd_counter = 0; 

int main(void)
{
    
    // 系统初始化
    SYSCFG_DL_init();
     __enable_irq();


    // LCD初始化和显示
    lcd_display_init();
    pid_setup();
    square_track_init();
    key_control_init();

    // 定时器和模块初始化
    timer_init();  
    track_control_init();
    
    // 启动定时器
    timer_start_speed();    // 100ms速度监控
    timer_start_carctrl();  // 10ms循迹控制
    
    // 使能中断
    NVIC_EnableIRQ(TIMER_CarCtrl_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMER_speed_INST_INT_IRQN);


    while(1)
    {
      // LCD定时刷新100ms刷新一次
        lcd_counter++;
        if(lcd_counter >= 10)  //
        {
            lcd_counter = 0;
            update_lcd_display();
        }

        // LED状态指示
        uint8_t black_count = track_black_count();
        if(black_count > 0)
        {
            DL_GPIO_setPins(GPIOB, DL_GPIO_PIN_22);
        }
        else
        {
            DL_GPIO_togglePins(GPIOB, DL_GPIO_PIN_22);
        }
        
        delay_ms(1); 
    }
}



//能用
/*
static uint32_t test_counter = 0;
int main(void)
{
    // 系统初始化
    SYSCFG_DL_init();
    // 使能中断
    NVIC_EnableIRQ(TIMER_CarCtrl_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMER_speed_INST_INT_IRQN);
    NVIC_EnableIRQ(TIMER_dingshi_INST_INT_IRQN);

        __enable_irq();
        
     encoder_init();
    // LCD初始化和显示
    lcd_display_init();

    // 定时器和模块初始化
    timer_init();
   
    track_control_init();
    
    // 启动定时器
    timer_start_speed();    // 100ms速度监控
    timer_start_carctrl();  // 10ms循迹控制
    timer_start_dingshi();  //400ms刷新

    // 主循环
    while(1)
    {

        
        // LED状态指示
        uint8_t black_count = track_black_count();
        if(black_count > 0)
        {
            DL_GPIO_setPins(GPIOB, DL_GPIO_PIN_22);
        }
        else
        {
            DL_GPIO_togglePins(GPIOB, DL_GPIO_PIN_22);
        }
        
        delay_ms(10);
    }
}


*/



    // LCD_ShowString(10,20,(const uint8_t *)"LCD_W:",RED,WHITE,16,0);
    // LCD_ShowIntNum(58,20,LCD_W,3,RED,WHITE,16);








