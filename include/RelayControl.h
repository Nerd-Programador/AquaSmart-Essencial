#ifndef RELAYCONTROL_H
#define RELAYCONTROL_H

#include <Arduino.h>
#include "TempSensor.h"     // Precisa conhecer a classe TempSensor para usar o ponteiro
#include "TimeManager.h"   // Precisa da classe TimerManager para o timer interno
#include "Config.h"         // Precisa do Config.h para o enum TriggerSource e constantes
#include "DisplayManager.h" // Precisa do DisplayManager para exibir mensagens no OLED
#include <optional> // Para usar std::optional, que é uma boa prática para lidar com valores que podem não existir

// "Declaração Antecipada" (Forward Declaration)
// Isso diz ao compilador: "Confie em mim, uma classe chamada ConnectionManager existe".
// Usamos isso para evitar erros de "inclusão circular" com ConnectionManager.h
class TempSensor;
class ConnectionManager;
class Settings;
class DisplayManager;

class RelayControl {
public:
    // Construtor: recebe os pinos do aquecedor e da iluminação
    RelayControl(uint8_t heaterPin, uint8_t lumenPin);

    // Método de inicialização, para ser chamado no setup()
    void begin(TempSensor* sensor, ConnectionManager* connManager, Settings* settings, TimeManager* timeManager, DisplayManager* display);

    // Função principal da lógica autônoma, chamada no loop
    void updateAuto(float currentTemp);

    // Os novos "Gatekeepers" que recebem a origem do comando
    void controlHeater(bool state, TriggerSource source);
    void controlLumen(bool state, TriggerSource source);

    // Funções para obter o estado atual ("Getters")
    bool isHeaterOn();
    bool isLumenOn();
    std::optional<float> getTemperature();

    void clearHeaterOverride();
    void clearLumenOverride();
    
    void toggleLumen();
    void toggleHeater();
    

private:
    // Pinos dos relés
    uint8_t _heaterPin;
    uint8_t _lumenPin;

    // Variáveis para armazenar o estado atual (true = ON, false = OFF)
    bool _heaterState;
    bool _lumenState;

    // Ponteiros para as dependências (outros gerenciadores)
    TempSensor* _tempSensor;
    ConnectionManager* _connManager;
    TimeManager* _timeManager;
    Settings* _settings;
    DisplayManager* _displayManager;

    // Timers para o override manual
    // Flags para controlar o override manual até o próximo evento
    bool _isHeaterInManualOverride = false;
    bool _isLumenInManualOverride = false;

    // Novas flags para detectar a mudança de ciclo
    bool _heaterScheduledStateAnterior = false;
    bool _lumenScheduledStateAnterior = false;

    bool isNightTime() const; // Método auxiliar para verificar se é noite (usando o TimeManager)
};

#endif // RELAYCONTROL_H