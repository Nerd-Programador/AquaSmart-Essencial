#ifndef BUTTONMANAGER_H
#define BUTTONMANAGER_H

#include <Arduino.h>
#include "RelayControl.h"
#include "DisplayManager.h"

class RelayControl;
class DisplayManager;

class ButtonManager {
public:
    ButtonManager(RelayControl* relayCtrl, DisplayManager* displayMgr);
    void begin();
    void handle();

    bool isResetModeActive() const { return _resetModeActive; }

private:
    RelayControl* _relayControl;
    DisplayManager* _displayManager;

    // Estados anteriores dos botões
    bool _lastResetState = HIGH;
    bool _lastLumenState = HIGH;
    bool _lastHeaterState = HIGH;

    // Controle de reset
    bool _awaitingResetConfirmation = false;
    bool _resetModeActive = false;
    unsigned long _pressStartTime = 0;
    unsigned long _resetConfirmationStartTime = 0;

    // Constantes
    static constexpr unsigned long RESET_HOLD_TIME = 10000;
    static constexpr unsigned long CONFIRM_TIMEOUT = 30000;
    static constexpr unsigned long DEBOUNCE_TIME = 5;

    void _handleResetConfirmation(bool lumenReading, bool heaterReading);
};

#endif // BUTTONMANAGER_H


/*
#ifndef BUTTONMANAGER_H
#define BUTTONMANAGER_H

#include <Arduino.h>
#include <Bounce2.h>
#include "Config.h"
#include "RelayControl.h"
#include "DisplayManager.h"

// Declarações antecipadas para evitar inclusões circulares
class RelayControl;
class DisplayManager;

class ButtonManager {
public:
    //ButtonManager(RelayControl* relayControl, DisplayManager* displayManager);
    ButtonManager(RelayControl* relayCtrl, DisplayManager* displayMgr);
    void begin();
    void update();
    void handle();  // chamada no loop

    bool isResetModeActive() const { return _resetModeActive; }

private:
    RelayControl* _relayControl;
    DisplayManager* _displayManager;

    // Estados dos botões
    bool _lastLumenState = HIGH;
    bool _lastHeaterState = HIGH;
    bool _lastResetState = HIGH;

    // Controle de tempo
    unsigned long _lastDebounceTimeLumen = 0;
    unsigned long _lastDebounceTimeHeater = 0;
    unsigned long _lastDebounceTimeReset = 0;
    const unsigned long _debounceDelay = 50;

    // Confirmação de reset
    bool _awaitingResetConfirmation = false;
    unsigned long _resetConfirmationStart = 0;
    const unsigned long _resetConfirmationTimeout = 15000; // 15s

    void handleLumenButton();
    void handleHeaterButton();
    //void handleResetButton();

    // Objetos de debounce para cada botão
    Bounce _btnReset;
    Bounce _btnLumen;
    Bounce _btnHeater;

    // Estado do modo reset
    //bool _awaitingResetConfirmation;
    bool _resetModeActive;

    unsigned long _pressStartTime;               // quando o botão reset começou a ser pressionado
    unsigned long _resetConfirmationStartTime;   // início do tempo de confirmação
    const unsigned long _resetTimeout = 15000;   // 15s para confirmar

    void _handleResetConfirmation();
};

#endif // BUTTONMANAGER_H
*/