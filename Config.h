/*******************************************************************************
 * QiyamWatch - ساعة القيام - Quran Reading Watch for Night Prayer
 * Configuration File
 *
 * Author: QiyamWatch Project
 * License: MIT
 ******************************************************************************/

#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>

// ==================== Language Settings ====================
// 0 = English, 1 = Arabic (العربية)
#define DEFAULT_LANGUAGE        1

// ==================== Quran Settings ====================
#define TOTAL_SURAHS            114     // Total number of Surahs
#define QURAN_CONTENT_PATH      "/quran"  // Base path on SD card
#define QURAN_IMAGE_FORMAT      "bin"   // Image format (LVGL RGB565 binary)

// Surah that doesn't have Basmala
#define SURAH_TAWBA             9       // Surah At-Tawba (no Basmala)
#define SURAH_FATIHA            1       // Al-Fatiha (Basmala is first ayah)

// ==================== Display Settings ====================
// Screen orientation: Landscape mode (320 width x 240 height)
#define DEFAULT_ROTATION        1       // 1 = Landscape

// Physical screen dimensions (hardware is 240x320, we use landscape)
#define SCREEN_WIDTH_PHYSICAL   240
#define SCREEN_HEIGHT_PHYSICAL  320

// Logical dimensions (after rotation to landscape)
#define SCREEN_WIDTH            320
#define SCREEN_HEIGHT           240

// ==================== Brightness Settings ====================
#define BRIGHTNESS_MIN          5       // Minimum brightness (%)
#define BRIGHTNESS_MAX          100     // Maximum brightness (%)
#define BRIGHTNESS_DEFAULT      20      // Default brightness for night reading
#define BRIGHTNESS_STEP         5       // Step for brightness adjustment

// ==================== Scroll Settings ====================
#define SCROLL_SPEED_MIN        1       // Minimum scroll speed (pixels/step)
#define SCROLL_SPEED_MAX        10      // Maximum scroll speed (pixels/step)
#define SCROLL_SPEED_DEFAULT    3       // Default scroll speed
#define AUTO_SCROLL_DEFAULT     false   // Auto-scroll off by default

// ==================== Quran Style Settings ====================
// 3 reading styles available
#define QURAN_STYLE_DARK        1       // Dark theme (inverted)
#define QURAN_STYLE_TAJWEED     2       // Tajweed colored
#define QURAN_STYLE_WASAT       3       // Wasat clean
#define QURAN_STYLE_MIN         1
#define QURAN_STYLE_MAX         3
#define QURAN_STYLE_DEFAULT     QURAN_STYLE_DARK

// ==================== Auto-Next Settings (Legacy) ====================
#define AUTO_NEXT_MIN           0       // 0 = disabled
#define AUTO_NEXT_MAX           300     // Maximum seconds
#define AUTO_NEXT_DEFAULT       0       // Default: disabled
#define AUTO_NEXT_STEP          5       // Step in seconds

// ==================== Theme Settings ====================
#define THEME_DARK              0       // Dark theme (default)
#define THEME_LIGHT             1       // Light theme
#define DEFAULT_THEME           THEME_DARK

// ==================== Power Settings ====================
#define LOW_BATTERY_THRESHOLD   10      // Low battery warning at 10%
#define SLEEP_TIMEOUT_MS        300000  // Sleep after 5 minutes of inactivity

// ==================== Touch/Gesture Settings ====================
#define SWIPE_THRESHOLD         40      // Minimum pixels for swipe detection
#define LONG_PRESS_MS           800     // Long press duration for menu
#define DEBOUNCE_MS             150     // Touch debounce time

// ==================== External Button Settings ====================
// WARNING: GPIO16 is used by SD card (SD_D0)! Do NOT use it for buttons!
#define BUTTON_NEXT_PIN         15      // GPIO15 - Next ayah button (only available button)
#define BUTTON_PREV_PIN         -1      // Disabled - GPIO16 conflicts with SD card
#define EXTERNAL_BUTTON_PIN     15      // Legacy - use BUTTON_NEXT_PIN
#define BUTTON_DEBOUNCE_MS      50      // Button debounce time

// ==================== NVS Storage Keys ====================
#define NVS_NAMESPACE           "qiyam"
#define NVS_KEY_SURAH           "last_surah"
#define NVS_KEY_AYAH            "last_ayah"
#define NVS_KEY_BRIGHTNESS      "brightness"
#define NVS_KEY_AUTO_NEXT       "auto_next"
#define NVS_KEY_THEME           "theme"
#define NVS_KEY_LANGUAGE        "language"

// ==================== UI Colors - Dark Theme ====================
// Main colors
#define COLOR_BG_DARK           lv_color_hex(0x121212)  // Deep black
#define COLOR_TEXT_DARK         lv_color_hex(0xE0E0E0)  // Light gray text
#define COLOR_ACCENT_DARK       lv_color_hex(0x1DB954)  // Green accent (Spotify-like)
#define COLOR_SECONDARY_DARK    lv_color_hex(0x282828)  // Card/surface color
#define COLOR_MUTED_DARK        lv_color_hex(0x535353)  // Muted text/icons

// ==================== UI Colors - Light Theme ====================
#define COLOR_BG_LIGHT          lv_color_hex(0xFFFBE6)  // Warm white
#define COLOR_TEXT_LIGHT        lv_color_hex(0x1A1A1A)  // Dark text
#define COLOR_ACCENT_LIGHT      lv_color_hex(0x1B5E20)  // Green accent
#define COLOR_SECONDARY_LIGHT   lv_color_hex(0xF5F5F5)  // Light surface
#define COLOR_MUTED_LIGHT       lv_color_hex(0x757575)  // Muted text

// ==================== Common UI Colors ====================
#define COLOR_BUTTON_BG         lv_color_hex(0x1DB954)  // Button background
#define COLOR_BUTTON_TEXT       lv_color_hex(0xFFFFFF)  // Button text
#define COLOR_BACK_ARROW        lv_color_hex(0x666666)  // Subtle back arrow
#define COLOR_WARNING           lv_color_hex(0xFFA726)  // Warning orange
#define COLOR_ERROR             lv_color_hex(0xEF5350)  // Error red

// ==================== UI Dimensions ====================
#define HEADER_HEIGHT           36      // Top bar height
#define FOOTER_HEIGHT           0       // No footer in new design
#define BUTTON_HEIGHT           44      // Standard button height
#define BUTTON_MARGIN           8       // Margin between buttons
#define PADDING                 12      // General padding
#define CORNER_RADIUS           8       // Rounded corners

// ==================== Content Display ====================
#define SURAH_TITLE_HEIGHT      40      // Height for surah title area
#define BASMALA_HEIGHT          35      // Height for basmala
#define AYAH_DISPLAY_HEIGHT     (SCREEN_HEIGHT - HEADER_HEIGHT)

// ==================== List/Index Settings ====================
#define INDEX_ITEM_HEIGHT       50      // Height of each surah in index
#define INDEX_VISIBLE_ITEMS     4       // Number of visible items

// ==================== Debug Settings ====================
#define DEBUG_SERIAL            true
#define DEBUG_BAUD_RATE         115200

#if DEBUG_SERIAL
  #define DEBUG_PRINT(x)        Serial.print(x)
  #define DEBUG_PRINTLN(x)      Serial.println(x)
  #define DEBUG_PRINTF(...)     Serial.printf(__VA_ARGS__)
#else
  #define DEBUG_PRINT(x)
  #define DEBUG_PRINTLN(x)
  #define DEBUG_PRINTF(...)
#endif

// ==================== SD Card Paths ====================
#define PATH_DARK_THEME         "/quran/dark"
#define PATH_LIGHT_THEME        "/quran/transparent"
#define PATH_TITLES             "titles"
#define PATH_BASMALA            "basmala"
#define PATH_INDEX              "/quran/index.csv"

#endif // CONFIG_H
