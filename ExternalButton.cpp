/*******************************************************************************
 * QiyamWatch - External Button Implementation
 * Single button on IO15 for NEXT (GPIO16 is used by SD card!)
 ******************************************************************************/

#include "ExternalButton.h"
#include "UI_Screens.h"

void ExternalButton::init() {
    // Configure NEXT button pin as input with internal pull-up
    pinMode(BUTTON_NEXT_PIN, INPUT_PULLUP);

    // DO NOT initialize GPIO16 - it's used by SD card!
    // pinMode(BUTTON_PREV_PIN, INPUT_PULLUP);  // DISABLED

    DEBUG_PRINTF("ExternalButton: Initialized - NEXT=IO%d (PREV disabled - SD conflict)\n",
                 BUTTON_NEXT_PIN);
}

void ExternalButton::update() {
    unsigned long currentTime = millis();

    // ========== NEXT Button (IO15) ==========
    int nextReading = digitalRead(BUTTON_NEXT_PIN);

    if (nextReading != _lastNextState) {
        _lastNextDebounce = currentTime;
    }

    if ((currentTime - _lastNextDebounce) > BUTTON_DEBOUNCE_MS) {
        if (nextReading != _nextState) {
            _nextState = nextReading;

            // Button pressed (LOW when pressed with pull-up)
            if (_nextState == LOW) {
                DEBUG_PRINTLN("Button: NEXT pressed (IO15)");
                _buttonHeld = true;
                UI_OnButtonHold(true);  // Start scrolling
            } else {
                // Button released
                DEBUG_PRINTLN("Button: NEXT released");
                _buttonHeld = false;
                UI_OnButtonHold(false);  // Stop scrolling
            }
        }
    }
    _lastNextState = nextReading;

    // PREV Button DISABLED - GPIO16 is used by SD card
}

bool ExternalButton::isNextPressed() {
    return digitalRead(BUTTON_NEXT_PIN) == LOW;
}

bool ExternalButton::isPrevPressed() {
    return false;  // Disabled
}
