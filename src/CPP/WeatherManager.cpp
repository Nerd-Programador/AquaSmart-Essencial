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
        Serial.println(F("[Weather] API Key ou coordenadas não configuradas."));
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    String url = "https://api.openweathermap.org/data/2.5/weather?lat=" + String(_settings->lighting.latitude, 6) +
                "&lon=" + String(_settings->lighting.longitude, 6) +
                "&appid=" + _settings->weather.api_key +
                "&units=metric";

    Serial.print(F("[Weather] Buscando dados: "));
    Serial.println(url);

    if (!http.begin(client, url)) {
        Serial.println(F("[Weather] Falha ao iniciar conexão HTTP."));
        return false;
    }

    int httpCode = http.GET();
    if (httpCode != HTTP_CODE_OK) {
        Serial.printf("[Weather] ❌ HTTP Erro: %d\n", httpCode);
        http.end();
        return false;
    }

    // Alocação mínima de memória para resposta pequena
    //StaticJsonDocument<512> doc;
    //DynamicJsonDocument doc(512); // Usando DynamicJsonDocument para maior flexibilidade
    JsonDocument doc;
    DeserializationError error = deserializeJson(doc, http.getStream());

    if (error) {
        Serial.print(F("[Weather] Erro no JSON: "));
        Serial.println(error.c_str());
        http.end();
        return false;
    }

    //if (doc.containsKey("sys")) {
    if (!doc["sys"].isNull()) {
        // Obter valores em UTC da API
        time_t sunrise_utc = doc["sys"]["sunrise"] | 0;
        time_t sunset_utc = doc["sys"]["sunset"] | 0;
        
        // Converter para horário local (UTC-3)
        _settings->weather.sunrise = sunrise_utc - (3 * 3600);
        _settings->weather.sunset = sunset_utc - (3 * 3600);

        Serial.printf("[Weather] ✅ Sunrise (local): %lu | Sunset (local): %lu\n", 
                    _settings->weather.sunrise, _settings->weather.sunset);
        http.end();
        return true;
    }

    Serial.println(F("[Weather] ❌ Campo 'sys' não encontrado no JSON."));
    http.end();
    return false;
}


/*
bool WeatherManager::updateCoordinatesFromCity() {
    if (!_settings || _settings->weather.api_key.isEmpty() || _settings->lighting.city.isEmpty()) {
        Serial.println(F("[Geo] API Key ou cidade não configurada."));
        return false;
    }

    WiFiClientSecure client;
    client.setInsecure();
    HTTPClient http;

    String location = _settings->lighting.city + "," + _settings->lighting.state + ",BR";
    String url = "https://api.openweathermap.org/geo/1.0/direct?q=" + location +
                "&limit=1&appid=" + _settings->weather.api_key;

    Serial.print(F("[Geo] Buscando coordenadas: "));
    Serial.println(url);

    if (http.begin(client, url)) {
        int httpCode = http.GET();

        if (httpCode == HTTP_CODE_OK) {
            //JsonDocument doc;
            DynamicJsonDocument doc(768);
            DeserializationError error = deserializeJson(doc, http.getStream());

            if (!error && doc.is<JsonArray>() && doc.size() > 0) {
                JsonObject locationData = doc[0];
                float lat = locationData["lat"] | 0.0;
                float lon = locationData["lon"] | 0.0;

                if (lat != 0.0 && lon != 0.0) {
                    _settings->lighting.latitude = lat;
                    _settings->lighting.longitude = lon;
                    saveConfiguration();
                    Serial.printf("[Geo] ✅ Lat: %.4f | Lon: %.4f\n", lat, lon);
                    http.end();
                    return true;
                }
            } else {
                Serial.println(F("[Geo] Erro no parsing ou resposta vazia."));
            }
        } else {
            Serial.printf("[Geo] ❌ HTTP Erro: %d\n", httpCode);
        }
        http.end();
    }
    return false;
}
*/