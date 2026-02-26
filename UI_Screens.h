/*******************************************************************************
 * QiyamWatch - UI Screens Header
 * Modern Arabic Quran reader interface
 ******************************************************************************/

#ifndef UI_SCREENS_H
#define UI_SCREENS_H

#include <Arduino.h>
#include <lvgl.h>
#include "Config.h"
#include "StateManager.h"
#include "SurahManager.h"
#include "PowerManager.h"

// Screen types
typedef enum {
    SCREEN_SPLASH,      // Splash/loading screen
    SCREEN_HOME,        // Main menu
    SCREEN_INDEX,       // Surah list/index
    SCREEN_READER,      // Ayah display
    SCREEN_SETTINGS     // Settings
} ScreenType;

// Display state for reader
typedef enum {
    DISPLAY_TITLE,      // Showing surah title
    DISPLAY_BASMALA,    // Showing basmala
    DISPLAY_AYAH        // Showing ayah
} DisplayState;

// Global UI State
extern ScreenType currentScreen;
extern lv_obj_t* screenSplash;
extern lv_obj_t* screenHome;
extern lv_obj_t* screenIndex;
extern lv_obj_t* screenReader;
extern lv_obj_t* screenSettings;

// Initialize UI system
void UI_Init();

// Screen creation
void UI_CreateSplashScreen();
void UI_CreateHomeScreen();
void UI_CreateIndexScreen();
void UI_CreateReaderScreen();
void UI_CreateSettingsScreen();

// Index page control
void UI_UpdateIndexPage();

// Screen navigation
void UI_ShowScreen(ScreenType screen);
void UI_ShowHome();
void UI_ShowIndex();
void UI_ShowReader();
void UI_ShowSettings();

// Reader functions
void UI_LoadSurah(uint8_t surahNum);
void UI_ContinueReading();
void UI_ShowNextContent();
void UI_ShowPrevContent();
void UI_UpdateReaderDisplay();

// Scroll reader functions
void UI_UpdateScrollReader();
void UI_OnButtonHold(bool pressed);

// Timer functions
void UI_StartAutoNext();
void UI_StopAutoNext();
void UI_ResetAutoNextTimer();
void UI_StartAutoScroll();
void UI_StopAutoScroll();
void UI_ToggleAutoScroll();

// Theme functions
void UI_ApplyTheme();
void UI_ToggleTheme();

// Update functions
void UI_UpdateBatteryIndicator();
void UI_RefreshCurrentScreen();

// External button handler
void UI_OnExternalButtonPress();

// Current screen getter
ScreenType UI_GetCurrentScreen();

#endif // UI_SCREENS_H
