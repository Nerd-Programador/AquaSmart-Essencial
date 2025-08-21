
#ifndef WEATHERMANAGER_H
#define WEATHERMANAGER_H

#include <Arduino.h>
#include <ESP8266HTTPClient.h>
#include <WiFiClient.h>
#include <ArduinoJson.h>
#include "Config.h"

class WeatherManager {
public:
    WeatherManager();
    void begin(Settings* settings);
    bool updateSunriseSunset(); // A função principal que busca os dados
    //bool updateCoordinatesFromCity(); // Função para obter coordenadas

private:
    Settings* _settings; // Ponteiro para as configurações globais
};

#endif // WEATHERMANAGER_H