#include "WeatherManager.h"
#include <ESP8266HTTPClient.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>

WeatherManager::WeatherManager() : _settings(nullptr) {}

void WeatherManager::begin(Settings* settings) {
    _settings = settings;
}

bool WeatherManager::updateSunriseSunset() {
    if (!_settings || 
        _settings->weather.api_key.isEmpty() || 
        _settings->lighting.latitude == 0 || 
        _settings->lighting.longitude == 0) 
    {
        //Serial.println(F("[Weather] API Key ou coordenadas não configuradas."));
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    String url = "https://api.openweathermap.org/data/2.5/weather?lat=" + String(_settings->lighting.latitude, 6) +
                "&lon=" + String(_settings->lighting.longitude, 6) +
                "&appid=" + _settings->weather.api_key +
                "&units=metric";

    //Serial.print(F("[Weather] Buscando dados: "));
    //Serial.println(url);

    if (!http.begin(client, url)) {
        //Serial.println(F("[Weather] Falha ao iniciar conexão HTTP."));
        return false;
    }

    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        //Serial.printf("[Weather] ❌ HTTP Erro: %d\n", httpCode);
        http.end();
        return false;
    }

    // Alocação mínima de memória para resposta pequena
    //StaticJsonDocument<512> doc;
    //DynamicJsonDocument doc(512); // Usando DynamicJsonDocument para maior flexibilidade
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, http.getStream());

    if (error) {
        //Serial.print(F("[Weather] Erro no JSON: "));
        //Serial.println(error.c_str());
        http.end();
        return false;
    }

    //if (doc.containsKey("sys")) {
    if (!doc["sys"].isNull()) {
        // Obter valores em UTC da API
        time_t sunrise_utc = doc["sys"]["sunrise"] | 0;
        time_t sunset_utc = doc["sys"]["sunset"] | 0;

        // Converter para horário local (UTC-3)
        _settings->weather.sunrise = sunrise_utc;
        _settings->weather.sunset = sunset_utc;

        http.end();
        return true;
    }
    http.end();
    return false;
}
