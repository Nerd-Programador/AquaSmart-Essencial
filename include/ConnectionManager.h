#ifndef CONNECTIONMANAGER_H
#define CONNECTIONMANAGER_H

#include "Config.h"
#include "DisplayManager.h"
#include "TimeManager.h"
#include "RelayControl.h"
#include "WeatherManager.h"
#include <ESP8266WiFi.h>
#include <WiFiManager.h>
#include <ESP8266mDNS.h>
#include <ESP8266WebServer.h>
#include <WebSocketsServer.h>
#include <ArduinoJson.h>
#include <LittleFS.h>

// Método auxiliar para criar diretórios
extern void loadConfiguration();
extern void saveConfiguration();
extern void loadDefaultConfiguration();

// Forward Declaration 
class RelayControl;
class DisplayManager;
class WeatherManager;
class TimeManager;

class ConnectionManager {
public:
    ConnectionManager();

    bool begin(DisplayManager* display);    // O begin agora recebe o DisplayManager para dar feedback visual
    void beginServer();   // Inicia o servidor web
    void handle();    // O handle será chamado no loop para manter o mDNS funcionando

    // Métodos de injeção de dependência
    void setRelayControl(RelayControl* relayCtrl); // Para injetar a dependência
    void setSettings(Settings* settings); // Para injetar as configurações
    void setTimeManager(TimeManager* timeManager); 
    void setWeatherManager(WeatherManager* weatherManager); // Para injetar o WeatherManager
    
    // Métodos de comunicação
    void sendSystemMessage(const String& message); // Para enviar mensagens de status
    void sendStatus(float temp, bool heaterState, bool lumenState, const String& heaterTimerStr); // Para enviar o JSON com os dados
    
    int getWifiSignalStrength() const;

private:
    void _webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length);
    void _sendSettings(uint8_t num);
    void _handleFileUpload();

    // Método auxiliar para listar arquivos recursivamente
    DisplayManager* _displayManager; // Ponteiro para o DisplayManager para feedback visual
    RelayControl* _relayControl; // Ponteiro para o RelayControl para controle dos relés
    Settings* _settings; // Ponteiro para as configurações
    TimeManager* _timeManager; // Ponteiro para o TimeManager para gerenciar o tempo
    WeatherManager* _weatherManager = nullptr; // Ponteiro para o WeatherManager
    
    ESP8266WebServer _server;      // Objeto do Servidor Web
    WebSocketsServer _webSocket; // Objeto do Servidor WebSocket
    File _uploadFile;
    String _currentUploadPath;

};

#endif // CONNECTIONMANAGER_H