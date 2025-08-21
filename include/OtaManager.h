#ifndef OTAMANAGER_H
#define OTAMANAGER_H

#include <ArduinoOTA.h>
#include "DisplayManager.h" // Precisa do Display para dar feedback

class OtaManager {
public:
    OtaManager();

    // O begin recebe o DisplayManager para poder mostrar o progresso na tela
    void begin(DisplayManager* display);

    // O handle deve ser chamado no loop principal para verificar por atualizações
    void handle();

private:
    DisplayManager* _displayManager;
};

#endif // OTAMANAGER_H