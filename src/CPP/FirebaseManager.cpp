/*
#include "FirebaseManager.h"

// --- Callback e Variáveis Globais ---
// Precisamos de uma forma de passar o UID do callback C-style para a nossa classe.
// Usaremos uma variável global temporária para isso.
String G_firebase_uid = "";
bool firebaseIsReady = false;

void tokenStatusCallback(TokenInfo &info) { // Passando por referência '&' é mais eficiente
    if (info.status() == token_status_ready) {
        Serial.println(">>> Firebase: Token de autenticacao pronto.");
        // Salvamos o UID na nossa variável global quando o token estiver pronto
        G_firebase_uid = info.uid().c_str(); 
        firebaseIsReady = true;
    } else {
        Serial.printf(">>> Firebase: Falha na autenticacao: %s\n", info.error().message().c_str());
    }
}

// --- Implementação da Classe ---

FirebaseManager::FirebaseManager() {}

void FirebaseManager::begin() {
    _config.api_key = FIREBASE_API_KEY;
    _config.database_url = FIREBASE_DATABASE_URL;
    _config.token_status_callback = tokenStatusCallback;

    Firebase.begin(&_config, &_auth);
    Firebase.reconnectWiFi(true);
    
    // O signUp com email/senha não é o fluxo principal para o segredo do BD,
    // mas podemos mantê-lo para criar o usuário da primeira vez.
    // Para autenticação com Segredo, o begin já é suficiente.
    // Vamos simplificar e focar no begin.
    Serial.println("Firebase iniciado. Aguardando status do token...");
    }

    void FirebaseManager::handle() {
    // Quando o callback global sinalizar que está pronto,
    // nós copiamos o UID para dentro da nossa classe e ficamos prontos.
    if (firebaseIsReady && !_isReady) {
        Serial.println(">>> FirebaseManager esta pronto para operar!");
        _uid = G_firebase_uid; // Copia o UID para a variável da classe
        _isReady = true;
    }
}

bool FirebaseManager::isReady() {
    return _isReady;
}

void FirebaseManager::sendStatus(float temp, bool heaterState, bool lumenState) {
    // A única verificação que mantemos é se a autenticação está pronta.
    if (!_isReady) return;

    // REMOVEMOS O TIMER DE 10 SEGUNDOS DAQUI.

    String dbPath = "usuarios/" + String(Firebase.auth().token.uid) + "/dispositivos/device01/status";

    FirebaseJson json;
    json.set("sensores/temperatura", temp);
    json.set("reles/heater", heaterState);
    json.set("reles/lumen", lumenState);
    json.set("ultima_vez_visto/.sv", "timestamp");

    Serial.println("-> Enviando status para o Firebase...");
    if (!Firebase.setJSON(_fbdo, dbPath, json)) {
        Serial.println("-> ERRO ao enviar status: " + _fbdo.errorReason());
    } else {
        Serial.println("-> Status enviado com sucesso!");
    }
}
*/