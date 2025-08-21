#ifndef CONFIG_H
#define CONFIG_H

#include <Arduino.h>
#include <ArduinoJson.h>
#include "Credentials.h"

void loadConfiguration();
void saveConfiguration();
void loadDefaultConfiguration();

// =================================================================
// 1. ESTRUTURA DE DADOS PARA AS CONFIGURAÇÕES
// =================================================================

struct TemperatureSettings {
    float min = 22.0;
    float ideal = 24.0;
    float max = 26.0;
};

struct HeaterSettings {
    String mode = "auto";

    int on_hour = 8;
    int on_minute = 0;
    int off_hour = 18;
    int off_minute = 0;
    
};

struct LightingSettings {
    String mode = "sunrise"; // Mudei o padrão para "sunrise" para corresponder à UI
    int on_hour = 07;
    int on_minute = 0;
    int off_hour = 20;
    int off_minute = 0;
    String city = "Sao Paulo"; // Adicionado um valor padrão
    String state = "SP";        // Adicionado um valor padrão
    float latitude = -23.55;  // Padrão para SP
    float longitude = -46.63; // Padrão para SP
};

struct AlertSettings {
    bool on_temperature = true;
    bool on_equipment = true;
    String email = "";
};

struct WeatherSettings {
    String api_key = OPENWEATHERMAP_API_KEY; 
    unsigned long sunrise = 0; 
    unsigned long sunset = 0;
};

// A struct principal que une todas as outras (nenhuma mudança aqui)
struct Settings {
    String profile = "custom";
    TemperatureSettings temperature;
    HeaterSettings heater;
    LightingSettings lighting;
    AlertSettings alerts;
    WeatherSettings weather;
};


// =================================================================
// 2. ENUMS E CONSTANTES DE HARDWARE (Nenhuma mudança aqui)
// =================================================================

// Origem do comando para controlar overrides
enum class TriggerSource {
    AUTO,       // Controle automático (agendado ou modo Sol/Lua)
    USER,       // Intervenção direta do usuário (botão físico ou web)
    MANUAL      // Comando manual via app/web (override até próximo evento)
};

// --- Configurações de Pinos do Hardware ---
constexpr uint8_t SENSOR_PIN  = D4;   // GPIO2
constexpr uint8_t HEATER_PIN  = D5;   // GPIO14 - Relé
constexpr uint8_t LUMEN_PIN   = D6;   // GPIO12 - Relé

constexpr uint8_t BTN_LUMEN   = 3;    // GPIO3 (RX) - botão com INPUT_PULLUP
constexpr uint8_t BTN_HEATER  = 1;    // GPIO1 (TX) - botão com INPUT_PULLUP
constexpr uint8_t BTN_RESET   = D3;   // GPIO0 (atenção no boot se pressionado)

// --- I2C ---
constexpr uint8_t I2C_SDA_PIN = D2;   // GPIO4
constexpr uint8_t I2C_SCL_PIN = D1;   // GPIO5


// --- Configurações de Comportamento ---
constexpr long UPDATE_INTERVAL = 2000;

constexpr uint8_t SCREEN_WIDTH = 128;
constexpr uint8_t SCREEN_HEIGHT = 64;

// =================================================================

#endif // CONFIG_H
