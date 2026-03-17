#ifndef __LCD_DISPLAY_H__
#define __LCD_DISPLAY_H__

#include <stdint.h>

// LCD显示相关函数
void update_sensor_display(void);
void update_track_case_display(void);
void update_square_state_display(void);  
void update_corner_count_display(void);   
void update_pid_display(void);
void update_lcd_display(void);
void lcd_display_init(void);
void force_refresh_lcd(void);
void update_control_state_display(void);
void update_circle_count_display(void);


#endif