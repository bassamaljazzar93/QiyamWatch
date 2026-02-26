/*******************************************************************************
 * QiyamWatch - Scroll Reader Implementation
 * Handles streaming display of tall surah images with auto-scroll
 ******************************************************************************/

#include "ScrollReader.h"
#include "LVGL_Driver.h"
#include "StateManager.h"
#include <SD_MMC.h>

ScrollReaderClass::ScrollReaderClass()
    : _fileOpen(false)
    , _imageWidth(0)
    , _imageHeight(0)
    , _dataOffset(0)
    , _scrollPosition(0)
    , _maxScroll(0)
    , _currentSurah(0)
    , _autoScrolling(false)
    , _lastScrollTime(0)
    , _buttonScrolling(false)
    , _scrollSpeed(SCROLL_STEP_DEFAULT)
    , _lineBuffer(nullptr)
{
    _currentPath[0] = '\0';
}

ScrollReaderClass::~ScrollReaderClass() {
    closeFile();
    if (_lineBuffer) {
        free(_lineBuffer);
        _lineBuffer = nullptr;
    }
}

bool ScrollReaderClass::init() {
    // Allocate line buffer (one line of pixels)
    if (!_lineBuffer) {
        _lineBuffer = (uint16_t*)malloc(SCROLL_DISPLAY_WIDTH * sizeof(uint16_t));
        if (!_lineBuffer) {
            DEBUG_PRINTLN("ScrollReader: Failed to allocate line buffer");
            return false;
        }
    }

    DEBUG_PRINTLN("ScrollReader: Initialized");
    return true;
}

bool ScrollReaderClass::openFile(const char* path) {
    closeFile();

    _file = SD_MMC.open(path, FILE_READ);
    if (!_file) {
        DEBUG_PRINTF("ScrollReader: Failed to open %s\n", path);
        return false;
    }

    // Read LVGL binary header
    LVGLBinHeader header;
    if (_file.read((uint8_t*)&header, sizeof(header)) != sizeof(header)) {
        DEBUG_PRINTLN("ScrollReader: Failed to read header");
        _file.close();
        return false;
    }

    // Validate
    if (header.cf != 0x04) {
        DEBUG_PRINTF("ScrollReader: Invalid format 0x%02X\n", header.cf);
        _file.close();
        return false;
    }

    _imageWidth = header.width;
    _imageHeight = header.height;
    _dataOffset = sizeof(header);

    // Calculate max scroll
    if (_imageHeight > SCROLL_DISPLAY_HEIGHT) {
        _maxScroll = _imageHeight - SCROLL_DISPLAY_HEIGHT;
    } else {
        _maxScroll = 0;
    }

    strncpy(_currentPath, path, sizeof(_currentPath) - 1);
    _fileOpen = true;

    DEBUG_PRINTF("ScrollReader: Opened %s (%dx%d, maxScroll=%d)\n",
                 path, _imageWidth, _imageHeight, _maxScroll);

    return true;
}

void ScrollReaderClass::closeFile() {
    if (_fileOpen) {
        _file.close();
        _fileOpen = false;
    }
    _autoScrolling = false;
    _buttonScrolling = false;
}

bool ScrollReaderClass::loadSurah(uint8_t surahNum) {
    if (surahNum < 1 || surahNum > TOTAL_SURAHS) {
        return false;
    }

    // Build path to surah image based on selected style
    char path[64];
    uint8_t style = State.getQuranStyle();
    snprintf(path, sizeof(path), "/quran/style%d/%03d.bin", style, surahNum);

    if (!openFile(path)) {
        return false;
    }

    _currentSurah = surahNum;
    _scrollPosition = 0;
    _autoScrolling = false;
    _buttonScrolling = false;

    // Render initial view
    renderCurrentView();

    DEBUG_PRINTF("ScrollReader: Loaded Surah %d\n", surahNum);
    return true;
}

void ScrollReaderClass::displayLine(uint16_t screenY, uint32_t imageY) {
    if (!_fileOpen || imageY >= _imageHeight) {
        return;
    }

    // Calculate file position for this line
    uint32_t lineOffset = _dataOffset + (imageY * _imageWidth * 2);

    // Seek to line
    if (!_file.seek(lineOffset)) {
        return;
    }

    // Read line data
    size_t bytesToRead = _imageWidth * 2;
    if (bytesToRead > SCROLL_DISPLAY_WIDTH * 2) {
        bytesToRead = SCROLL_DISPLAY_WIDTH * 2;
    }

    if (_file.read((uint8_t*)_lineBuffer, bytesToRead) != bytesToRead) {
        return;
    }

    // Get display
    lv_disp_t* disp = lv_disp_get_default();
    if (!disp || !disp->driver || !disp->driver->flush_cb) {
        return;
    }

    // Flush line to display
    lv_area_t area = {
        0,
        (lv_coord_t)(SCROLL_DISPLAY_Y + screenY),
        (lv_coord_t)(_imageWidth - 1),
        (lv_coord_t)(SCROLL_DISPLAY_Y + screenY)
    };

    disp->driver->flush_cb(disp->driver, &area, (lv_color_t*)_lineBuffer);

    // Wait for flush to complete
    while (disp->driver->draw_buf->flushing) {
        // Yield
    }
}

void ScrollReaderClass::renderCurrentView() {
    if (!_fileOpen) {
        return;
    }

    lv_disp_t* disp = lv_disp_get_default();
    if (!disp || !disp->driver || !disp->driver->flush_cb) return;

    // Calculate how many lines to render
    uint16_t linesToRender = min((uint32_t)SCROLL_DISPLAY_HEIGHT, _imageHeight - _scrollPosition);

    // Calculate file position for first visible line
    uint32_t startOffset = _dataOffset + (_scrollPosition * _imageWidth * 2);
    _file.seek(startOffset);

    // Read and render in chunks for better performance
    const int CHUNK_LINES = 10;  // Process 10 lines at a time for smoother rendering

    for (uint16_t startLine = 0; startLine < linesToRender; startLine += CHUNK_LINES) {
        uint16_t chunkLines = min((int)(linesToRender - startLine), CHUNK_LINES);

        for (uint16_t i = 0; i < chunkLines; i++) {
            uint16_t screenY = startLine + i;

            // Read line data
            size_t bytesToRead = _imageWidth * 2;
            if (bytesToRead > SCROLL_DISPLAY_WIDTH * 2) {
                bytesToRead = SCROLL_DISPLAY_WIDTH * 2;
            }

            if (_file.read((uint8_t*)_lineBuffer, bytesToRead) == bytesToRead) {
                // Flush line to display
                lv_area_t area = {
                    0,
                    (lv_coord_t)(SCROLL_DISPLAY_Y + screenY),
                    (lv_coord_t)(_imageWidth - 1),
                    (lv_coord_t)(SCROLL_DISPLAY_Y + screenY)
                };

                disp->driver->flush_cb(disp->driver, &area, (lv_color_t*)_lineBuffer);

                // Wait for flush to complete
                while (disp->driver->draw_buf->flushing) {
                    taskYIELD();  // Allow other tasks to run
                }
            }
        }
    }

    // Fill remaining area with background if image is shorter
    if (linesToRender < SCROLL_DISPLAY_HEIGHT) {
        uint16_t bgColor = 0x0841;  // Dark background
        for (int i = 0; i < SCROLL_DISPLAY_WIDTH; i++) {
            _lineBuffer[i] = bgColor;
        }

        for (uint16_t y = linesToRender; y < SCROLL_DISPLAY_HEIGHT; y++) {
            lv_area_t area = {
                0, (lv_coord_t)(SCROLL_DISPLAY_Y + y),
                (lv_coord_t)(SCROLL_DISPLAY_WIDTH - 1), (lv_coord_t)(SCROLL_DISPLAY_Y + y)
            };
            disp->driver->flush_cb(disp->driver, &area, (lv_color_t*)_lineBuffer);
            while (disp->driver->draw_buf->flushing) {
                taskYIELD();
            }
        }
    }
}

void ScrollReaderClass::scrollUp(uint16_t pixels) {
    if (!_fileOpen || _scrollPosition >= _maxScroll) {
        return;
    }

    uint32_t newPos = _scrollPosition + pixels;
    if (newPos > _maxScroll) {
        newPos = _maxScroll;
    }

    if (newPos != _scrollPosition) {
        _scrollPosition = newPos;
        renderCurrentView();
    }
}

void ScrollReaderClass::scrollDown(uint16_t pixels) {
    if (!_fileOpen || _scrollPosition == 0) {
        return;
    }

    if (pixels > _scrollPosition) {
        _scrollPosition = 0;
    } else {
        _scrollPosition -= pixels;
    }

    renderCurrentView();
}

void ScrollReaderClass::scrollTo(uint32_t position) {
    if (position > _maxScroll) {
        position = _maxScroll;
    }
    if (_scrollPosition != position) {
        _scrollPosition = position;
        renderCurrentView();
    }
}

void ScrollReaderClass::scrollToStart() {
    if (_scrollPosition != 0) {
        _scrollPosition = 0;
        renderCurrentView();
    }
}

void ScrollReaderClass::scrollToEnd() {
    if (_scrollPosition != _maxScroll) {
        _scrollPosition = _maxScroll;
        renderCurrentView();
    }
}

void ScrollReaderClass::startAutoScroll() {
    _autoScrolling = true;
    _lastScrollTime = millis();
    DEBUG_PRINTLN("ScrollReader: Auto-scroll started");
}

void ScrollReaderClass::stopAutoScroll() {
    _autoScrolling = false;
    DEBUG_PRINTLN("ScrollReader: Auto-scroll stopped");
}

void ScrollReaderClass::toggleAutoScroll() {
    if (_autoScrolling) {
        stopAutoScroll();
    } else {
        startAutoScroll();
    }
}

void ScrollReaderClass::onButtonPressed() {
    _buttonScrolling = true;
    _lastScrollTime = millis();
}

void ScrollReaderClass::onButtonReleased() {
    _buttonScrolling = false;
}

void ScrollReaderClass::update() {
    if (!_fileOpen) {
        return;
    }

    uint32_t now = millis();

    // Auto-scroll or button scroll
    if (_autoScrolling || _buttonScrolling) {
        if (now - _lastScrollTime >= AUTO_SCROLL_INTERVAL) {
            _lastScrollTime = now;

            if (_scrollPosition < _maxScroll) {
                scrollUp(_scrollSpeed);
            } else {
                // Reached end of surah
                if (_autoScrolling) {
                    stopAutoScroll();

                    // Auto-advance to next surah
                    if (_currentSurah < TOTAL_SURAHS) {
                        DEBUG_PRINTLN("ScrollReader: Auto-advancing to next surah");
                        loadSurah(_currentSurah + 1);
                        startAutoScroll();
                    }
                }
            }
        }
    }
}

void ScrollReaderClass::setScrollSpeed(uint8_t speed) {
    if (speed < SCROLL_SPEED_MIN) speed = SCROLL_SPEED_MIN;
    if (speed > SCROLL_SPEED_MAX) speed = SCROLL_SPEED_MAX;
    _scrollSpeed = speed;
    DEBUG_PRINTF("ScrollReader: Speed set to %d\n", _scrollSpeed);
}

uint8_t ScrollReaderClass::getProgress() const {
    if (_maxScroll == 0) {
        return 100;
    }
    return (uint8_t)((_scrollPosition * 100) / _maxScroll);
}
