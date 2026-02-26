/*******************************************************************************
 * QiyamWatch - Surah Manager Implementation
 * Manages Quran surahs, ayahs, and navigation
 ******************************************************************************/

#include "SurahManager.h"
#include "SD_Card.h"

// Ayah counts for all 114 surahs (index 0 unused for 1-based access)
const uint16_t SurahManager::AYAH_COUNTS[115] = {
    0,    // Index 0 - unused
    7,    // 1. Al-Fatiha
    286,  // 2. Al-Baqarah
    200,  // 3. Aal-Imran
    176,  // 4. An-Nisa
    120,  // 5. Al-Ma'idah
    165,  // 6. Al-An'am
    206,  // 7. Al-A'raf
    75,   // 8. Al-Anfal
    129,  // 9. At-Tawbah
    109,  // 10. Yunus
    123,  // 11. Hud
    111,  // 12. Yusuf
    43,   // 13. Ar-Ra'd
    52,   // 14. Ibrahim
    99,   // 15. Al-Hijr
    128,  // 16. An-Nahl
    111,  // 17. Al-Isra
    110,  // 18. Al-Kahf
    98,   // 19. Maryam
    135,  // 20. Ta-Ha
    112,  // 21. Al-Anbiya
    78,   // 22. Al-Hajj
    118,  // 23. Al-Mu'minun
    64,   // 24. An-Nur
    77,   // 25. Al-Furqan
    227,  // 26. Ash-Shu'ara
    93,   // 27. An-Naml
    88,   // 28. Al-Qasas
    69,   // 29. Al-Ankabut
    60,   // 30. Ar-Rum
    34,   // 31. Luqman
    30,   // 32. As-Sajdah
    73,   // 33. Al-Ahzab
    54,   // 34. Saba
    45,   // 35. Fatir
    83,   // 36. Ya-Sin
    182,  // 37. As-Saffat
    88,   // 38. Sad
    75,   // 39. Az-Zumar
    85,   // 40. Ghafir
    54,   // 41. Fussilat
    53,   // 42. Ash-Shura
    89,   // 43. Az-Zukhruf
    59,   // 44. Ad-Dukhan
    37,   // 45. Al-Jathiyah
    35,   // 46. Al-Ahqaf
    38,   // 47. Muhammad
    29,   // 48. Al-Fath
    18,   // 49. Al-Hujurat
    45,   // 50. Qaf
    60,   // 51. Adh-Dhariyat
    49,   // 52. At-Tur
    62,   // 53. An-Najm
    55,   // 54. Al-Qamar
    78,   // 55. Ar-Rahman
    96,   // 56. Al-Waqi'ah
    29,   // 57. Al-Hadid
    22,   // 58. Al-Mujadilah
    24,   // 59. Al-Hashr
    13,   // 60. Al-Mumtahanah
    14,   // 61. As-Saff
    11,   // 62. Al-Jumu'ah
    11,   // 63. Al-Munafiqun
    18,   // 64. At-Taghabun
    12,   // 65. At-Talaq
    12,   // 66. At-Tahrim
    30,   // 67. Al-Mulk
    52,   // 68. Al-Qalam
    52,   // 69. Al-Haqqah
    44,   // 70. Al-Ma'arij
    28,   // 71. Nuh
    28,   // 72. Al-Jinn
    20,   // 73. Al-Muzzammil
    56,   // 74. Al-Muddaththir
    40,   // 75. Al-Qiyamah
    31,   // 76. Al-Insan
    50,   // 77. Al-Mursalat
    40,   // 78. An-Naba
    46,   // 79. An-Nazi'at
    42,   // 80. Abasa
    29,   // 81. At-Takwir
    19,   // 82. Al-Infitar
    36,   // 83. Al-Mutaffifin
    25,   // 84. Al-Inshiqaq
    22,   // 85. Al-Buruj
    17,   // 86. At-Tariq
    19,   // 87. Al-A'la
    26,   // 88. Al-Ghashiyah
    30,   // 89. Al-Fajr
    20,   // 90. Al-Balad
    15,   // 91. Ash-Shams
    21,   // 92. Al-Layl
    11,   // 93. Ad-Duha
    8,    // 94. Ash-Sharh
    8,    // 95. At-Tin
    19,   // 96. Al-Alaq
    5,    // 97. Al-Qadr
    8,    // 98. Al-Bayyinah
    8,    // 99. Az-Zalzalah
    11,   // 100. Al-Adiyat
    11,   // 101. Al-Qari'ah
    8,    // 102. At-Takathur
    3,    // 103. Al-Asr
    9,    // 104. Al-Humazah
    5,    // 105. Al-Fil
    4,    // 106. Quraysh
    7,    // 107. Al-Ma'un
    3,    // 108. Al-Kawthar
    6,    // 109. Al-Kafirun
    3,    // 110. An-Nasr
    5,    // 111. Al-Masad
    4,    // 112. Al-Ikhlas
    5,    // 113. Al-Falaq
    6     // 114. An-Nas
};

// Surah names in English (short form for display)
const char* const SurahManager::SURAH_NAMES[115] = {
    "",              // Index 0 - unused
    "Al-Fatiha",     // 1
    "Al-Baqarah",    // 2
    "Aal-Imran",     // 3
    "An-Nisa",       // 4
    "Al-Ma'idah",    // 5
    "Al-An'am",      // 6
    "Al-A'raf",      // 7
    "Al-Anfal",      // 8
    "At-Tawbah",     // 9
    "Yunus",         // 10
    "Hud",           // 11
    "Yusuf",         // 12
    "Ar-Ra'd",       // 13
    "Ibrahim",       // 14
    "Al-Hijr",       // 15
    "An-Nahl",       // 16
    "Al-Isra",       // 17
    "Al-Kahf",       // 18
    "Maryam",        // 19
    "Ta-Ha",         // 20
    "Al-Anbiya",     // 21
    "Al-Hajj",       // 22
    "Al-Mu'minun",   // 23
    "An-Nur",        // 24
    "Al-Furqan",     // 25
    "Ash-Shu'ara",   // 26
    "An-Naml",       // 27
    "Al-Qasas",      // 28
    "Al-Ankabut",    // 29
    "Ar-Rum",        // 30
    "Luqman",        // 31
    "As-Sajdah",     // 32
    "Al-Ahzab",      // 33
    "Saba",          // 34
    "Fatir",         // 35
    "Ya-Sin",        // 36
    "As-Saffat",     // 37
    "Sad",           // 38
    "Az-Zumar",      // 39
    "Ghafir",        // 40
    "Fussilat",      // 41
    "Ash-Shura",     // 42
    "Az-Zukhruf",    // 43
    "Ad-Dukhan",     // 44
    "Al-Jathiyah",   // 45
    "Al-Ahqaf",      // 46
    "Muhammad",      // 47
    "Al-Fath",       // 48
    "Al-Hujurat",    // 49
    "Qaf",           // 50
    "Adh-Dhariyat",  // 51
    "At-Tur",        // 52
    "An-Najm",       // 53
    "Al-Qamar",      // 54
    "Ar-Rahman",     // 55
    "Al-Waqi'ah",    // 56
    "Al-Hadid",      // 57
    "Al-Mujadilah",  // 58
    "Al-Hashr",      // 59
    "Al-Mumtahanah", // 60
    "As-Saff",       // 61
    "Al-Jumu'ah",    // 62
    "Al-Munafiqun",  // 63
    "At-Taghabun",   // 64
    "At-Talaq",      // 65
    "At-Tahrim",     // 66
    "Al-Mulk",       // 67
    "Al-Qalam",      // 68
    "Al-Haqqah",     // 69
    "Al-Ma'arij",    // 70
    "Nuh",           // 71
    "Al-Jinn",       // 72
    "Al-Muzzammil",  // 73
    "Al-Muddaththir",// 74
    "Al-Qiyamah",    // 75
    "Al-Insan",      // 76
    "Al-Mursalat",   // 77
    "An-Naba",       // 78
    "An-Nazi'at",    // 79
    "Abasa",         // 80
    "At-Takwir",     // 81
    "Al-Infitar",    // 82
    "Al-Mutaffifin", // 83
    "Al-Inshiqaq",   // 84
    "Al-Buruj",      // 85
    "At-Tariq",      // 86
    "Al-A'la",       // 87
    "Al-Ghashiyah",  // 88
    "Al-Fajr",       // 89
    "Al-Balad",      // 90
    "Ash-Shams",     // 91
    "Al-Layl",       // 92
    "Ad-Duha",       // 93
    "Ash-Sharh",     // 94
    "At-Tin",        // 95
    "Al-Alaq",       // 96
    "Al-Qadr",       // 97
    "Al-Bayyinah",   // 98
    "Az-Zalzalah",   // 99
    "Al-Adiyat",     // 100
    "Al-Qari'ah",    // 101
    "At-Takathur",   // 102
    "Al-Asr",        // 103
    "Al-Humazah",    // 104
    "Al-Fil",        // 105
    "Quraysh",       // 106
    "Al-Ma'un",      // 107
    "Al-Kawthar",    // 108
    "Al-Kafirun",    // 109
    "An-Nasr",       // 110
    "Al-Masad",      // 111
    "Al-Ikhlas",     // 112
    "Al-Falaq",      // 113
    "An-Nas"         // 114
};

// Arabic Surah names
const char* const SurahManager::SURAH_NAMES_AR[115] = {
    "",              // Index 0 - unused
    "الفاتحة",       // 1
    "البقرة",        // 2
    "آل عمران",      // 3
    "النساء",        // 4
    "المائدة",       // 5
    "الأنعام",       // 6
    "الأعراف",       // 7
    "الأنفال",       // 8
    "التوبة",        // 9
    "يونس",          // 10
    "هود",           // 11
    "يوسف",          // 12
    "الرعد",         // 13
    "إبراهيم",       // 14
    "الحجر",         // 15
    "النحل",         // 16
    "الإسراء",       // 17
    "الكهف",         // 18
    "مريم",          // 19
    "طه",            // 20
    "الأنبياء",      // 21
    "الحج",          // 22
    "المؤمنون",      // 23
    "النور",         // 24
    "الفرقان",       // 25
    "الشعراء",       // 26
    "النمل",         // 27
    "القصص",         // 28
    "العنكبوت",      // 29
    "الروم",         // 30
    "لقمان",         // 31
    "السجدة",        // 32
    "الأحزاب",       // 33
    "سبأ",           // 34
    "فاطر",          // 35
    "يس",            // 36
    "الصافات",       // 37
    "ص",             // 38
    "الزمر",         // 39
    "غافر",          // 40
    "فصلت",          // 41
    "الشورى",        // 42
    "الزخرف",        // 43
    "الدخان",        // 44
    "الجاثية",       // 45
    "الأحقاف",       // 46
    "محمد",          // 47
    "الفتح",         // 48
    "الحجرات",       // 49
    "ق",             // 50
    "الذاريات",      // 51
    "الطور",         // 52
    "النجم",         // 53
    "القمر",         // 54
    "الرحمن",        // 55
    "الواقعة",       // 56
    "الحديد",        // 57
    "المجادلة",      // 58
    "الحشر",         // 59
    "الممتحنة",      // 60
    "الصف",          // 61
    "الجمعة",        // 62
    "المنافقون",     // 63
    "التغابن",       // 64
    "الطلاق",        // 65
    "التحريم",       // 66
    "الملك",         // 67
    "القلم",         // 68
    "الحاقة",        // 69
    "المعارج",       // 70
    "نوح",           // 71
    "الجن",          // 72
    "المزمل",        // 73
    "المدثر",        // 74
    "القيامة",       // 75
    "الإنسان",       // 76
    "المرسلات",      // 77
    "النبأ",         // 78
    "النازعات",      // 79
    "عبس",           // 80
    "التكوير",       // 81
    "الانفطار",      // 82
    "المطففين",      // 83
    "الانشقاق",      // 84
    "البروج",        // 85
    "الطارق",        // 86
    "الأعلى",        // 87
    "الغاشية",       // 88
    "الفجر",         // 89
    "البلد",         // 90
    "الشمس",         // 91
    "الليل",         // 92
    "الضحى",         // 93
    "الشرح",         // 94
    "التين",         // 95
    "العلق",         // 96
    "القدر",         // 97
    "البينة",        // 98
    "الزلزلة",       // 99
    "العاديات",      // 100
    "القارعة",       // 101
    "التكاثر",       // 102
    "العصر",         // 103
    "الهمزة",        // 104
    "الفيل",         // 105
    "قريش",          // 106
    "الماعون",       // 107
    "الكوثر",        // 108
    "الكافرون",      // 109
    "النصر",         // 110
    "المسد",         // 111
    "الإخلاص",       // 112
    "الفلق",         // 113
    "الناس"          // 114
};

const char* SurahManager::getSurahName(uint8_t surahNum) const {
    if (surahNum < 1 || surahNum > TOTAL_SURAHS) {
        return "";
    }
    return SURAH_NAMES[surahNum];
}

const char* SurahManager::getSurahNameArabic(uint8_t surahNum) const {
    if (surahNum < 1 || surahNum > TOTAL_SURAHS) {
        return "";
    }
    return SURAH_NAMES_AR[surahNum];
}

bool SurahManager::init() {
    _initialized = true;
    _position = {1, 1, 0};
    DEBUG_PRINTLN("SurahManager: Initialized");
    return true;
}

bool SurahManager::loadIndex(const char* indexPath) {
    // Index is used for image paths, ayah counts are hardcoded above
    DEBUG_PRINTF("SurahManager: Index path set to %s\n", indexPath);
    return true;
}

bool SurahManager::goToSurah(uint8_t surahNum) {
    if (surahNum < 1 || surahNum > TOTAL_SURAHS) {
        DEBUG_PRINTF("SurahManager: Invalid surah number %d\n", surahNum);
        return false;
    }

    _position.surah = surahNum;
    _position.ayah = 1;
    _position.part = 0;

    DEBUG_PRINTF("SurahManager: Moved to Surah %d, Ayah 1\n", surahNum);
    return true;
}

bool SurahManager::goToAyah(uint8_t surahNum, uint16_t ayahNum) {
    if (surahNum < 1 || surahNum > TOTAL_SURAHS) {
        return false;
    }

    uint16_t totalAyahs = getTotalAyahs(surahNum);
    if (ayahNum < 1 || ayahNum > totalAyahs) {
        return false;
    }

    _position.surah = surahNum;
    _position.ayah = ayahNum;
    _position.part = 0;

    DEBUG_PRINTF("SurahManager: Moved to Surah %d, Ayah %d\n", surahNum, ayahNum);
    return true;
}

bool SurahManager::nextAyah() {
    uint16_t totalAyahs = getTotalAyahs(_position.surah);

    if (_position.ayah < totalAyahs) {
        // Move to next ayah in current surah
        _position.ayah++;
        _position.part = 0;
        DEBUG_PRINTF("SurahManager: Next ayah -> %d:%d\n", _position.surah, _position.ayah);
        return true;
    } else if (_position.surah < TOTAL_SURAHS) {
        // Move to first ayah of next surah
        _position.surah++;
        _position.ayah = 1;
        _position.part = 0;
        DEBUG_PRINTF("SurahManager: Next surah -> %d:1\n", _position.surah);
        return true;
    }

    // Already at last ayah of last surah
    DEBUG_PRINTLN("SurahManager: Already at end of Quran");
    return false;
}

bool SurahManager::prevAyah() {
    if (_position.ayah > 1) {
        // Move to previous ayah in current surah
        _position.ayah--;
        _position.part = 0;
        DEBUG_PRINTF("SurahManager: Prev ayah -> %d:%d\n", _position.surah, _position.ayah);
        return true;
    } else if (_position.surah > 1) {
        // Move to last ayah of previous surah
        _position.surah--;
        _position.ayah = getTotalAyahs(_position.surah);
        _position.part = 0;
        DEBUG_PRINTF("SurahManager: Prev surah -> %d:%d\n", _position.surah, _position.ayah);
        return true;
    }

    // Already at first ayah of first surah
    DEBUG_PRINTLN("SurahManager: Already at beginning of Quran");
    return false;
}

bool SurahManager::nextSurah() {
    if (_position.surah < TOTAL_SURAHS) {
        _position.surah++;
        _position.ayah = 1;
        _position.part = 0;
        DEBUG_PRINTF("SurahManager: Next surah -> %d\n", _position.surah);
        return true;
    }
    return false;
}

bool SurahManager::prevSurah() {
    if (_position.surah > 1) {
        _position.surah--;
        _position.ayah = 1;
        _position.part = 0;
        DEBUG_PRINTF("SurahManager: Prev surah -> %d\n", _position.surah);
        return true;
    }
    return false;
}

uint16_t SurahManager::getTotalAyahs(uint8_t surahNum) const {
    if (surahNum < 1 || surahNum > TOTAL_SURAHS) {
        return 0;
    }
    return AYAH_COUNTS[surahNum];
}

bool SurahManager::hasSurahBasmala(uint8_t surahNum) const {
    // Al-Fatiha: Basmala is first ayah (not separate)
    // At-Tawba (9): No basmala at all
    // All others: Have basmala
    if (surahNum == SURAH_FATIHA || surahNum == SURAH_TAWBA) {
        return false;
    }
    return true;
}

const char* SurahManager::getThemePath() const {
    return (_currentTheme == THEME_DARK) ? PATH_DARK_THEME : PATH_LIGHT_THEME;
}

String SurahManager::getTitleImagePath(uint8_t surahNum) const {
    char path[64];
    // S: prefix for LVGL file system driver
    snprintf(path, sizeof(path), "S:%s/%s/%03d.%s",
             getThemePath(), PATH_TITLES, surahNum, QURAN_IMAGE_FORMAT);
    return String(path);
}

String SurahManager::getBasmalaImagePath(uint8_t surahNum) const {
    if (!hasSurahBasmala(surahNum)) {
        return "";
    }
    char path[64];
    // S: prefix for LVGL file system driver
    snprintf(path, sizeof(path), "S:%s/%s/%03d.%s",
             getThemePath(), PATH_BASMALA, surahNum, QURAN_IMAGE_FORMAT);
    return String(path);
}

String SurahManager::getAyahImagePath(uint8_t surahNum, uint16_t ayahNum, uint8_t part) const {
    char path[64];
    // S: prefix for LVGL file system driver
    snprintf(path, sizeof(path), "S:%s/%03d/%03d_%03d.%s",
             getThemePath(), surahNum, ayahNum, part, QURAN_IMAGE_FORMAT);
    return String(path);
}

String SurahManager::getCurrentAyahImagePath() const {
    return getAyahImagePath(_position.surah, _position.ayah, _position.part);
}

bool SurahManager::isFirstAyah() const {
    return (_position.surah == 1 && _position.ayah == 1);
}

bool SurahManager::isLastAyah() const {
    return (_position.surah == TOTAL_SURAHS &&
            _position.ayah == getTotalAyahs(TOTAL_SURAHS));
}

bool SurahManager::isFirstSurah() const {
    return (_position.surah == 1);
}

bool SurahManager::isLastSurah() const {
    return (_position.surah == TOTAL_SURAHS);
}
