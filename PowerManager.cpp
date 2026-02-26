/*******************************************************************************
 * QiyamWatch - Power Manager Implementation
 ******************************************************************************/

#include "PowerManager.h"
#include <WiFi.h>
#include "esp_sleep.h"
#include "esp_wifi.h"
#include "esp_bt.h"

void PowerManager::begin() {
    // Load settings from state
    currentBrightness = State.getBrightness();
    screenTimeoutLevel = State.getScreenTimeout();

    // Apply initial brightness
    setBrightness(currentBrightness);

    // Initialize activity timer
    lastActivityTime = millis();

    DEBUG_PRINTLN("PowerManager: Initialized");
    DEBUG_PRINTF("  Brightness: %d%%\n", currentBrightness);
    DEBUG_PRINTF("  Screen timeout: level %d\n", screenTimeoutLevel);
}

void PowerManager::setBrightness(uint8_t percent) {
    // Clamp to valid range
    if (percent < BRIGHTNESS_MIN) percent = BRIGHTNESS_MIN;
    if (percent > BRIGHTNESS_MAX) percent = BRIGHTNESS_MAX;

    currentBrightness = percent;

    // Convert percentage to driver value (0-100 for Set_Backlight)
    Set_Backlight(percent);

    // Save to state
    State.saveBrightness(percent);

    DEBUG_PRINTF("PowerManager: Brightness set to %d%%\n", percent);
}

void PowerManager::increaseBrightness() {
    uint8_t newBrightness = currentBrightness + BRIGHTNESS_STEP;
    if (newBrightness > BRIGHTNESS_MAX) {
        newBrightness = BRIGHTNESS_MAX;
    }
    setBrightness(newBrightness);
}

void PowerManager::decreaseBrightness() {
    int16_t newBrightness = currentBrightness - BRIGHTNESS_STEP;
    if (newBrightness < BRIGHTNESS_MIN) {
        newBrightness = BRIGHTNESS_MIN;
    }
    setBrightness((uint8_t)newBrightness);
}

uint8_t PowerManager::getBatteryPercent() {
    // BAT_Driver provides voltage, convert to percentage
    // Typical Li-Po: 4.2V = 100%, 3.0V = 0%
    float voltage = getBatteryVoltage();

    if (voltage >= 4.2) return 100;
    if (voltage <= 3.0) return 0;

    // Linear approximation
    return (uint8_t)((voltage - 3.0) / 1.2 * 100);
}

bool PowerManager::isBatteryLow() {
    return getBatteryPercent() <= LOW_BATTERY_THRESHOLD;
}

float PowerManager::getBatteryVoltage() {
    // Use the BAT_Driver function
    extern float BAT_analogVolts;
    BAT_Get_Volts();
    return BAT_analogVolts;
}

void PowerManager::onUserActivity() {
    lastActivityTime = millis();
}

void PowerManager::resetInactivityTimer() {
    lastActivityTime = millis();
}

void PowerManager::checkInactivity() {
    uint32_t timeout = getScreenTimeoutMs();
    if (timeout > 0) {
        unsigned long idleTime = millis() - lastActivityTime;
        if (idleTime >= timeout) {
            DEBUG_PRINTLN("PowerManager: Entering light sleep due to inactivity");
            enterLightSleep();
        }
    }
}

void PowerManager::setScreenTimeout(uint8_t level) {
    if (level <= 5) {
        screenTimeoutLevel = level;
    }
}

uint32_t PowerManager::getScreenTimeoutMs() {
    // 0=30s, 1=1m, 2=2m, 3=5m, 4=10m, 5=never
    switch (screenTimeoutLevel) {
        case 0: return 30000;      // 30 seconds
        case 1: return 60000;      // 1 minute
        case 2: return 120000;     // 2 minutes
        case 3: return 300000;     // 5 minutes
        case 4: return 600000;     // 10 minutes
        case 5: return 0;          // Never (disabled)
        default: return 120000;    // Default 2 minutes
    }
}

void PowerManager::enterLightSleep() {
    // Save state before sleep
    State.saveAll();

    // Configure wake up sources
    // Wake on touch interrupt
    esp_sleep_enable_ext0_wakeup(GPIO_NUM_4, 0); // CST328_INT_PIN, LOW to wake

    // Turn off backlight
    Set_Backlight(0);

    DEBUG_PRINTLN("PowerManager: Entering light sleep...");
    delay(100);

    // Enter light sleep
    esp_light_sleep_start();

    // After wake up
    DEBUG_PRINTLN("PowerManager: Woke up from sleep");

    // Restore backlight
    setBrightness(currentBrightness);

    // Reset activity timer
    lastActivityTime = millis();
}
