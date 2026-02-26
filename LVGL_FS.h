/*******************************************************************************
 * QiyamWatch - LVGL File System Driver
 * Enables LVGL to read images directly from SD card
 ******************************************************************************/

#ifndef LVGL_FS_H
#define LVGL_FS_H

#include <Arduino.h>
#include <lvgl.h>
#include "SD_MMC.h"
#include "Config.h"

// Initialize LVGL file system driver for SD card
void LVGL_FS_Init();

#endif // LVGL_FS_H
