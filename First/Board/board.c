#include "board.h"
#include <string.h>
#include <stdio.h>
#include <stdarg.h>

/* ====== 接收缓冲区和状态变量 ===== */
char k230_recv_buff[USART_RECEIVE_LENGTH] = {0};
volatile int k230_recv_length = 0;
volatile char k230_recv_complete_flag = 0;


/* ====== 串口0发送函数 ===== */
void uart0_sendChar(uint8_t ch)
{
    while (DL_UART_isBusy(UART_0_INST));
    DL_UART_Main_transmitData(UART_0_INST, ch);
}

void uart0_sendString(const char* str)
{
    while (*str)
        uart0_sendChar((uint8_t)*str++);
  
}

/* ====== 串口1发送函数 ===== */
void uart1_sendChar(uint8_t ch)
{
    while (DL_UART_isBusy(UART_1_INST));
    DL_UART_Main_transmitData(UART_1_INST, ch);
}

void uart1_sendString(const char* str)
{
    while (*str)
        uart1_sendChar((uint8_t)*str++);
}

/* ====== printf重定向 ===== */
int fputc(int c, FILE* stream)
{
    uart0_sendChar((uint8_t)c);
    return c;
}

int fputs(const char* s, FILE* stream)
{
    uart0_sendString(s);
    return strlen(s);
}

int puts(const char* s)
{
    int count = fputs(s, stdout);
    count += fputs("\n", stdout);
    return count;
}

/* ====== 输出 ===== */
int lc_printf(const char* format, ...)
{
    va_list args;
    va_start(args, format);
    char buffer[256];
    int len = vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    uart1_sendString(buffer);
    return len;
}

/* ====== 延时 ===== */
void delay_us(int us)    { delay_cycles((CPUCLK_FREQ / 1000000) * us); }
void delay_ms(int ms)    { delay_cycles((CPUCLK_FREQ / 1000) * ms); }
void delay_1us(int us)   { delay_us(us); }
void delay_1ms(int ms)   { delay_ms(ms); }


/* ====== 硬件异常中断 ===== */
void HardFault_Handler(void)
{
    lc_printf("entry Error!!!!\r\n");
    while (1);
}