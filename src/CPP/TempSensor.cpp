#include "TempSensor.h"

// Implementação do Construtor
TempSensor::TempSensor(uint8_t pin)
    : _pin(pin),
    _lastTemp(0.0),
    _connected(false),
    _oneWire(_pin),       // Inicializa o OneWire com o pino fornecido
    _sensors(&_oneWire) {} // Passa a referência do OneWire para o DallasTemperature

// Implementação do método begin()
void TempSensor::begin() {
    _sensors.begin();
    // Tenta uma leitura inicial para verificar a conexão
    _sensors.requestTemperatures();
    float temp = _sensors.getTempCByIndex(0);
    if (temp != DEVICE_DISCONNECTED_C) {
        _connected = true;
        _lastTemp = temp;
    } else {
        _connected = false;
    }
}

// Implementação do método getTemperature()
std::optional<float> TempSensor::getTemperature() {
    _sensors.requestTemperatures();
    float temp = _sensors.getTempCByIndex(0);

    if (temp == DEVICE_DISCONNECTED_C) {
        _connected = false;
        //Serial.println("Erro: Não foi possível ler o sensor!");
        // Em caso de erro, retorna um opcional VAZIO
        return std::nullopt;
    }
    
    _connected = true;
    _lastTemp = temp;
    // Em caso de sucesso, retorna o opcional contendo o valor da temperatura
    return temp;
}

// Implementação do método isConnected()
bool TempSensor::isConnected() {
    return _connected;
}