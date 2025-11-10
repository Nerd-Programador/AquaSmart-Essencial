#include "ButtonManager.h"
#include "Config.h"
#include <LittleFS.h>
#include <ESP8266WiFi.h>
#include <WiFiManager.h>

ButtonManager::ButtonManager(RelayControl* relayCtrl, DisplayManager* displayMgr)
    : _relayControl(relayCtrl), _displayManager(displayMgr) {}

void ButtonManager::begin() {
    pinMode(BTN_RESET, INPUT_PULLUP);
    pinMode(BTN_LUMEN, INPUT_PULLUP);
    pinMode(BTN_HEATER, INPUT_PULLUP);
    
    // Leitura inicial
    _lastResetState = digitalRead(BTN_RESET);
    _lastLumenState = digitalRead(BTN_LUMEN);
    _lastHeaterState = digitalRead(BTN_HEATER);
}

void ButtonManager::handle() {
    unsigned long currentMillis = millis();
/*
    static unsigned long lastPrint = 0;
    unsigned long start = micros();
*/    
    // Leitura direta dos pinos (sem debounce complexo)
    bool resetReading = digitalRead(BTN_RESET);
    bool lumenReading = digitalRead(BTN_LUMEN);
    bool heaterReading = digitalRead(BTN_HEATER);

    // Se aguardando confirmação de reset
    if (_awaitingResetConfirmation) {
        _handleResetConfirmation(lumenReading, heaterReading);
        return;
    }

    // --- DETECÇÃO SIMPLIFICADA DE RESET ---
    // Pressionou botão reset?
    if (resetReading == LOW) {
        if (_pressStartTime == 0) {
            _pressStartTime = currentMillis;
        }
        else if (!_resetModeActive && (currentMillis - _pressStartTime) >= RESET_HOLD_TIME) {
            //Serial.println("[Reset] Modo de reset ativado.");
            _displayManager->lockMainScreen(true);
            _displayManager->drawResetConfirmationScreen();
            _awaitingResetConfirmation = true;
            _resetModeActive = true;
            _resetConfirmationStartTime = currentMillis;
        }
    } 
    // Soltou botão reset?
    else if (_pressStartTime > 0) {
        // Toque rápido detectado
        if (!_resetModeActive) {
            //Serial.println("[Reset] Toque rápido detectado, reiniciando...");
            _displayManager->drawRebootScreen();
            delay(1000);
            ESP.restart();
        }
        _pressStartTime = 0;
    }

    // --- DETECÇÃO IMEDIATA DE BOTÕES LUMEN/HEATER ---
    // Lumen: borda de descida (HIGH -> LOW)
    if (lumenReading == LOW && _lastLumenState == HIGH) {
        //Serial.println("[Botão] Lumen pressionado");
        _relayControl->controlLumen(!_relayControl->isLumenOn(), TriggerSource::USER);
    }
    
    // Heater: borda de descida (HIGH -> LOW)
    if (heaterReading == LOW && _lastHeaterState == HIGH) {
        //Serial.println("[Botão] Heater pressionado");
        _relayControl->controlHeater(!_relayControl->isHeaterOn(), TriggerSource::USER);
    }

    // Atualiza estados anteriores
    _lastResetState = resetReading;
    _lastLumenState = lumenReading;
    _lastHeaterState = heaterReading;

    /*
    // Imprime o tempo processamento
    unsigned long duration = micros() - start;
    if (millis() - lastPrint > 1000) {
        lastPrint = millis();
        //Serial.printf("Tempo processamento: %u us\n", duration);
        Serial.printf("Tempo processamento: %lu us\n", duration);
    }
    */
}

void ButtonManager::_handleResetConfirmation(bool lumenReading, bool heaterReading) {
    // Botão SIM (Luz): borda de descida
    if (lumenReading == LOW && _lastLumenState == HIGH) {
        //Serial.println("!!! RESET DE FÁBRICA CONFIRMADO !!!");
        _displayManager->drawFactoryResetScreen();

        if (LittleFS.exists("/json/config.json")) {
            LittleFS.remove("/json/config.json");
        }
        WiFiManager wm;
        wm.resetSettings();

        delay(3000);
        ESP.restart();
    }

    // Botão NÃO (Heater): borda de descida
    if (heaterReading == LOW && _lastHeaterState == HIGH) {
        //Serial.println("Reset de fábrica cancelado pelo usuário.");
        _awaitingResetConfirmation = false;
        _resetModeActive = false;
        _displayManager->lockMainScreen(false);
    }

    // Timeout
    if (millis() - _resetConfirmationStartTime > CONFIRM_TIMEOUT) {
        //Serial.println("Timeout da confirmação de reset. Reiniciando...");
        ESP.restart();
    }

    // Atualiza estados para detecção de borda
    _lastLumenState = lumenReading;
    _lastHeaterState = heaterReading;
}


/*
#include "ButtonManager.h"
#include "Config.h"
#include <LittleFS.h>
#include <ESP8266WiFi.h>
#include <WiFiManager.h>

#define RESET_HOLD_TIME 3000   // 3 segundos para ativar modo reset
#define CONFIRM_TIMEOUT 15000  // 15 segundos para confirmar

ButtonManager::ButtonManager(RelayControl* relayCtrl, DisplayManager* displayMgr)
    : _relayControl(relayCtrl), _displayManager(displayMgr) {}

void ButtonManager::begin() {
    // Configura botões
    _btnReset.attach(BTN_RESET, INPUT_PULLUP);
    _btnReset.interval(25); // debounce de 25ms

    _btnLumen.attach(BTN_LUMEN, INPUT_PULLUP);
    _btnLumen.interval(25);

    _btnHeater.attach(BTN_HEATER, INPUT_PULLUP);
    _btnHeater.interval(25);

    _awaitingResetConfirmation = false;
    _resetModeActive = false;
    _pressStartTime = 0;
}

void ButtonManager::handle() {
    // Atualiza estado de todos os botões
    _btnReset.update();
    _btnLumen.update();
    _btnHeater.update();

    // Se aguardando confirmação de reset
    if (_awaitingResetConfirmation) {
        _handleResetConfirmation();
        return;
    }

    // Detecta botão reset pressionado
    if (_btnReset.read() == LOW) {
        if (_pressStartTime == 0) {
            _pressStartTime = millis(); // início da contagem
        }
        else {
            unsigned long heldTime = millis() - _pressStartTime;

            if (!_resetModeActive && heldTime >= RESET_HOLD_TIME) {
                Serial.println("[Reset] Modo de reset ativado.");
                _displayManager->lockMainScreen(true); // trava temperatura
                _displayManager->drawResetConfirmationScreen();
                _awaitingResetConfirmation = true;
                _resetModeActive = true;
                _resetConfirmationStartTime = millis();
            }
        }
    } else {
        if (_pressStartTime > 0 && !_resetModeActive) {
            // Foi um toque rápido → reinicia
            Serial.println("[Reset] Toque rápido detectado, reiniciando...");
            _displayManager->drawRebootScreen();
            delay(1000);
            ESP.restart();
        }
        _pressStartTime = 0;
    }

    handleLumenButton();
    handleHeaterButton();
}

void ButtonManager::handleLumenButton() {
    if (_resetModeActive) return; // Ignora se estiver no modo reset
    if (_btnLumen.fell()) {
        Serial.println("[Botão] Lumen pressionado.");
        _relayControl->controlLumen(!_relayControl->isLumenOn(), TriggerSource::USER);
    }
}

void ButtonManager::handleHeaterButton() {
    if (_resetModeActive) return;
    if (_btnHeater.fell()) {
        Serial.println("[Botão] Heater pressionado.");
        _relayControl->controlHeater(!_relayControl->isHeaterOn(), TriggerSource::USER);
    }
}

void ButtonManager::_handleResetConfirmation() {
    // Botão SIM (Luz)
    if (_btnLumen.fell()) {
        Serial.println("!!! RESET DE FÁBRICA CONFIRMADO !!!");
        _displayManager->drawFactoryResetScreen();

        if (LittleFS.exists("/json/config.json")) {
            LittleFS.remove("/json/config.json");
        }
        WiFiManager wm;
        wm.resetSettings();

        delay(3000);
        ESP.restart();
    }

    // Botão NÃO (Heater)
    if (_btnHeater.fell()) {
        Serial.println("Reset de fábrica cancelado pelo usuário.");
        _awaitingResetConfirmation = false;
        _resetModeActive = false;
        _displayManager->lockMainScreen(false); // libera temperatura
    }

    // Timeout
    if (millis() - _resetConfirmationStartTime > CONFIRM_TIMEOUT) {
        Serial.println("Timeout da confirmação de reset. Reiniciando...");
        ESP.restart();
    }
}


Logica original
ButtonManager::ButtonManager(RelayControl* relayControl, DisplayManager* displayManager)
    : _relayControl(relayControl), _displayManager(displayManager) {}

void ButtonManager::update() {
    // Se está aguardando confirmação de reset
    if (_awaitingResetConfirmation) {
        if (millis() - _resetConfirmationStart >= _resetConfirmationTimeout) {
            Serial.println("[Reset] Tempo esgotado. Reiniciando...");
            _displayManager->drawRebootScreen();
            delay(1000);
            ESP.restart();
        }

        // Confirma reset
        if (digitalRead(BTN_LUMEN) == LOW) {
            Serial.println("[Reset] Confirmado via botão Lumen.");
            _displayManager->drawFactoryResetScreen();
            delay(1000);
            // Aqui você pode chamar sua função de limpeza antes do restart
            ESP.restart();
        }

        // Cancela reset
        if (digitalRead(BTN_HEATER) == LOW) {
            Serial.println("[Reset] Cancelado via botão Heater.");
            _displayManager->drawRebootScreen();
            delay(1000);
            ESP.restart();
        }
        return; // Ignora o resto enquanto aguarda confirmação
    }

    handleLumenButton();
    handleHeaterButton();
    handleResetButton();
}

void ButtonManager::handleLumenButton() {
    bool reading = digitalRead(BTN_LUMEN);
    if (reading != _lastLumenState) {
        _lastDebounceTimeLumen = millis();
    }
    if ((millis() - _lastDebounceTimeLumen) > _debounceDelay) {
        if (_lastLumenState == HIGH && reading == LOW) {
            Serial.println("[Botão] Lumen pressionado.");
            _relayControl->controlLumen(!_relayControl->isLumenOn(), TriggerSource::USER);
        }
    }
    _lastLumenState = reading;
}

void ButtonManager::handleHeaterButton() {
    bool reading = digitalRead(BTN_HEATER);
    if (reading != _lastHeaterState) {
        _lastDebounceTimeHeater = millis();
    }
    if ((millis() - _lastDebounceTimeHeater) > _debounceDelay) {
        if (_lastHeaterState == HIGH && reading == LOW) {
            Serial.println("[Botão] Heater pressionado.");
            _relayControl->controlHeater(!_relayControl->isHeaterOn(), TriggerSource::USER);
        }
    }
    _lastHeaterState = reading;
}

void ButtonManager::handleResetButton() {
    bool reading = digitalRead(BTN_RESET);
    if (reading != _lastResetState) {
        _lastDebounceTimeReset = millis();
    }
    if ((millis() - _lastDebounceTimeReset) > _debounceDelay) {
        // Segurou o botão para entrar no modo de confirmação
        if (_lastResetState == HIGH && reading == LOW) {
            Serial.println("[Botão] Reset pressionado. Aguardando confirmação...");
            _displayManager->drawResetConfirmationScreen();
            _awaitingResetConfirmation = true;
            _resetConfirmationStart = millis();
        }
    }
    _lastResetState = reading;
}

*/