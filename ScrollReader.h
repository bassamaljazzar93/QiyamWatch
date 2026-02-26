/*******************************************************************************
 * QiyamWatch - Scroll Reader Header
 * Handles streaming display of tall surah images with auto-scroll
 ******************************************************************************/

#ifndef SCROLL_READER_H
#define SCROLL_READER_H

#include <Arduino.h>
#include <SD_MMC.h>
#include "Config.h"

// Display area (full screen minus small header)
#define SCROLL_HEADER_HEIGHT    24      // Minimal header for surah name
#define SCROLL_DISPLAY_Y        SCROLL_HEADER_HEIGHT
#define SCROLL_DISPLAY_HEIGHT   (SCREEN_HEIGHT - SCROLL_HEADER_HEIGHT)
#define SCROLL_DISPLAY_WIDTH    SCREEN_WIDTH

// Scroll settings
#define SCROLL_STEP_DEFAULT     2       // Pixels per scroll step
#define SCROLL_SPEED_MIN        1       // Minimum pixels per step
#define SCROLL_SPEED_MAX        10      // Maximum pixels per step
#define AUTO_SCROLL_INTERVAL    50      // ms between auto-scroll steps

// LVGL Binary header
typedef struct {
    uint8_t cf;           // Color format (0x04 = RGB565)
    uint8_t reserved1;
    uint8_t reserved2;
    uint8_t reserved3;
    uint32_t width;
    uint32_t height;
} __attribute__((packed)) LVGLBinHeader;

class ScrollReaderClass {
public:
    static ScrollReaderClass& getInstance() {
        static ScrollReaderClass instance;
        return instance;
    }

    // Initialize
    bool init();

    // Load a surah image
    bool loadSurah(uint8_t surahNum);

    // Scroll control
    void scrollUp(uint16_t pixels);       // Scroll content up (show more below)
    void scrollDown(uint16_t pixels);     // Scroll content down (show more above)
    void scrollTo(uint32_t position);     // Go to specific position
    void scrollToStart();                 // Go to beginning
    void scrollToEnd();                   // Go to end

    // Auto-scroll
    void startAutoScroll();
    void stopAutoScroll();
    void toggleAutoScroll();
    bool isAutoScrolling() const { return _autoScrolling; }

    // Manual scroll (while button pressed)
    void onButtonPressed();
    void onButtonReleased();
    bool isButtonScrolling() const { return _buttonScrolling; }

    // Update (call from main loop)
    void update();

    // Settings
    void setScrollSpeed(uint8_t speed);   // 1-10
    uint8_t getScrollSpeed() const { return _scrollSpeed; }

    // State
    bool isLoaded() const { return _fileOpen; }
    bool isAtStart() const { return _scrollPosition == 0; }
    bool isAtEnd() const { return _scrollPosition >= _maxScroll; }
    uint8_t getCurrentSurah() const { return _currentSurah; }
    uint32_t getScrollPosition() const { return _scrollPosition; }
    uint32_t getImageHeight() const { return _imageHeight; }

    // Progress (0-100%)
    uint8_t getProgress() const;

private:
    ScrollReaderClass();
    ~ScrollReaderClass();
    ScrollReaderClass(const ScrollReaderClass&) = delete;
    ScrollReaderClass& operator=(const ScrollReaderClass&) = delete;

    // Internal methods
    bool openFile(const char* path);
    void closeFile();
    void renderCurrentView();
    void displayLine(uint16_t screenY, uint32_t imageY);

    // File handling
    File _file;
    bool _fileOpen;
    char _currentPath[64];

    // Image info
    uint32_t _imageWidth;
    uint32_t _imageHeight;
    uint32_t _dataOffset;       // Offset to pixel data in file

    // Scroll state
    uint32_t _scrollPosition;   // Current Y position in image
    uint32_t _maxScroll;        // Maximum scroll position
    uint8_t _currentSurah;

    // Auto-scroll
    bool _autoScrolling;
    uint32_t _lastScrollTime;

    // Button scroll
    bool _buttonScrolling;

    // Settings
    uint8_t _scrollSpeed;       // Pixels per step (1-10)

    // Line buffer for reading
    uint16_t* _lineBuffer;
};

// Global instance
#define ScrollReader ScrollReaderClass::getInstance()

#endif // SCROLL_READER_H
