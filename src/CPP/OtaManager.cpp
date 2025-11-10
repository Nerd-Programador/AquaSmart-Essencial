#include "OtaManager.h"

OtaManager::OtaManager() : _displayManager(nullptr) {}

void OtaManager::begin(DisplayManager* display) {
    _displayManager = display;

    // Define o nome do dispositivo que aparecerá na rede
    ArduinoOTA.setHostname("aquasmart");
    // (Opcional) descomente e defina uma senha para proteger o upload
    // ArduinoOTA.setPassword("sua_senha"); 

    // --- Callbacks do Processo OTA ---

    ArduinoOTA.onStart([this]() {
        String type;
        if (ArduinoOTA.getCommand() == U_FLASH) {
            type = "sketch";
        } else { // U_FS
            type = "filesystem";
        }
        //Serial.println("OTA: Iniciando atualização do " + type);
        // Mostra na tela que a atualização começou
        if (_displayManager) {
            _displayManager->drawOtaUpdateScreen(0); 
        }
    });

    ArduinoOTA.onEnd([]() {
        //Serial.println("\nOTA: Atualização concluída.");
    });

    ArduinoOTA.onProgress([this](unsigned int progress, unsigned int total) {
        int percentage = (progress / (total / 100));
        //Serial.printf("OTA: Progresso: %u%%\r", percentage);
        // Atualiza a barra de progresso na tela
        if (_displayManager) {
            _displayManager->drawOtaUpdateScreen(percentage);
        }
    });
/*
    ArduinoOTA.onError([](ota_error_t error) {
        Serial.printf("OTA: Erro[%u]: ", error);
        if (error == OTA_AUTH_ERROR) Serial.println("Falha na autenticação");
        else if (error == OTA_BEGIN_ERROR) Serial.println("Falha ao iniciar");
        else if (error == OTA_CONNECT_ERROR) Serial.println("Falha na conexão");
        else if (error == OTA_RECEIVE_ERROR) Serial.println("Falha ao receber");
        else if (error == OTA_END_ERROR) Serial.println("Falha ao finalizar");
    });
*/

    ArduinoOTA.onError([this](ota_error_t error) {
        String errorMsg;
        switch (error) {
            case OTA_AUTH_ERROR:    errorMsg = "Falha: Auth"; break;
            case OTA_BEGIN_ERROR:   errorMsg = "Falha: Begin"; break;
            case OTA_CONNECT_ERROR: errorMsg = "Falha: Conn"; break;
            case OTA_RECEIVE_ERROR: errorMsg = "Falha: RX"; break;
            case OTA_END_ERROR:     errorMsg = "Falha: End"; break;
            default:                errorMsg = "Erro desconhecido"; break;
        }

        if (_displayManager) {
            _displayManager->drawOtaErrorScreen(errorMsg);
        }

        delay(5000);  // Mantém mensagem visível
        ESP.restart();
    });
    
    ArduinoOTA.begin();
    //Serial.println("OTA pronto para receber atualizações.");
}

void OtaManager::handle() {
    ArduinoOTA.handle();
}