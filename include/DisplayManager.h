#ifndef DISPLAYMANAGER_H
#define DISPLAYMANAGER_H

#include <Arduino.h>
#include <U8g2lib.h>
#include <Wire.h> // Incluindo a biblioteca Wire explicitamente
#include "TimeManager.h"

// Forward Declaration
class ConnectionManager;

// Definição da classe DisplayManager
class DisplayManager {
public:
    DisplayManager();
    void begin(ConnectionManager* conn);

    // Nova função principal de atualização, chamada no loop
    void update(float temperature, bool heaterOn, bool lumenOn, bool wifiConnected, const String& countdownStr);
    
    // Nova função para exibir mensagens temporárias na barra superior
    void showTemporaryMessage(const String& message, int duration_ms = 5000);

    void lockMainScreen(bool lock) { _lockMainScreen = lock; }

    // As telas de estado completo (que apagam tudo) continuam as mesmas
    void drawConnectingScreen();
    void drawFailedConnectionScreen();
    void drawConnectedScreen(String ipAddress);
    void drawFactoryResetScreen();
    void drawRebootScreen();
    void drawResetConfirmationScreen();
    void drawOtaUpdateScreen(int percentage);
    void drawOtaErrorScreen(const String& errorMsg);
    void drawConfigPortalScreen();

private:
    // Função privada para desenhar apenas a área principal da tela
    void _drawMainScreen(float temperature, bool heaterOn, bool lumenOn);

    U8G2_SSD1306_128X64_NONAME_F_HW_I2C _display;

    // Variáveis para controlar a mensagem temporária
    String _messageText;
    unsigned long _messageEndTime = 0;

    ConnectionManager* _connManager = nullptr; // Ponteiro para a ConnectionManager

    bool _lockMainScreen = false; // trava a atualização
};

#endif // DISPLAYMANAGER_H