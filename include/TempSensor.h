#ifndef TEMPSENSOR_H
#define TEMPSENSOR_H

#include <Arduino.h>
#include <OneWire.h>
#include <DallasTemperature.h>
#include <optional>

class TempSensor {
public:
    // Construtor: recebe o pino onde o sensor está conectado
    TempSensor(uint8_t pin);

    // Método de inicialização, para ser chamado no setup()
    void begin();

    // Método principal para obter a temperatura atual
    std::optional<float> getTemperature();

    // Método para verificar se o sensor está conectado
    bool isConnected();

private:
    uint8_t _pin;           // Armazena o pino do sensor
    float _lastTemp;        // Armazena a última temperatura válida
    bool _connected;        // Flag de status da conexão

    OneWire _oneWire;           // Instância do OneWire
    DallasTemperature _sensors; // Instância do DallasTemperature
};

#endif // TEMPSENSOR_H