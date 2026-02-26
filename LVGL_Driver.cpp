/*****************************************************************************
  | File        :   LVGL_Driver.c
  
  | help        : 
    The provided LVGL library file must be installed first
******************************************************************************/
#include "LVGL_Driver.h"

static lv_disp_draw_buf_t draw_buf;
static lv_color_t buf1[ LVGL_BUF_LEN ];
static lv_color_t buf2[ LVGL_BUF_LEN ];
// static lv_color_t* buf1 = (lv_color_t*) heap_caps_malloc(LVGL_BUF_LEN, MALLOC_CAP_SPIRAM);
// static lv_color_t* buf2 = (lv_color_t*) heap_caps_malloc(LVGL_BUF_LEN, MALLOC_CAP_SPIRAM);

// Current rotation state for touch coordinate transformation
// Default to landscape mode (1)
uint8_t LVGL_Rotation = 1;
    


/* Serial debugging */
void Lvgl_print(const char * buf)
{
    // Serial.printf(buf);
    // Serial.flush();
}

/*  Display flushing 
    Displays LVGL content on the LCD
    This function implements associating LVGL data to the LCD screen
*/
void Lvgl_Display_LCD( lv_disp_drv_t *disp_drv, const lv_area_t *area, lv_color_t *color_p )
{
  LCD_addWindow(area->x1, area->y1, area->x2, area->y2, ( uint16_t *)&color_p->full);
  lv_disp_flush_ready( disp_drv );
}
/*Read the touchpad with rotation support*/
void Lvgl_Touchpad_Read( lv_indev_drv_t * indev_drv, lv_indev_data_t * data )
{
  uint16_t touchpad_x[5] = {0};
  uint16_t touchpad_y[5] = {0};
  uint16_t strength[5]   = {0};
  uint8_t touchpad_cnt = 0;
  Touch_Read_Data();
  uint8_t touchpad_pressed = Touch_Get_XY(touchpad_x, touchpad_y, strength, &touchpad_cnt, CST328_LCD_TOUCH_MAX_POINTS);
  if (touchpad_pressed && touchpad_cnt > 0) {
    uint16_t raw_x = touchpad_x[0];
    uint16_t raw_y = touchpad_y[0];
    uint16_t transformed_x, transformed_y;

    // Transform touch coordinates based on current rotation
    // Raw touch is always in Portrait orientation (240x320)
    switch (LVGL_Rotation) {
      case 0:  // Portrait (0°) - no transformation
        transformed_x = raw_x;
        transformed_y = raw_y;
        break;
      case 1:  // Landscape (90° CW) - screen is 320x240
        transformed_x = raw_y;
        transformed_y = (LCD_WIDTH - 1) - raw_x;
        break;
      case 2:  // Portrait Inverted (180°) - screen is 240x320
        transformed_x = (LCD_WIDTH - 1) - raw_x;
        transformed_y = (LCD_HEIGHT - 1) - raw_y;
        break;
      case 3:  // Landscape Inverted (270° CW) - screen is 320x240
        transformed_x = (LCD_HEIGHT - 1) - raw_y;
        transformed_y = raw_x;
        break;
      default:
        transformed_x = raw_x;
        transformed_y = raw_y;
        break;
    }

    data->point.x = transformed_x;
    data->point.y = transformed_y;
    data->state = LV_INDEV_STATE_PR;
    // printf("LVGL Touch: raw(%u,%u) -> transformed(%u,%u) rot=%d\r\n",
    //        raw_x, raw_y, transformed_x, transformed_y, LVGL_Rotation);
  } else {
    data->state = LV_INDEV_STATE_REL;
  }
}
void example_increase_lvgl_tick(void *arg)
{
    /* Tell LVGL how many milliseconds has elapsed */
    lv_tick_inc(EXAMPLE_LVGL_TICK_PERIOD_MS);
}
void Lvgl_Init(void)
{
  lv_init();
  lv_disp_draw_buf_init( &draw_buf, buf1, buf2, LVGL_BUF_LEN);

  /*Initialize the display*/
  static lv_disp_drv_t disp_drv;
  lv_disp_drv_init( &disp_drv );
  /*Change the following line to your display resolution*/
  disp_drv.hor_res = LVGL_WIDTH;
  disp_drv.ver_res = LVGL_HEIGHT;
  disp_drv.flush_cb = Lvgl_Display_LCD;
  disp_drv.full_refresh = 1;                    /**< 1: Always make the whole screen redrawn*/
  disp_drv.draw_buf = &draw_buf;
  lv_disp_drv_register( &disp_drv );

  /*Initialize the (dummy) input device driver*/
  static lv_indev_drv_t indev_drv;
  lv_indev_drv_init( &indev_drv );
  indev_drv.type = LV_INDEV_TYPE_POINTER;
  indev_drv.read_cb = Lvgl_Touchpad_Read;
  lv_indev_drv_register( &indev_drv );

  // Screen initialized - UI will be created by QiyamWatch

  const esp_timer_create_args_t lvgl_tick_timer_args = {
    .callback = &example_increase_lvgl_tick,
    .name = "lvgl_tick"
  };
  esp_timer_handle_t lvgl_tick_timer = NULL;
  esp_timer_create(&lvgl_tick_timer_args, &lvgl_tick_timer);
  esp_timer_start_periodic(lvgl_tick_timer, EXAMPLE_LVGL_TICK_PERIOD_MS * 1000);

}
void Lvgl_Loop(void)
{
  lv_timer_handler(); /* let the GUI do its work */
}

// Set rotation for LCD and touch input
// 0 = Portrait, 1 = Landscape, 2 = Portrait Inverted, 3 = Landscape Inverted
void LVGL_SetRotation(uint8_t rotation)
{
    if (rotation > 3) rotation = 0;
    LVGL_Rotation = rotation;

    // Set LCD hardware rotation
    LCD_SetRotation(rotation);

    printf("LVGL: Rotation set to %d\n", rotation);

    // Note: LVGL display dimensions are set at init time and cannot be changed
    // without reinitializing. For full rotation support, the device should
    // restart after changing rotation setting.
}
