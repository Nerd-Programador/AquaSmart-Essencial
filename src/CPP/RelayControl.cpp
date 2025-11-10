#include "RelayControl.h"
#include "ConnectionManager.h"

RelayControl::RelayControl(uint8_t heaterPin, uint8_t lumenPin)
    : _heaterPin(heaterPin),
    _lumenPin(lumenPin),
    _heaterState(false),
    _lumenState(false),
    _tempSensor(nullptr),
    _connManager(nullptr),
    _timeManager(nullptr),
    _settings(nullptr),
    _displayManager(nullptr) {}

void RelayControl::begin(TempSensor* sensor, ConnectionManager* conn, Settings* settings, TimeManager* timeManager, DisplayManager* display) {
    _displayManager = display;
    _tempSensor = sensor;
    _connManager = conn;
    _settings = settings;
    _timeManager = timeManager;

    pinMode(_heaterPin, OUTPUT);
    pinMode(_lumenPin, OUTPUT);
    digitalWrite(_heaterPin, HIGH);
    digitalWrite(_lumenPin, HIGH);

    // INICIALIZAÇÃO ADICIONADA
    // Define o estado inicial para não haver "transição" falsa no primeiro loop.
    // Na dúvida, começamos com eles desligados. A primeira chamada de updateAuto corrigirá isso.
    _heaterScheduledStateAnterior = false;
    _lumenScheduledStateAnterior = false;
}

// Esta função é o "piloto automático", chamada periodicamente no loop principal
void RelayControl::updateAuto(float currentTemp) {
    if (!_settings || !_tempSensor || !_timeManager || !_tempSensor->isConnected()) {
        return;
    }

    // =================================================================
    // --- LÓGICA DO AQUECEDOR (COM TIMER DE SUSTENTAÇÃO GLOBAL) ---
    // =================================================================
    if (_settings->heater.mode == "auto") {

        // 🔹 NOVO: Se o timer está ativo, ele deve ser respeitado independente do override
        if (_timeManager->isCountdownActive(TimerID::HEATER_SAFETY_TIMER)) {

            bool turnOff = false;

            // Condição de desligamento por tempo
            if (_timeManager->isCountdownExpired(TimerID::HEATER_SAFETY_TIMER)) {
                //Serial.println("[Heater] Ciclo de sustentação de 1h concluído.");
                turnOff = true;
            }
            // Condição de desligamento por segurança de temperatura máxima
            else if (currentTemp >= _settings->temperature.max) {
                //Serial.println("[Heater] SEGURANÇA: Temp. máxima atingida durante o ciclo de sustentação.");
                turnOff = true;
            }

            if (turnOff) {
                _timeManager->resetCountdown(TimerID::HEATER_SAFETY_TIMER);
                controlHeater(false, TriggerSource::AUTO);
            }
            // Se nenhuma condição de desligamento for atendida, o aquecedor continua ligado normalmente
        }

        // 🔹 Lógica automática só roda se NÃO estiver em override manual
        if (!_isHeaterInManualOverride && !_timeManager->isCountdownActive(TimerID::HEATER_SAFETY_TIMER)) {
            // Condição para iniciar o ciclo: atingiu temperatura ideal
            if (isHeaterOn() && currentTemp >= _settings->temperature.ideal) {
                //Serial.println("[Heater] SEGURANÇA: Temp. ideal atingida com aquecedor ligado. Iniciando timer de desligamento.");
                //_timeManager->startCountdown(TimerID::HEATER_SAFETY_TIMER, 3600000); // 1 hora
            }
            // Condição para ligar o aquecedor (aquecimento normal)
            else if (currentTemp <= _settings->temperature.min) {
                controlHeater(true, TriggerSource::AUTO);
            }
        }
    }
    
    else if (_settings->heater.mode == "schedule") {

        // 🔹 NOVO: Se o timer está ativo, respeitar sempre (mesma regra do modo auto)
        if (_timeManager->isCountdownActive(TimerID::HEATER_SAFETY_TIMER)) {
            bool turnOff = false;

            if (_timeManager->isCountdownExpired(TimerID::HEATER_SAFETY_TIMER)) {
                //Serial.println("[Heater] Ciclo de sustentação de 1h concluído (schedule).");
                turnOff = true;
            }
            else if (currentTemp >= _settings->temperature.max) {
                //Serial.println("[Heater] SEGURANÇA: Temp. máxima atingida durante o ciclo (schedule).");
                turnOff = true;
            }

            if (turnOff) {
                _timeManager->resetCountdown(TimerID::HEATER_SAFETY_TIMER);
                controlHeater(false, TriggerSource::AUTO);
            }
        }

        // 🔹 Só executa a lógica de agendamento se NÃO estiver em override manual
        if (!_isHeaterInManualOverride && !_timeManager->isCountdownActive(TimerID::HEATER_SAFETY_TIMER)) {
            int currentHour = _timeManager->getHour();
            int currentMinute = _timeManager->getMinute();
            int nowInMinutes = currentHour * 60 + currentMinute;
            int onInMinutes = _settings->heater.on_hour * 60 + _settings->heater.on_minute;
            int offInMinutes = _settings->heater.off_hour * 60 + _settings->heater.off_minute;
            bool scheduleSaysOn = false;

            // Verifica se está no intervalo programado
            if (onInMinutes < offInMinutes) {
                if (nowInMinutes >= onInMinutes && nowInMinutes < offInMinutes) scheduleSaysOn = true;
            } else {
                if (nowInMinutes >= onInMinutes || nowInMinutes < offInMinutes) scheduleSaysOn = true;
            }

            // Ajuste: não liga se já atingiu temperatura ideal
            bool heaterShouldBeOn = scheduleSaysOn;
            if (scheduleSaysOn && currentTemp >= _settings->temperature.ideal) {
                heaterShouldBeOn = false;
            }

            controlHeater(heaterShouldBeOn, TriggerSource::AUTO);
        }
    }

    // 🔹 Regras globais de segurança (sempre ativas)
    // Se o aquecedor está ligado e a temperatura atingiu a ideal, inicia o timer de 1h
    if (isHeaterOn() 
        && !_timeManager->isCountdownActive(TimerID::HEATER_SAFETY_TIMER) 
        && currentTemp >= _settings->temperature.ideal) {
        _timeManager->startCountdown(TimerID::HEATER_SAFETY_TIMER, 3600000); // 1h
        if (_connManager) _connManager->sendSystemMessage("⏱ Timer global de segurança iniciado.");
        //Serial.println(F("⏱ Timer global de segurança iniciado."));
    }

    // =================================================================
    // --- LÓGICA DA ILUMINAÇÃO (Com a regra de descanso) ---
    // =================================================================
    if (_settings->lighting.mode != "manual") {
        bool lumenShouldBeOn = false;

        if (_settings->lighting.mode == "schedule") {
            lumenShouldBeOn = !isNightTime();
        } else if (_settings->lighting.mode == "sunrise") {
            if (_settings->weather.sunrise > 0 && _settings->weather.sunset > 0) {
                //unsigned long nowEpoch = _timeManager->getLocalEpochTime();
                unsigned long nowEpoch = _timeManager->getEpochTime();
                if (nowEpoch >= _settings->weather.sunrise && nowEpoch < _settings->weather.sunset) {
                    lumenShouldBeOn = true;
                }
            }
        }

        if (lumenShouldBeOn != _lumenScheduledStateAnterior) {
            if (_isLumenInManualOverride) {
                _isLumenInManualOverride = false;
                //Serial.println("[Override] Override da iluminação cancelado pelo próximo ciclo do sistema.");
                if (_connManager) _connManager->sendSystemMessage("🔄 Sistema retomou controle da iluminação");
            }
        }

        if (!_isLumenInManualOverride) {
            controlLumen(lumenShouldBeOn, TriggerSource::AUTO);
        }

        _lumenScheduledStateAnterior = lumenShouldBeOn;
    }

    // =================================================================
    // --- GUARDIÃO FINAL: REGRA DE DESCANSO OBRIGATÓRIO ---
    // =================================================================
    // Esta verificação roda por último e sobrepõe TUDO.
    int currentHour = _timeManager->getHour();
    if (currentHour >= 22/* || currentHour < 5*/) {
        // Se a luz estiver acesa durante o período de descanso...
        if (isLumenOn()) {
            // ...força o desligamento.
            //Serial.println("[SEGURANÇA] Período de descanso obrigatório. Forçando desligamento da iluminação.");
            controlLumen(false, TriggerSource::AUTO);
            // Opcional: Enviar uma mensagem ao usuário
            if (_connManager) _connManager->sendSystemMessage("🌙 Hora do descanso. Luz desligada.");
        }
    }
}

// O "GATEKEEPER" do Aquecedor
// Este método agora aplica regras de bloqueio antes de ligar/desligar o aquecedor
// Ele também envia mensagens de feedback ao usuário e exibe mensagens temporárias no display
void RelayControl::controlHeater(bool state, TriggerSource source) {
    if (state == _heaterState) return; // Se já está no estado desejado, não faz nada
    if (!_settings || !_tempSensor) return;

    std::optional<float> tempOptional = _tempSensor->getTemperature();
    if (!tempOptional.has_value()) {
        if (_connManager) _connManager->sendSystemMessage("⚠️ Bloqueado: Falha no sensor!");
        return; // Bloqueia se o sensor falhar
    }
    float currentTemp = tempOptional.value();

    // Se a solicitação for MANUAL, ativa override mas com regras mais flexíveis
    if (source != TriggerSource::AUTO) {
        _isHeaterInManualOverride = true;
        //Serial.println("[Override] Aquecedor em modo de override manual.");

        // REGRA DE SEGURANÇA CRÍTICA: Bloqueia LIGAR apenas em temperaturas PERIGOSAS
        if (state && currentTemp >= (_settings->temperature.max + 2.0)) {
            if (_connManager) _connManager->sendSystemMessage("🚫 SEGURANÇA: Temperatura crítica! (" + String(currentTemp, 1) + "°C)");
            if (_displayManager) _displayManager->showTemporaryMessage("Temp. crítica!");
            return;
        }

        // Regra 1: Bloqueia LIGAR se já estiver no máximo ou acima
        if (state && currentTemp >= _settings->temperature.max) {
            if (_connManager) _connManager->sendSystemMessage("⚠️ Aviso: Temp. alta (" + String(currentTemp, 1) + "°C)");
            if (_displayManager) _displayManager->showTemporaryMessage("Temp. alta!");
            return;
        }

        // Regra 2: Bloqueia DESLIGAR se já estiver no mínimo ou abaixo
        if (!state && currentTemp <= _settings->temperature.min) {
            if (_connManager) _connManager->sendSystemMessage("⚠️ Aviso: Temp. baixa (" + String(currentTemp, 1) + "°C)");
            if (_displayManager) _displayManager->showTemporaryMessage("Temp. baixa!");
            return;
        }
    }

    // --- Se a ação passou por todas as regras, executa ---
    _heaterState = state;
    digitalWrite(_heaterPin, _heaterState ? LOW : HIGH);

    // Apenas se o usuário ligar manualmente, cancelamos um possível bloqueio
    if (source == TriggerSource::USER) {
        if (state) {
            // Usuário ligou → cancela um possível bloqueio
            if (_timeManager->isCountdownActive(TimerID::HEATER_SAFETY_TIMER)) {
                _timeManager->resetCountdown(TimerID::HEATER_SAFETY_TIMER);
                if (_connManager) _connManager->sendSystemMessage("🔒 Bloqueio do aquecedor cancelado manualmente.");
            }
        } else {
            // Usuário desligou → cancela o timer de segurança
            if (_timeManager->isCountdownActive(TimerID::HEATER_SAFETY_TIMER)) {
                _timeManager->resetCountdown(TimerID::HEATER_SAFETY_TIMER);
                if (_connManager) _connManager->sendSystemMessage("⏹ Timer cancelado pelo usuário.");
                //Serial.println(F("⏹ Timer de segurança cancelado (heater OFF manual)."));
            }
        }
    }

    // Feedback ao usuário com informação sobre override
    String msg = "🔥 Heate ";
    msg += (_heaterState ? "ligado" : "desligado");

    if (_connManager) _connManager->sendSystemMessage(msg);
    if (_displayManager) _displayManager->showTemporaryMessage(msg);
}

// --- GATEKEEPER DA ILUMINAÇÃO ---
// Este método agora verifica se é noite antes de ligar a luz, mesmo que seja manual
void RelayControl::controlLumen(bool state, TriggerSource source) {
    if (state == _lumenState) return;
    if (!_settings || !_timeManager) return;

    if (source != TriggerSource::AUTO) {
        _isLumenInManualOverride = true;
        //Serial.println("[Override] Iluminação em modo de override manual.");

        // Se a solicitação for MANUAL para LIGAR, aplica a regra de horário
        if (state == true) {
            int currentHour = _timeManager->getHour();
    
            // Regra: BLOQUEIA comandos USER entre 23h e 6h, mas PERMITE comandos AUTO
            if (currentHour >= 23 || currentHour < 6) {
                if (_connManager) _connManager->sendSystemMessage("🌙 Aviso: Horário de descanso");
                if (_displayManager) _displayManager->showTemporaryMessage("Hora do descanso");
                //Serial.println("[Override] Comando manual bloqueado durante horário de descanso.");
                return; // BLOQUEIA
            }
        }
    }

    // --- Se a ação passou pela regra, executa ---
    _lumenState = state;
    digitalWrite(_lumenPin, _lumenState ? LOW : HIGH);

    // Feedback ao usuário com informação sobre override
    String msg = "💡 Lumen ";
    msg += (_lumenState ? "ligada" : "desligada");

    if (_connManager) _connManager->sendSystemMessage(msg);
    if (_displayManager) _displayManager->showTemporaryMessage(msg, 2000);
}

// (Getters e outras funções permanecem os mesmos)
bool RelayControl::isHeaterOn() { return _heaterState; }
bool RelayControl::isLumenOn() { return _lumenState; }

std::optional<float> RelayControl::getTemperature() {
    if (_tempSensor) {
        return _tempSensor->getTemperature();
    }
    return std::nullopt; // Retorna um opcional vazio em caso de erro
}

// Esta função privada verifica se a hora atual está fora do período programado para a luz ficar acesa.
bool RelayControl::isNightTime() const {
    if (!_timeManager || !_settings) return true; // Medida de segurança: na dúvida, é noite.

    // Converte todos os horários para minutos desde a meia-noite para facilitar a comparação
    int now_in_minutes = _timeManager->getHour() * 60 + _timeManager->getMinute();
    int on_in_minutes = _settings->lighting.on_hour * 60 + _settings->lighting.on_minute;
    int off_in_minutes = _settings->lighting.off_hour * 60 + _settings->lighting.off_minute;

    // Verifica se é um agendamento normal (liga e desliga no mesmo dia)
    if (on_in_minutes < off_in_minutes) {
        // É noite se a hora atual for ANTES de ligar OU DEPOIS de desligar
        return now_in_minutes < on_in_minutes || now_in_minutes >= off_in_minutes;
    } 
    // Verifica se é um agendamento que vira a noite (ex: liga 22h, desliga 6h)
    else {
        // É noite se a hora atual estiver ENTRE a hora de desligar e a hora de ligar
        return now_in_minutes >= off_in_minutes && now_in_minutes < on_in_minutes;
    }
}

void RelayControl::clearHeaterOverride() {
    _isHeaterInManualOverride = false;
}

void RelayControl::clearLumenOverride() {
    _isLumenInManualOverride = false;
}


void RelayControl::toggleLumen() {
    controlLumen(!isLumenOn(), TriggerSource::MANUAL);
}

void RelayControl::toggleHeater() {
    controlHeater(!isHeaterOn(), TriggerSource::MANUAL);
}
