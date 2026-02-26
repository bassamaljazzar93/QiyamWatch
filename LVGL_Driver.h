#pragma once

#include <lvgl.h>
#include "lv_conf.h"
#include <demos/lv_demos.h>
#include <esp_heap_caps.h>
#include "Display_ST7789.h"
#include "Touch_CST328.h"

// For landscape mode: width = 320, height = 240
#define LVGL_WIDTH     320
#define LVGL_HEIGHT    240
#define LVGL_BUF_LEN  (LVGL_WIDTH * LVGL_HEIGHT / 10)

#define EXAMPLE_LVGL_TICK_PERIOD_MS  2

// Current LVGL rotation state
extern uint8_t LVGL_Rotation;

void Lvgl_print(const char * buf);
void Lvgl_Display_LCD( lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p ); // Displays LVGL content on the LCD.    This function implements associating LVGL data to the LCD screen
void Lvgl_Touchpad_Read( lv_indev_drv_t * indev_drv, lv_indev_data_t * data );                // Read the touchpad
void example_increase_lvgl_tick(void *arg);

void Lvgl_Init(void);
void Lvgl_Loop(void);

// Rotation support - sets LCD hardware rotation and transforms touch coordinates
void LVGL_SetRotation(uint8_t rotation);

// Reinitialize display with new rotation - updates LVGL dimensions immediately
void LVGL_Reinit_Display(uint8_t rotation);
