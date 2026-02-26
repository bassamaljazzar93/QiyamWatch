/*******************************************************************************
 * QiyamWatch - Surah Manager Header
 * Manages Quran surahs, ayahs, and navigation
 ******************************************************************************/

#ifndef SURAH_MANAGER_H
#define SURAH_MANAGER_H

#include <Arduino.h>
#include "Config.h"

// Surah information structure
struct SurahInfo {
    uint8_t number;         // Surah number (1-114)
    uint16_t totalAyahs;    // Total ayahs in this surah
    bool hasBasmala;        // Whether surah has basmala
};

// Reading position structure
struct ReadingPosition {
    uint8_t surah;          // Current surah (1-114)
    uint16_t ayah;          // Current ayah (1-n)
    uint8_t part;           // Part of ayah if split (0 = single part)
};

// Surah Manager class (Singleton)
class SurahManager {
public:
    static SurahManager& getInstance() {
        static SurahManager instance;
        return instance;
    }

    // Initialization
    bool init();
    bool loadIndex(const char* indexPath);

    // Navigation
    bool goToSurah(uint8_t surahNum);
    bool goToAyah(uint8_t surahNum, uint16_t ayahNum);
    bool nextAyah();
    bool prevAyah();
    bool nextSurah();
    bool prevSurah();

    // Getters
    uint8_t getCurrentSurah() const { return _position.surah; }
    uint16_t getCurrentAyah() const { return _position.ayah; }
    uint8_t getCurrentPart() const { return _position.part; }
    ReadingPosition getPosition() const { return _position; }

    // Get Surah name (English or Arabic)
    const char* getSurahName(uint8_t surahNum) const;
    const char* getSurahNameArabic(uint8_t surahNum) const;

    uint16_t getTotalAyahs(uint8_t surahNum) const;
    bool hasSurahBasmala(uint8_t surahNum) const;

    // Image path builders
    String getTitleImagePath(uint8_t surahNum) const;
    String getBasmalaImagePath(uint8_t surahNum) const;
    String getAyahImagePath(uint8_t surahNum, uint16_t ayahNum, uint8_t part = 0) const;
    String getCurrentAyahImagePath() const;

    // Check if position is valid
    bool isFirstAyah() const;
    bool isLastAyah() const;
    bool isFirstSurah() const;
    bool isLastSurah() const;

    // Theme path
    void setTheme(uint8_t theme) { _currentTheme = theme; }
    uint8_t getTheme() const { return _currentTheme; }
    const char* getThemePath() const;

private:
    SurahManager() : _initialized(false), _currentTheme(THEME_DARK) {
        _position = {1, 1, 0};
    }
    ~SurahManager() = default;
    SurahManager(const SurahManager&) = delete;
    SurahManager& operator=(const SurahManager&) = delete;

    bool _initialized;
    uint8_t _currentTheme;
    ReadingPosition _position;

    // Ayah counts for each surah (1-indexed, index 0 unused)
    static const uint16_t AYAH_COUNTS[115];

    // Surah names (English)
    static const char* const SURAH_NAMES[115];

    // Surah names (Arabic)
    static const char* const SURAH_NAMES_AR[115];
};

// Global instance macro
#define Surahs SurahManager::getInstance()

#endif // SURAH_MANAGER_H
