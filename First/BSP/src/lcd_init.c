#include "lcd_init.h"


void LCD_GPIO_Init(void)
{

}


/******************************************************************************
      函数说明：LCD串行数据写入函数
      入口数据：dat  要写入的串行数据
      返回值：  无
******************************************************************************/
void LCD_Writ_Bus(uint8_t dat)//模拟SPI时序
{
    uint8_t recv_data = 0;

	LCD_CS_Clr();

    //发送数据
    DL_SPI_transmitData8(SPI_LCD_INST, dat);
    //等待SPI总线空闲
    while(DL_SPI_isBusy(SPI_LCD_INST));

    //接收数据
    recv_data = DL_SPI_receiveData8(SPI_LCD_INST);
    //等待SPI总线空闲
    while(DL_SPI_isBusy(SPI_LCD_INST));

    LCD_CS_Set();
}


/******************************************************************************
      函数说明：LCD写入数据
      入口数据：dat 写入的数据
      返回值：  无
******************************************************************************/
void LCD_WR_DATA8(uint8_t dat)//写入一个字节
{
	LCD_Writ_Bus(dat);
}


/******************************************************************************
      函数说明：LCD写入数据
      入口数据：dat 写入的数据
      返回值：  无
******************************************************************************/
void LCD_WR_DATA(uint16_t dat)//写入两个字节
{
	LCD_Writ_Bus(dat>>8);
	LCD_Writ_Bus(dat);
}


/******************************************************************************
      函数说明：LCD写入命令
      入口数据：dat 写入的命令
      返回值：  无
******************************************************************************/
void LCD_WR_REG(uint16_t dat)//写入一个指令
{
	LCD_DC_Clr();//写命令
	LCD_Writ_Bus(dat);
	LCD_DC_Set();//写数据
}


/******************************************************************************
      函数说明：设置起始和结束地址
      入口数据：x1,x2 设置列的起始和结束地址
                y1,y2 设置行的起始和结束地址
      返回值：  无
******************************************************************************/
void LCD_Address_Set(uint16_t x1, uint16_t y1, uint16_t x2, uint16_t y2)//设置坐标函数
{
    if(x2 > 127) x2 = 127;
    if(y2 > 159) y2 = 159;

    LCD_WR_REG(0x2A); // 列地址
    LCD_WR_DATA(x1);
    LCD_WR_DATA(x2);

    LCD_WR_REG(0x2B); // 行地址
    LCD_WR_DATA(y1);
    LCD_WR_DATA(y2);

    LCD_WR_REG(0x2C);
}


	void LCD_Init(void)
{
    LCD_GPIO_Init();
    LCD_RES_Clr(); delay_ms(100);
    LCD_RES_Set(); delay_ms(100);
    LCD_BLK_Set(); delay_ms(100);

    LCD_WR_REG(0x11); delay_ms(120); // Sleep out

    LCD_WR_REG(0x3A); LCD_WR_DATA8(0x05); // 16bit color

    LCD_WR_REG(0x36); LCD_WR_DATA8(0xC0); // 竖屏正向，或者 0x00

    LCD_WR_REG(0x29); // Display on

    LCD_WR_REG(0x2A); // column window
    LCD_WR_DATA8(0x00); LCD_WR_DATA8(0x02);
    LCD_WR_DATA8(0x00); LCD_WR_DATA8(0x7E);
    LCD_WR_REG(0x2B); // row window
    LCD_WR_DATA8(0x00); LCD_WR_DATA8(0x01);
    LCD_WR_DATA8(0x00); LCD_WR_DATA8(0x9E);
    LCD_WR_REG(0x2C); // write mem
}









