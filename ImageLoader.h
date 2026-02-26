/*******************************************************************************
 * QiyamWatch - Custom Image Loader
 * Loads PNG images from SD card and displays them using LVGL canvas
 ******************************************************************************/

#ifndef IMAGE_LOADER_H
#define IMAGE_LOADER_H

#include <Arduino.h>
#include <lvgl.h>
#include <SD_MMC.h>
#include "Config.h"

// PNG signature bytes
#define PNG_SIGNATURE_SIZE 8

class ImageLoader {
public:
    // Initialize the image loader
    static void init();

    // Load and display image on an LVGL canvas
    // Returns true if successful
    static bool loadToCanvas(const char* path, lv_obj_t* canvas);

    // Load image directly to display buffer (faster, no canvas needed)
    // bgColor: RGB565 color to fill background (0x0000 = black, 0xFFFF = white)
    static bool displayImage(const char* sdPath, int x, int y, int maxWidth, int maxHeight, uint16_t bgColor = 0x0000);

    // Check if file is valid PNG
    static bool isPNG(const char* path);

    // Check if file is valid BMP
    static bool isBMP(const char* path);

    // Get image dimensions without loading
    static bool getImageSize(const char* path, uint16_t* width, uint16_t* height);

private:
    static bool initialized;
};

extern ImageLoader ImgLoader;

#endif // IMAGE_LOADER_H
