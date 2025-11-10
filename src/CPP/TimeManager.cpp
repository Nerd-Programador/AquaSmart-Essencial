#include "TimeManager.h"

// Construtor inicializa o cliente NTP
TimeManager::TimeManager() 
    : _timeClient(_ntpUdp, "pool.ntp.org", -3 * 3600, 60000) {
}

// --- Implementação NTP ---
void TimeManager::begin() {
    _timeClient.begin();
}

bool TimeManager::update() {
    // Agora a função retorna 'true' quando a sincronização é bem-sucedida
    return _timeClient.update(); 
}

int TimeManager::getHour() {
    return _timeClient.getHours();
}

int TimeManager::getMinute() {
    return _timeClient.getMinutes();
}

String TimeManager::getFormattedTime() {
    return _timeClient.getFormattedTime();
}

unsigned long TimeManager::getEpochTime() {
    return _timeClient.getEpochTime();
}

/*unsigned long TimeManager::getLocalEpochTime() {
    return _timeClient.getEpochTime(); // Já inclui o offset -3 horas
}

int TimeManager::getLocalHour() {
    return _timeClient.getHours(); // Já inclui o offset
}

int TimeManager::getLocalMinute() {
    return _timeClient.getMinutes(); // Já inclui o offset
}

String TimeManager::getLocalFormattedTime() {
    return _timeClient.getFormattedTime(); // Já inclui o offset
}*/

bool TimeManager::shouldLogNewHour() {
    if (_timeClient.getEpochTime() == 0) {
        return false;
    }
    int currentHour = _timeClient.getHours();
    if (_lastHourLogged == -1) {
        _lastHourLogged = currentHour;
        return true;
    }
    if (currentHour != _lastHourLogged) {
        _lastHourLogged = currentHour;
        return true;
    }
    return false;
}

// --- Implementação dos Contadores Regressivos ---

// Inicia o contador com a duração especificada
void TimeManager::startCountdown(TimerID id, unsigned long duration) {
    _timers[id].duration = duration;
    _timers[id].startTime = millis();
    _timers[id].active = true;
}

// Reinicia o contador
void TimeManager::resetCountdown(TimerID id) {
    _timers[id].active = false;
}

// Verifica se o contador está ativo
bool TimeManager::isCountdownActive(TimerID id) const {
    if (_timers.count(id)) { // Verifica se a chave/ID existe no mapa
        return _timers.at(id).active;
    }
    return false;
}

// Verifica se o contador expirou
bool TimeManager::isCountdownExpired(TimerID id) const {
    if (!isCountdownActive(id)) {
        return false;
    }
    // .at(id) é usado para acessar o valor no mapa com segurança
    return (millis() - _timers.at(id).startTime >= _timers.at(id).duration);
}

// Retorna a string formatada "MM:SS" do tempo restante
String TimeManager::getCountdownString(TimerID id) const {
    if (!isCountdownActive(id)) {
        return "";
    }

    const Countdown& timer = _timers.at(id);
    unsigned long elapsedTime = millis() - timer.startTime;
    if (elapsedTime >= timer.duration) {
        return "00:00";
    }

    unsigned long remainingMillis = timer.duration - elapsedTime;
    unsigned long totalSeconds = remainingMillis / 1000;

    int minutes = totalSeconds / 60;
    int seconds = totalSeconds % 60;

    char buffer[12]; // Buffer para "MM:SS\0"
    // Formata a string como "MM:SS"
    snprintf(buffer, sizeof(buffer), "%02d:%02d", minutes, seconds);

    return String(buffer);
}

// --- Implementação do Uptime ---
String TimeManager::getUptimeString() {
    // Pega o tempo total em milissegundos desde que o dispositivo ligou
    unsigned long totalSeconds = millis() / 1000;
    
    // Calcula dias, horas e minutos
    int days = totalSeconds / 86400;
    int hours = (totalSeconds % 86400) / 3600;
    int minutes = (totalSeconds % 3600) / 60;

    char buffer[20]; // Buffer para armazenar a string formatada

    // Formata a string de forma diferente se houver mais de 1 dia de uptime
    if (days > 0) {
        snprintf(buffer, sizeof(buffer), "%dd %02dh %02dm", days, hours, minutes);
    } else {
        snprintf(buffer, sizeof(buffer), "%02dh %02dm", hours, minutes);
    }
    
    return String(buffer);
}
