/*******************************************************************************
 * QiyamWatch - State Manager Implementation
 ******************************************************************************/

#include "StateManager.h"

void StateManager::begin() {
    if (initialized) return;

    preferences.begin(NVS_NAMESPACE, false);

    // TEMPORARY: Force dark theme (remove this later)
    preferences.putUChar(NVS_KEY_THEME, THEME_DARK);

    // Load saved state or use defaults
    currentSurah = preferences.getUChar(NVS_KEY_SURAH, 1);
    currentAyah = preferences.getUShort(NVS_KEY_AYAH, 1);
    brightness = preferences.getUChar(NVS_KEY_BRIGHTNESS, BRIGHTNESS_DEFAULT);
    autoNextSeconds = preferences.getUShort(NVS_KEY_AUTO_NEXT, AUTO_NEXT_DEFAULT);
    theme = preferences.getUChar(NVS_KEY_THEME, DEFAULT_THEME);
    language = preferences.getUChar(NVS_KEY_LANGUAGE, DEFAULT_LANGUAGE);

    // Validate loaded values
    if (currentSurah < 1 || currentSurah > TOTAL_SURAHS) {
        currentSurah = 1;
    }
    if (currentAyah < 1) {
        currentAyah = 1;
    }
    if (brightness < BRIGHTNESS_MIN || brightness > BRIGHTNESS_MAX) {
        brightness = BRIGHTNESS_DEFAULT;
    }
    if (autoNextSeconds > AUTO_NEXT_MAX) {
        autoNextSeconds = AUTO_NEXT_DEFAULT;
    }
    if (theme > 1) theme = DEFAULT_THEME;
    if (language > 1) language = DEFAULT_LANGUAGE;

    // Load scroll speed
    scrollSpeed = preferences.getUChar("scroll_speed", SCROLL_SPEED_DEFAULT);
    if (scrollSpeed < SCROLL_SPEED_MIN || scrollSpeed > SCROLL_SPEED_MAX) {
        scrollSpeed = SCROLL_SPEED_DEFAULT;
    }

    // Load quran style
    quranStyle = preferences.getUChar("quran_style", QURAN_STYLE_DEFAULT);
    if (quranStyle < QURAN_STYLE_MIN || quranStyle > QURAN_STYLE_MAX) {
        quranStyle = QURAN_STYLE_DEFAULT;
    }

    // Load screen timeout
    screenTimeout = preferences.getUChar("screen_timeout", 2);
    if (screenTimeout > 5) {
        screenTimeout = 2;
    }

    initialized = true;

    DEBUG_PRINTLN("StateManager: Initialized");
    DEBUG_PRINTF("  Surah: %d, Ayah: %d\n", currentSurah, currentAyah);
    DEBUG_PRINTF("  Brightness: %d%%\n", brightness);
    DEBUG_PRINTF("  Auto-Next: %d sec\n", autoNextSeconds);
    DEBUG_PRINTF("  Theme: %s\n", theme == THEME_DARK ? "Dark" : "Light");
    DEBUG_PRINTF("  Language: %s\n", language == 1 ? "Arabic" : "English");
}

void StateManager::saveAll() {
    savePosition(currentSurah, currentAyah);
    saveBrightness(brightness);
    saveAutoNext(autoNextSeconds);
    saveTheme(theme);
    DEBUG_PRINTLN("StateManager: All settings saved");
}

void StateManager::saveLastSurah(uint8_t surah) {
    if (surah >= 1 && surah <= TOTAL_SURAHS) {
        currentSurah = surah;
        preferences.putUChar(NVS_KEY_SURAH, surah);
        DEBUG_PRINTF("StateManager: Surah saved: %d\n", surah);
    }
}

void StateManager::saveLastAyah(uint16_t ayah) {
    if (ayah >= 1) {
        currentAyah = ayah;
        preferences.putUShort(NVS_KEY_AYAH, ayah);
        DEBUG_PRINTF("StateManager: Ayah saved: %d\n", ayah);
    }
}

void StateManager::savePosition(uint8_t surah, uint16_t ayah) {
    saveLastSurah(surah);
    saveLastAyah(ayah);
}

void StateManager::saveBrightness(uint8_t bright) {
    if (bright >= BRIGHTNESS_MIN && bright <= BRIGHTNESS_MAX) {
        brightness = bright;
        preferences.putUChar(NVS_KEY_BRIGHTNESS, bright);
        DEBUG_PRINTF("StateManager: Brightness saved: %d%%\n", bright);
    }
}

void StateManager::saveAutoNext(uint16_t seconds) {
    if (seconds <= AUTO_NEXT_MAX) {
        autoNextSeconds = seconds;
        preferences.putUShort(NVS_KEY_AUTO_NEXT, seconds);
        DEBUG_PRINTF("StateManager: Auto-next saved: %d sec\n", seconds);
    }
}

void StateManager::saveTheme(uint8_t t) {
    if (t <= 1) {
        theme = t;
        preferences.putUChar(NVS_KEY_THEME, t);
        DEBUG_PRINTF("StateManager: Theme saved: %s\n", t == THEME_DARK ? "Dark" : "Light");
    }
}

void StateManager::saveLanguage(uint8_t lang) {
    if (lang <= 1) {
        language = lang;
        preferences.putUChar(NVS_KEY_LANGUAGE, lang);
        DEBUG_PRINTF("StateManager: Language saved: %s\n", lang == 1 ? "Arabic" : "English");
    }
}

uint8_t StateManager::getLastSurah() {
    return currentSurah;
}

uint16_t StateManager::getLastAyah() {
    return currentAyah;
}

uint8_t StateManager::getBrightness() {
    return brightness;
}

uint16_t StateManager::getAutoNext() {
    return autoNextSeconds;
}

uint8_t StateManager::getTheme() {
    return theme;
}

uint8_t StateManager::getLanguage() {
    return language;
}

void StateManager::saveScrollSpeed(uint8_t speed) {
    if (speed >= SCROLL_SPEED_MIN && speed <= SCROLL_SPEED_MAX) {
        scrollSpeed = speed;
        preferences.putUChar("scroll_speed", speed);
        DEBUG_PRINTF("StateManager: Scroll speed saved: %d\n", speed);
    }
}

uint8_t StateManager::getScrollSpeed() {
    return scrollSpeed;
}

void StateManager::saveScrollPosition(uint8_t surah, uint32_t position) {
    if (surah >= 1 && surah <= TOTAL_SURAHS) {
        char key[16];
        snprintf(key, sizeof(key), "scroll_%03d", surah);
        preferences.putUInt(key, position);
    }
}

uint32_t StateManager::getScrollPosition(uint8_t surah) {
    if (surah >= 1 && surah <= TOTAL_SURAHS) {
        char key[16];
        snprintf(key, sizeof(key), "scroll_%03d", surah);
        return preferences.getUInt(key, 0);
    }
    return 0;
}

void StateManager::saveQuranStyle(uint8_t style) {
    if (style >= QURAN_STYLE_MIN && style <= QURAN_STYLE_MAX) {
        quranStyle = style;
        preferences.putUChar("quran_style", style);
        DEBUG_PRINTF("StateManager: Quran style saved: %d\n", style);
    }
}

uint8_t StateManager::getQuranStyle() {
    return quranStyle;
}

void StateManager::saveScreenTimeout(uint8_t level) {
    if (level <= 5) {
        screenTimeout = level;
        preferences.putUChar("screen_timeout", level);
        DEBUG_PRINTF("StateManager: Screen timeout saved: %d\n", level);
    }
}

uint8_t StateManager::getScreenTimeout() {
    return screenTimeout;
}
