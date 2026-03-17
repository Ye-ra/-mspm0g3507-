#ifndef __BOARD_H__
#define __BOARD_H__

#include <stdint.h>
#include <stdbool.h>
#include "ti_msp_dl_config.h"

#define UART_0_INST UART0
#define UART_1_INST UART1
#define USART_RECEIVE_LENGTH 200

/* 串口接收缓冲区和状态变量 */
extern char k230_recv_buff[USART_RECEIVE_LENGTH];
extern volatile int k230_recv_length;
extern volatile char k230_recv_complete_flag;

/* K230发送的PWM值 */
extern volatile int k230_left_pwm;
extern volatile int k230_right_pwm;
extern volatile char k230_pwm_updated_flag;

/* 串口收发 */
void uart0_sendChar(uint8_t ch);
void uart0_sendString(const char* str);
void uart1_sendChar(uint8_t ch);
void uart1_sendString(const char* str);

/* printf相关函数声明 */
int lc_printf(const char* format, ...);  

/* 延时函数 */
void delay_us(int us);
void delay_ms(int ms);
void delay_1us(int us);
void delay_1ms(int ms);

/* K230数据分析函数 */
void K230DataAnalysis(void);

/* K230 PWM获取函数 */
int get_k230_left_pwm(void);
int get_k230_right_pwm(void);
char is_k230_pwm_updated(void);
void clear_k230_pwm_flag(void);

/* 中断服务函数 */
void UART1_IRQHandler(void);
void HardFault_Handler(void);

#endif