/*******************************************************************************
 * QiyamWatch - State Manager
 * Handles saving and loading user preferences using NVS
 ******************************************************************************/

#ifndef STATE_MANAGER_H
#define STATE_MANAGER_H

#include <Arduino.h>
#include <Preferences.h>
#include "Config.h"

class StateManager {
public:
    // Singleton instance
    static StateManager& getInstance() {
        static StateManager instance;
        return instance;
    }

    // Initialize NVS
    void begin();

    // Save all state
    void saveAll();

    // Reading position
    void saveLastSurah(uint8_t surah);
    void saveLastAyah(uint16_t ayah);
    void savePosition(uint8_t surah, uint16_t ayah);
    uint8_t getLastSurah();
    uint16_t getLastAyah();

    // Display settings
    void saveBrightness(uint8_t brightness);
    void saveAutoNext(uint16_t seconds);
    void saveTheme(uint8_t theme);
    void saveLanguage(uint8_t lang);

    // Scroll settings
    void saveScrollSpeed(uint8_t speed);
    void saveScrollPosition(uint8_t surah, uint32_t position);

    // Quran style
    void saveQuranStyle(uint8_t style);

    // Screen timeout
    void saveScreenTimeout(uint8_t level);

    uint8_t getBrightness();
    uint16_t getAutoNext();
    uint8_t getTheme();
    uint8_t getLanguage();
    uint8_t getScrollSpeed();
    uint32_t getScrollPosition(uint8_t surah);
    uint8_t getQuranStyle();
    uint8_t getScreenTimeout();

    // Current state (in memory)
    uint8_t currentSurah = 1;
    uint16_t currentAyah = 1;
    uint8_t brightness = BRIGHTNESS_DEFAULT;
    uint16_t autoNextSeconds = AUTO_NEXT_DEFAULT;
    uint8_t theme = DEFAULT_THEME;
    uint8_t language = DEFAULT_LANGUAGE;
    uint8_t scrollSpeed = SCROLL_SPEED_DEFAULT;
    uint8_t quranStyle = QURAN_STYLE_DEFAULT;
    uint8_t screenTimeout = 2;  // Default: 2 minutes

private:
    StateManager() {}
    StateManager(const StateManager&) = delete;
    StateManager& operator=(const StateManager&) = delete;

    Preferences preferences;
    bool initialized = false;
};

// Global accessor
#define State StateManager::getInstance()

#endif // STATE_MANAGER_H
