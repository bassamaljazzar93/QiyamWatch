/*******************************************************************************
 * QiyamWatch - ساعة القيام
 * Quran Reading Watch for Night Prayer
 *
 * A dedicated device for reading Quran during Qiyam (night prayer)
 * without the distractions of a smartphone.
 *
 * Features:
 * - Display Quran ayahs with surah titles and basmala
 * - Surah index with title images
 * - Swipe navigation (left/right for next/prev)
 * - External button for page navigation
 * - Auto-next timer
 * - Dark/Light theme support
 * - Saves reading position (surah + ayah)
 * - Battery indicator
 *
 * Hardware: Waveshare ESP32-S3-Touch-LCD-2.8 (320x240 landscape)
 *
 * Author: QiyamWatch Project
 * License: MIT
 ******************************************************************************/

// ==================== Includes ====================
#include <Arduino.h>
#include <WiFi.h>

// Display and Touch Drivers
#include "Display_ST7789.h"
#include "Touch_CST328.h"
#include "SD_Card.h"
#include "BAT_Driver.h"
#include "PWR_Key.h"
#include "I2C_Driver.h"
#include "LVGL_Driver.h"

// QiyamWatch modules
#include "Config.h"
#include "StateManager.h"
#include "SurahManager.h"
#include "PowerManager.h"
#include "UI_Screens.h"
#include "ExternalButton.h"
#include "LVGL_FS.h"
#include "ImageLoader.h"
#include "ScrollReader.h"

// ==================== Global Variables ====================
static unsigned long lastBatteryUpdate = 0;
static const unsigned long BATTERY_UPDATE_INTERVAL = 30000; // 30 seconds

// ==================== Background Task ====================
void BackgroundTask(void *parameter) {
    while (1) {
        // Update battery readings
        BAT_Get_Volts();

        // Check power button
        PWR_Loop();

        // Check for inactivity (sleep timeout)
        Power.checkInactivity();

        // Update external button
        ExtButton.update();

        vTaskDelay(pdMS_TO_TICKS(50));
    }
}

// ==================== Setup ====================
void setup() {
    // Initialize Serial for debugging
    #if DEBUG_SERIAL
    Serial.begin(DEBUG_BAUD_RATE);
    delay(100);
    Serial.println("\n\n");
    Serial.println("========================================");
    Serial.println("   ساعة القيام - QiyamWatch");
    Serial.println("   قارئ القرآن الكريم");
    Serial.println("========================================");
    Serial.println();
    #endif

    DEBUG_PRINTLN("Initializing hardware...");

    // Disable WiFi and Bluetooth for power saving
    WiFi.mode(WIFI_OFF);
    btStop();

    // Initialize hardware drivers
    Flash_test();           // Test flash memory
    PWR_Init();            // Power control
    BAT_Init();            // Battery monitoring
    I2C_Init();            // I2C bus
    Backlight_Init();      // Display backlight

    DEBUG_PRINTLN("Initializing SD card...");
    SD_Init();  // SD_Init is void, check result via SD_MMC

    // Test SD card directly
    DEBUG_PRINTLN("Testing SD card files...");
    // Test for surah images (new scroll format)
    if (SD_MMC.exists("/quran/surahs/001.bin")) {
        DEBUG_PRINTLN("SD TEST: FOUND /quran/surahs/001.bin (scroll format)");
        File f = SD_MMC.open("/quran/surahs/001.bin");
        if (f) {
            DEBUG_PRINTF("SD TEST: File size = %d bytes\n", f.size());
            f.close();
        }
    } else if (SD_MMC.exists("/quran/dark/001/001_000.bin")) {
        DEBUG_PRINTLN("SD TEST: FOUND /quran/dark/001/001_000.bin (old format)");
    } else {
        DEBUG_PRINTLN("SD TEST: Quran files NOT found!");
        // List root
        DEBUG_PRINTLN("SD TEST: Listing root...");
        File root = SD_MMC.open("/");
        if (root) {
            File file = root.openNextFile();
            while (file) {
                DEBUG_PRINTF("  %s %s\n", file.isDirectory() ? "[D]" : "[F]", file.name());
                file = root.openNextFile();
            }
            root.close();
        }
    }

    DEBUG_PRINTLN("Initializing display...");
    LCD_Init();            // LCD display

    // Set landscape rotation (320x240)
    DEBUG_PRINTLN("Setting landscape mode (320x240)...");
    LCD_SetRotation(DEFAULT_ROTATION);

    DEBUG_PRINTLN("Initializing LVGL...");
    Lvgl_Init();           // LVGL graphics library

    DEBUG_PRINTLN("Initializing LVGL file system...");
    LVGL_FS_Init();        // LVGL file system for SD card

    // Initialize QiyamWatch modules
    DEBUG_PRINTLN("Initializing QiyamWatch modules...");

    // State manager (load saved settings)
    State.begin();

    // Power manager (brightness, night mode)
    Power.begin();

    // Surah manager
    if (!Surahs.init()) {
        DEBUG_PRINTLN("ERROR: Surah manager initialization failed!");
    }

    // Set theme from saved state
    Surahs.setTheme(State.getTheme());

    // External button
    ExtButton.init();

    // Image loader
    ImgLoader.init();

    // Scroll reader
    ScrollReader.init();
    ScrollReader.setScrollSpeed(State.getScrollSpeed());

    // Initialize UI
    DEBUG_PRINTLN("Creating UI screens...");
    UI_Init();

    // Start background task
    xTaskCreatePinnedToCore(
        BackgroundTask,
        "BackgroundTask",
        4096,
        NULL,
        1,
        NULL,
        0  // Run on core 0
    );

    DEBUG_PRINTLN("\n========================================");
    DEBUG_PRINTLN("   ساعة القيام جاهزة!");
    DEBUG_PRINTLN("   QiyamWatch Ready!");
    DEBUG_PRINTLN("========================================\n");
}

// ==================== Main Loop ====================
void loop() {
    // Handle LVGL tasks
    Lvgl_Loop();

    // Update scroll reader (auto-scroll, button scroll)
    UI_UpdateScrollReader();

    // Update battery indicator periodically
    if (millis() - lastBatteryUpdate > BATTERY_UPDATE_INTERVAL) {
        UI_UpdateBatteryIndicator();
        lastBatteryUpdate = millis();
    }

    // Small delay to prevent CPU hogging
    vTaskDelay(pdMS_TO_TICKS(5));
}
