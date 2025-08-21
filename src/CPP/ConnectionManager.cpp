#include "ConnectionManager.h"
#include "RelayControl.h" 
#include <functional> // Necessário para std::bind
#include <LittleFS.h>
#include <ESP8266HTTPUpdateServer.h>

// Armazena o HTML da página 404 na memória Flash para economizar RAM
const char PAGE_404[] PROGMEM = R"=====(
<!DOCTYPE html>
<html lang="pt-BR">
<head>
    <meta charset="UTF-8">
    <title>404 - Nao Encontrado</title>
    <style>
        body { background-color: #1a202c; color: #a0aec0; font-family: Arial, sans-serif; text-align: center; padding-top: 50px; }
        h1 { color: #e53e3e; }
        a { color: #38b2ac; }
    </style>
</head>
<body>
    <h1>404 - Página Não Encontrada</h1>
    <p>O recurso que você procura não foi encontrado no servidor.</p>
    <p><a href="/">Voltar ao Painel Principal</a></p>
</body>
</html>
)=====";

// Adicione o protótipo da função saveConfiguration que está no main.cpp
void saveConfiguration();

ConnectionManager::ConnectionManager() 
    : _displayManager(nullptr),
    _relayControl(nullptr),
    _settings(nullptr),
    _timeManager(nullptr),
    _server(80),           // O servidor HTTP rodará na porta 80
    _webSocket(81),
    _uploadFile() {}   // O WebSocket rodará na porta 81

// O método setSettings salva o ponteiro para a struct global
void ConnectionManager::setSettings(Settings* settings) {
    _settings = settings;
}

bool ConnectionManager::begin(DisplayManager* display) {
    _displayManager = display;
    WiFiManager wm;

    // Mantém o portal ativo indefinidamente
    wm.setConfigPortalTimeout(0);

    // Mostra instruções no display
    if (_displayManager) _displayManager->drawConnectingScreen();

    if (!wm.autoConnect("AquaSmart-Setup")) {
        Serial.println("Falha ao conectar.");
        if (_displayManager) _displayManager->drawFailedConnectionScreen();
        unsigned long startTime = millis();
        while (millis() - startTime < 5000) {}
        ESP.restart();
        return false;
    }

    Serial.println("Conectado com sucesso à rede Wi-Fi!");
    Serial.print("Endereço IP: ");
    Serial.println(WiFi.localIP());

    if (MDNS.begin("aquasmart")) {
        Serial.println("Servidor mDNS iniciado. Acesse em http://aquasmart.local");
        MDNS.addService("http", "tcp", 80);
    }

    if (_displayManager) _displayManager->drawConnectedScreen(WiFi.localIP().toString());
    delay(4000);

    return true;
}


bool createDirectories(String path) {
    if (LittleFS.exists(path)) {
        Serial.printf("Diretório já existe: %s\n", path.c_str());
        return true; // Diretório já existe
    }

    String currentPath = "";
    int startIndex = 0;
    int nextSlash;

    while ((nextSlash = path.indexOf('/', startIndex)) != -1) {
        currentPath = path.substring(0, nextSlash);
        startIndex = nextSlash + 1;

        if (!LittleFS.exists(currentPath)) {
            if (!LittleFS.mkdir(currentPath)) {
                Serial.printf("Falha ao criar o diretório: %s\n", currentPath.c_str());
                return false; // Falha ao criar o diretório
            } else {
                Serial.printf("Diretório criado: %s\n", currentPath.c_str());
            }
        }
    }

    if (!LittleFS.exists(path)) {
        return LittleFS.mkdir(path);
    }
    return true; // Diretório já existe ou foi criado com sucesso
}

void ConnectionManager::_handleFileUpload() {
    HTTPUpload& upload = _server.upload();

    if (upload.status == UPLOAD_FILE_START) {
        // Captura o caminho de destino do cabeçalho (com estrutura de pasta)
        if (_server.hasHeader("X-Target-Path")) {
            _currentUploadPath = _server.header("X-Target-Path");
            _currentUploadPath.replace("%2F", "/"); // Decodifica barra se necessário
            _currentUploadPath.replace("+", " ");   // Corrige espaços
        } else {
            _currentUploadPath = "/" + upload.filename;
        }

        Serial.printf("[UPLOAD] Caminho alvo: %s\n", _currentUploadPath.c_str());

        // Garante que os diretórios necessários existem
        int lastSlash = _currentUploadPath.lastIndexOf('/');
        if (lastSlash > 0) {
            String dirPath = _currentUploadPath.substring(0, lastSlash);
            if (!createDirectories(dirPath)) {
                Serial.printf("[ERRO] Falha ao criar diretório: %s\n", dirPath.c_str());
                return;
            }
        }

        // Abre o arquivo para escrita
        _uploadFile = LittleFS.open(_currentUploadPath, "w");
        if (!_uploadFile) {
            Serial.printf("[ERRO] Não foi possível abrir o arquivo: %s\n", _currentUploadPath.c_str());
        }
    } 
    else if (upload.status == UPLOAD_FILE_WRITE) {
        if (_uploadFile) {
            size_t bytesWritten = _uploadFile.write(upload.buf, upload.currentSize);
            if (bytesWritten != upload.currentSize) {
                Serial.printf("[ERRO] Escrita incompleta! Esperado: %d, Escrito: %d\n", upload.currentSize, bytesWritten);
            }
        }
    } 
    else if (upload.status == UPLOAD_FILE_END) {
        if (_uploadFile) {
            _uploadFile.close();
            Serial.printf("[UPLOAD] Concluído: %s (%u bytes)\n", _currentUploadPath.c_str(), upload.totalSize);
        }
    }
}

// Esta função navega pelas pastas para construir a lista de arquivos
void listFilesRecursive(JsonArray& array, const char* path) {
    Dir dir = LittleFS.openDir(path);
    while (dir.next()) {
        String filePath = String(path) + "/" + dir.fileName();
        filePath.replace("//", "/"); // Evita barras duplas

        // Se for um diretório, chama a si mesma para listar o conteúdo dele
        if (dir.isDirectory()) {
            listFilesRecursive(array, filePath.c_str());
        } else {
            // Se for um arquivo, adiciona ao JSON
            JsonObject file = array.add<JsonObject>();
            file["path"] = filePath;
            file["size"] = dir.fileSize();
        }
    }
}

void ConnectionManager::beginServer() {
    if(!LittleFS.begin()){
        Serial.println("Falha ao montar o LittleFS.");
        return;
    }

    // --- INICIA O SERVIDOR HTTP ---
    _webSocket.begin();
    _webSocket.onEvent(std::bind(&ConnectionManager::_webSocketEvent, this, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4));
    
    // --- REGISTRA A FUNÇÃO DE CALLBACK PARA UPLOAD ---
    _server.onFileUpload(std::bind(&ConnectionManager::_handleFileUpload, this));

    // --- ENDPOINTS DO SERVIDOR ---

    // /ping: para teste de conexão rápido
    _server.on("/ping", HTTP_GET, [this](){
        _server.send(200, "text/plain", "pong");
    });
    
    // --- ROTA PARA INFORMAÇÕES DO SISTEMA DE ARQUIVOS ---
    // /fsinfo: envia informações do LittleFS
    _server.on("/fsinfo", HTTP_GET, [this](){
        FSInfo fs_info;
        LittleFS.info(fs_info);
        String json = "{";
        json += "\"total\":" + String(fs_info.totalBytes) + ",";
        json += "\"livre\":" + String(fs_info.totalBytes - fs_info.usedBytes);
        json += "}";
        _server.send(200, "application/json", json);
    });

    // /files: envia a lista de arquivos no LittleFS de forma recursiva
    _server.on("/files", HTTP_GET, [this](){
        JsonDocument doc;
        JsonArray array = doc.to<JsonArray>();
        
        // Inicia a listagem recursiva a partir da raiz "/"
        listFilesRecursive(array, "/");

        String jsonString;
        serializeJson(doc, jsonString);
        _server.send(200, "application/json", jsonString);
    });

    // --- ENDPOINT para receber o upload de arquivos ---
    _server.on("/upload", HTTP_POST, [this](){
        _server.send(200, "text/plain", "Upload Concluido!");
    });

    // --- ENDPOINT para servir o histórico do gráfico ---
    // /history.json: Envia o histórico de temperaturas
    _server.on("/history.json", HTTP_GET, [this](){
        if (LittleFS.exists("/json/history.json")) {
            File file = LittleFS.open("/json/history.json", "r");
            _server.streamFile(file, "application/json");
            file.close();
        } else {
            _server.send(200, "application/json", "[]");
        }
    });

    // --- ENDPOINT PARA O TEMPO DE ATIVIDADE (UPTIME) ---
    _server.on("/uptime", HTTP_GET, [this](){
        JsonDocument doc;
        // Chama a nova função do TimeManager para obter o tempo formatado
        doc["uptime"] = _timeManager->getUptimeString();
        
        String jsonString;
        serializeJson(doc, jsonString);
        _server.send(200, "application/json", jsonString);
    });

    // /version: Envia a versão do firmware
    _server.on("/version", HTTP_GET, [this]() {
    JsonDocument doc; // Cria um documento JSON
    // Adiciona os campos
    doc["version"] = "v1.2.0";
    doc["build"] = "19-08-2025";
    doc["hardware"] = "ESP8266";
    // Converte o documento para uma String
    String jsonString;
    serializeJson(doc, jsonString);
    // Envia a String resultante
    _server.send(200, "application/json", jsonString);
    });

    // --- ENDPOINT PARA SALVAR AS CONFIGURAÇÕES ---
    _server.on("/settings", HTTP_POST, [this](){
        if (_server.hasArg("plain") == false) {
            _server.send(400, "text/plain", "Corpo da requisicao vazio");
            return;
        }

        // Usamos um JsonDocument, que é seguro para memória.
        JsonDocument doc;
        DeserializationError error = deserializeJson(doc, _server.arg("plain"));

        if (error) {
            Serial.print("Falha ao analisar JSON de config: ");
            Serial.println(error.c_str());
            _server.send(500, "text/plain", "JSON invalido");
            return;
        }

        // Atualiza a struct global 'settings' campo por campo (como antes)
        if (_settings) {
            _settings->profile = doc["profile"] | _settings->profile;
            
            _settings->temperature.min = doc["temperature"]["min"] | _settings->temperature.min;
            _settings->temperature.ideal = doc["temperature"]["ideal"] | _settings->temperature.ideal;
            _settings->temperature.max = doc["temperature"]["max"] | _settings->temperature.max;
            
            _settings->heater.mode = doc["heater"]["mode"] | _settings->heater.mode;
            if (!doc["heater"]["scheduleOn"].isNull()) {
                sscanf(doc["heater"]["scheduleOn"], "%d:%d", &_settings->heater.on_hour, &_settings->heater.on_minute);
            }
            if (!doc["heater"]["scheduleOff"].isNull()) {
                sscanf(doc["heater"]["scheduleOff"], "%d:%d", &_settings->heater.off_hour, &_settings->heater.off_minute);
            }

            _settings->lighting.mode = doc["lighting"]["mode"] | _settings->lighting.mode;
            if (!doc["lighting"]["scheduleOn"].isNull()) {
                sscanf(doc["lighting"]["scheduleOn"], "%d:%d", &_settings->lighting.on_hour, &_settings->lighting.on_minute);
            }
            if (!doc["lighting"]["scheduleOff"].isNull()) {
                sscanf(doc["lighting"]["scheduleOff"], "%d:%d", &_settings->lighting.off_hour, &_settings->lighting.off_minute);
            }

            _settings->lighting.city = doc["lighting"]["city"] | _settings->lighting.city;
            _settings->lighting.state = doc["lighting"]["state"] | _settings->lighting.state;

            // ... continue para os alertas, etc.

            saveConfiguration();
            
            _server.send(200, "text/plain", "Configuracoes salvas!");
        } else {
            _server.send(500, "text/plain", "Erro interno do servidor");
        }
    });

    // --- ENDPOINT PARA RESTAURAR AS CONFIGURAÇÕES PADRÃO ---
    _server.on("/reset_settings", HTTP_POST, [this](){
        Serial.println("[HTTP] Recebido POST /reset_settings");
        // Chama a função global para carregar as configurações padrão
        // e salvar no LittleFS (isso deve ser implementado no main.cpp)
        loadConfiguration();
        saveConfiguration();

        _server.send(200, "text/plain", "Configuracoes restauradas para o padrao!");
        Serial.println("[HTTP] Configuracoes restauradas para o padrao.");
    });

    // --- ENDPOINT PARA EXPORTAR AS CONFIGURAÇÕES (DOWNLOAD) ---
    _server.on("/download_config", HTTP_GET, [this](){
        Serial.println("[HTTP] Recebido GET /download_config");
        const char* configFilePath = "/json/config.json";
        if (LittleFS.exists(configFilePath)) {
            File configFile = LittleFS.open(configFilePath, "r");
            // Define o cabeçalho Content-Disposition para forçar o download
            _server.sendHeader("Content-Disposition", "attachment; filename=aquasmart_config.json");
            _server.streamFile(configFile, "application/json");
            configFile.close();
            Serial.println("[HTTP] aquasmart_config.json enviado para download.");
        } else {
            _server.send(404, "text/plain", "Arquivo de configuracao nao encontrado.");
            Serial.println("[HTTP] Arquivo de configuracao nao encontrado para download.");
        }
    });

    // --- ENDPOINT PARA DADOS DO CLIMA ---
    _server.on("/weather_data", HTTP_GET, [this](){
        if (!_settings) {
            _server.send(500, "application/json", "{\"error\":\"Settings not initialized\"}");
            return;
        }

        JsonDocument doc;
        // Adiciona os timestamps de nascer e pôr do sol ao JSON
        doc["sunrise"] = _settings->weather.sunrise;
        doc["sunset"] = _settings->weather.sunset;

        String jsonString;
        serializeJson(doc, jsonString);
        _server.send(200, "application/json", jsonString);
    });

    // --- LÓGICA DE SERVIDOR WEB UNIFICADA ---
    _server.onNotFound([this]() {
        // Pega o caminho que o navegador pediu (ex: "/", "/css/style.css")
        String path = _server.uri();

        // Se for a raiz, aponta para o index.html
        if (path.endsWith("/")) {
            path = "/index.html";
        }

        // Define o tipo de conteúdo com base na extensão
        String contentType = "text/plain";
        if(path.endsWith(".html")) contentType = "text/html";
        else if(path.endsWith(".css")) contentType = "text/css";
        else if(path.endsWith(".js")) contentType = "application/javascript";
        else if(path.endsWith(".svg")) contentType = "image/svg+xml";
        else if(path.endsWith(".ico")) contentType = "image/x-icon";
        else if(path.endsWith(".json")) contentType = "application/json";
        else if(path.endsWith(".png")) contentType = "image/png";
        else if(path.endsWith(".jpg") || path.endsWith(".jpeg")) contentType = "image/jpeg";
        else if(path.endsWith(".woff")) contentType = "font/woff";
        else if(path.endsWith(".woff2")) contentType = "font/woff2";

        // Verifica se o arquivo existe na memória
        if (LittleFS.exists(path)) {
            // Se existe, abre e envia para o navegador
            File file = LittleFS.open(path, "r");
            _server.streamFile(file, contentType);
            file.close();
        } else {
            // Se não existe, envia nossa página de erro 404
            Serial.printf("ARQUIVO NAO ENCONTRADO: %s\n", path.c_str());
            _server.send_P(404, "text/html", PAGE_404);
        }
    });

    _server.begin();
    Serial.println("Servidor HTTP e WebSocket iniciados (com suporte a upload de arquivos).");
}

void ConnectionManager::setRelayControl(RelayControl* relayCtrl) {
    _relayControl = relayCtrl;
}

// Envia mensagens de texto para a caixa de status da web
void ConnectionManager::sendSystemMessage(const String& message) {
    String payload = "mensagem:" + message;
    _webSocket.broadcastTXT(payload);
}

// Envia o JSON com todos os dados para a web
void ConnectionManager::sendStatus(float temp, bool heaterState, bool lumenState, const String& heaterTimerStr) {
    JsonDocument doc; 
    
    doc["temperature"] = temp;  // Adiciona a temperatura ao JSON
    doc["heater"] = heaterState;    // Adiciona o estado do aquecedor
    doc["lumen"] = lumenState; // Adiciona o estado do lumén

    doc["heaterTimer"] = heaterTimerStr; // Adiciona o timer do aquecedor como string

    String jsonString;
    serializeJson(doc, jsonString);
    
    _webSocket.broadcastTXT(jsonString);
}

// Evento do WebSocket que lida com as mensagens recebidas
void ConnectionManager::_webSocketEvent(uint8_t num, WStype_t type, uint8_t * payload, size_t length) {
    switch(type) {
        case WStype_DISCONNECTED:
            Serial.printf("[%u] Cliente desconectado!\n", num);
            break;
        case WStype_CONNECTED: {
            IPAddress ip = _webSocket.remoteIP(num);
            Serial.printf("[%u] Cliente conectado do IP %d.%d.%d.%d\n", num, ip[0], ip[1], ip[2], ip[3]);
            sendSystemMessage("Bem-vindo ao AquaSmart!");
            // Pede o status assim que o cliente conecta
            if (_relayControl) {
                std::optional<float> tempOpt = _relayControl->getTemperature();
                if (tempOpt.has_value()) {
                    String timerStr = _timeManager->getCountdownString(TimerID::HEATER_SAFETY_TIMER);
                    sendStatus(tempOpt.value(), _relayControl->isHeaterOn(), _relayControl->isLumenOn(), timerStr);
                }
            }
            break;
        }
        case WStype_TEXT: {
            // Verifica se a mensagem é um comando de configuração
            if (strncmp((char*)payload, "UPLOAD_PROGRESS:", 16) == 0) {
                // Extrai o número da porcentagem da mensagem
                int percentage = atoi((const char *)payload + 16);
                
                // Se o DisplayManager estiver disponível, chama a função para desenhar
                if (_displayManager) {
                    _displayManager->drawOtaUpdateScreen(percentage);
                }
                return; // Encerra o processamento aqui
            }
            // Lógica antiga para os botões de toggle
            if (_relayControl) {
                if (strcmp((char *)payload, "TOGGLE_HEATER") == 0) {
                    _relayControl->controlHeater(!_relayControl->isHeaterOn(), TriggerSource::USER);
                } else if (strcmp((char *)payload, "TOGGLE_LUMEN") == 0) {
                    _relayControl->controlLumen(!_relayControl->isLumenOn(), TriggerSource::USER);
                }
            }
            break;
        }

        // CASOS ADICIONADOS PARA REMOVER O AVISO
        case WStype_PING:
            Serial.printf("[%u] Recebeu PING!\n", num);
            break;
        case WStype_PONG:
            Serial.printf("[%u] Recebeu PONG!\n", num);
            break;
            
        // Os outros tipos não precisam de tratamento especial
        case WStype_BIN:
        case WStype_ERROR:			
        case WStype_FRAGMENT_TEXT_START:
        case WStype_FRAGMENT_BIN_START:
        case WStype_FRAGMENT:
        case WStype_FRAGMENT_FIN:
            break;
    }
}

int ConnectionManager::getWifiSignalStrength() const {
if (WiFi.status() == WL_CONNECTED) {
return WiFi.RSSI();
}
return -127; // Valor mínimo para indicar desconectado ou erro
}

// Roda os loops dos servidores
void ConnectionManager::handle() {
    _webSocket.loop();
    _server.handleClient();
    MDNS.update();
}

void ConnectionManager::setTimeManager(TimeManager* timeManager) {
    _timeManager = timeManager;
}

void ConnectionManager::setWeatherManager(WeatherManager* weatherManager) {
    _weatherManager = weatherManager;
}