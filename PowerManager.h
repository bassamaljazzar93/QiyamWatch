/*******************************************************************************
 * QiyamWatch - Power Manager
 * Handles brightness control and power management
 ******************************************************************************/

#ifndef POWER_MANAGER_H
#define POWER_MANAGER_H

#include <Arduino.h>
#include "Config.h"
#include "StateManager.h"
#include "Display_ST7789.h"
#include "BAT_Driver.h"

class PowerManager {
public:
    // Singleton instance
    static PowerManager& getInstance() {
        static PowerManager instance;
        return instance;
    }

    // Initialize power manager
    void begin();

    // Brightness control
    void setBrightness(uint8_t percent);
    void increaseBrightness();
    void decreaseBrightness();
    uint8_t getBrightness() { return currentBrightness; }

    // Theme (uses StateManager)

    // Battery
    uint8_t getBatteryPercent();
    bool isBatteryLow();
    float getBatteryVoltage();

    // Power saving
    void enterLightSleep();
    void resetInactivityTimer();
    void checkInactivity();

    // Screen timeout
    void setScreenTimeout(uint8_t level);
    uint32_t getScreenTimeoutMs();

    // Activity tracking
    void onUserActivity();
    unsigned long getIdleTime() { return millis() - lastActivityTime; }

private:
    PowerManager() : currentBrightness(BRIGHTNESS_DEFAULT),
                     lastActivityTime(0) {}
    PowerManager(const PowerManager&) = delete;
    PowerManager& operator=(const PowerManager&) = delete;

    uint8_t currentBrightness;
    unsigned long lastActivityTime;
    uint8_t screenTimeoutLevel = 2;  // 0=30s, 1=1m, 2=2m, 3=5m, 4=10m, 5=never
};

// Global accessor
#define Power PowerManager::getInstance()

#endif // POWER_MANAGER_H
