/*******************************************************************************
 * QiyamWatch - Custom Image Loader Implementation
 * Loads LVGL RGB565 binary files from SD card
 ******************************************************************************/

#include "ImageLoader.h"
#include "Display_ST7789.h"

ImageLoader ImgLoader;
bool ImageLoader::initialized = false;

// LVGL Binary file header structure
#pragma pack(push, 1)
typedef struct {
    uint8_t cf;           // Color format (0x04 = RGB565)
    uint8_t reserved1;
    uint8_t reserved2;
    uint8_t reserved3;
    uint32_t width;
    uint32_t height;
} LVGLBinHeader;
#pragma pack(pop)

void ImageLoader::init() {
    initialized = true;
    DEBUG_PRINTLN("ImageLoader: Initialized (LVGL RGB565 BIN format)");
}

bool ImageLoader::isPNG(const char* path) {
    File file = SD_MMC.open(path);
    if (!file) return false;

    uint8_t sig[8];
    file.read(sig, 8);
    file.close();

    return (sig[0] == 0x89 && sig[1] == 0x50 && sig[2] == 0x4E && sig[3] == 0x47);
}

bool ImageLoader::isBMP(const char* path) {
    File file = SD_MMC.open(path);
    if (!file) return false;

    uint8_t sig[2];
    file.read(sig, 2);
    file.close();

    return (sig[0] == 'B' && sig[1] == 'M');
}

bool ImageLoader::getImageSize(const char* path, uint16_t* width, uint16_t* height) {
    File file = SD_MMC.open(path);
    if (!file) return false;

    LVGLBinHeader header;
    file.read((uint8_t*)&header, sizeof(header));
    file.close();

    *width = header.width;
    *height = header.height;
    return true;
}

bool ImageLoader::loadToCanvas(const char* path, lv_obj_t* canvas) {
    return false;
}

// Display LVGL RGB565 binary image directly to screen
bool ImageLoader::displayImage(const char* sdPath, int x, int y, int maxWidth, int maxHeight, uint16_t bgColor) {
    DEBUG_PRINTF("ImageLoader: Opening file: %s\n", sdPath);

    // Check SD card status
    if (SD_MMC.cardType() == CARD_NONE) {
        DEBUG_PRINTLN("ImageLoader: ERROR - SD card not detected!");
        return false;
    }

    File file = SD_MMC.open(sdPath);
    if (!file) {
        DEBUG_PRINTF("ImageLoader: Cannot open %s\n", sdPath);
        return false;
    }

    DEBUG_PRINTF("ImageLoader: File opened, size: %d bytes\n", file.size());

    // Read LVGL binary header
    LVGLBinHeader header;
    file.read((uint8_t*)&header, sizeof(header));

    // Verify format (0x04 = RGB565)
    if (header.cf != 0x04) {
        DEBUG_PRINTF("ImageLoader: Invalid format: 0x%02X (expected 0x04)\n", header.cf);
        file.close();
        return false;
    }

    int imgWidth = header.width;
    int imgHeight = header.height;

    DEBUG_PRINTF("ImageLoader: BIN %dx%d RGB565\n", imgWidth, imgHeight);

    // Limit display area
    int dispWidth = min(imgWidth, maxWidth);
    int dispHeight = min(imgHeight, maxHeight);

    // Center image if smaller than display area
    int offsetX = x + (maxWidth - dispWidth) / 2;
    int offsetY = y + (maxHeight - dispHeight) / 2;

    // Allocate line buffer (RGB565 = 2 bytes per pixel)
    uint16_t* lineBuffer = (uint16_t*)malloc(dispWidth * 2);
    if (!lineBuffer) {
        DEBUG_PRINTLN("ImageLoader: Cannot allocate line buffer");
        file.close();
        return false;
    }

    // Get display driver
    lv_disp_t* disp = lv_disp_get_default();
    if (!disp || !disp->driver || !disp->driver->flush_cb) {
        DEBUG_PRINTLN("ImageLoader: No display driver");
        free(lineBuffer);
        file.close();
        return false;
    }

    // Clear the display area first with background color
    uint16_t* clearBuffer = (uint16_t*)malloc(maxWidth * 2);
    if (clearBuffer) {
        for (int i = 0; i < maxWidth; i++) {
            clearBuffer[i] = bgColor;
        }
        for (int cy = y; cy < y + maxHeight; cy++) {
            lv_area_t clearArea = {(lv_coord_t)x, (lv_coord_t)cy, (lv_coord_t)(x + maxWidth - 1), (lv_coord_t)cy};
            disp->driver->flush_cb(disp->driver, &clearArea, (lv_color_t*)clearBuffer);
            while (disp->driver->draw_buf->flushing) { }
        }
        free(clearBuffer);
    }

    // Read and display image row by row
    for (int row = 0; row < dispHeight; row++) {
        // Seek to the correct row (header size + row * width * 2 bytes)
        file.seek(sizeof(LVGLBinHeader) + row * imgWidth * 2);

        // Read one row of RGB565 pixels
        file.read((uint8_t*)lineBuffer, dispWidth * 2);

        // Draw line to display
        lv_area_t area;
        area.x1 = offsetX;
        area.x2 = offsetX + dispWidth - 1;
        area.y1 = offsetY + row;
        area.y2 = offsetY + row;

        disp->driver->flush_cb(disp->driver, &area, (lv_color_t*)lineBuffer);

        // Wait for flush to complete
        while (disp->driver->draw_buf->flushing) {
            lv_timer_handler();
        }
    }

    free(lineBuffer);
    file.close();

    DEBUG_PRINTF("ImageLoader: Displayed %s at (%d,%d)\n", sdPath, offsetX, offsetY);
    return true;
}
