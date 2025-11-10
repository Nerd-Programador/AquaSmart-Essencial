#ifndef TIMEMANAGER_H
#define TIMEMANAGER_H

#include <Arduino.h>
#include <NTPClient.h>
#include <WiFiUdp.h>
#include <map>

struct Countdown {
    bool active = false;
    unsigned long startTime = 0;
    unsigned long duration = 0;
};

enum TimerID {
    HEATER_SAFETY_TIMER
};

class TimeManager {
public:
    TimeManager();

    // --- Métodos para Tempo Real (NTP) ---
    void begin();
    bool update();

    // Funções de tempo (retornam horário LOCAL)
    int getHour();
    int getMinute();
    String getFormattedTime();
    unsigned long getEpochTime();
    
    /*/ Novas funções para tempo local
    unsigned long getLocalEpochTime();
    int getLocalHour();
    int getLocalMinute();
    String getLocalFormattedTime();*/

    String getUptimeString();
    bool shouldLogNewHour();

    // --- Métodos para Contadores Regressivos ---
    void startCountdown(TimerID id, unsigned long duration);
    void resetCountdown(TimerID id);
    bool isCountdownActive(TimerID id) const;
    bool isCountdownExpired(TimerID id) const;
    String getCountdownString(TimerID id) const;

private:
    WiFiUDP _ntpUdp;
    NTPClient _timeClient;
    int _lastHourLogged = -1;
    std::map<TimerID, Countdown> _timers;
};

#endif // TIMEMANAGER_H