/*******************************************************************************
 * QiyamWatch - External Buttons Handler
 * Handles two external buttons for page navigation (Next/Previous)
 *
 * Wiring:
 *   Button NEXT: IO15 <---> Button <---> GND
 *   Button PREV: IO16 <---> Button <---> GND
 ******************************************************************************/

#ifndef EXTERNAL_BUTTON_H
#define EXTERNAL_BUTTON_H

#include <Arduino.h>
#include "Config.h"

class ExternalButton {
public:
    static ExternalButton& getInstance() {
        static ExternalButton instance;
        return instance;
    }

    void init();
    void update();  // Call in loop

    bool isNextPressed();
    bool isPrevPressed();
    bool isButtonHeld() { return _buttonHeld; }

private:
    ExternalButton() :
        _lastNextState(HIGH), _lastPrevState(HIGH),
        _nextState(HIGH), _prevState(HIGH),
        _lastNextDebounce(0), _lastPrevDebounce(0),
        _buttonHeld(false) {}

    bool _lastNextState;
    bool _lastPrevState;
    bool _nextState;
    bool _prevState;
    unsigned long _lastNextDebounce;
    unsigned long _lastPrevDebounce;
    bool _buttonHeld;
};

// Global accessor
#define ExtButton ExternalButton::getInstance()

#endif // EXTERNAL_BUTTON_H
