#include <Arduino.h>
#include <LittleFS.h>
#include <ArduinoJson.h>

#include "Config.h"
#include "TempSensor.h"
#include "RelayControl.h"
#include "DisplayManager.h"
#include "ConnectionManager.h"
#include "TimeManager.h"
#include "OtaManager.h"
#include "ButtonManager.h"
#include "WeatherManager.h"

// --- Instância Global para as Configurações ---
Settings settings;

// --- Variáveis Globais ---
//unsigned long previousMillis = 0;
//unsigned long previousHistoryMillis = 0;
int lastLoggedHour = -1;

// --- Instâncias de Objetos ---
TempSensor        tempSensor(SENSOR_PIN);
RelayControl      relayControl(HEATER_PIN, LUMEN_PIN);
DisplayManager    displayManager;
ButtonManager     buttonManager(&relayControl, &displayManager);
ConnectionManager connManager;
TimeManager       timeManager;
OtaManager        otaManager;
WeatherManager    weatherManager;

// --- Protótipos das Funções ---
void logTemperatureHistory(float temp);
void loadConfiguration();
void saveConfiguration();
void loadDefaultConfiguration();

void setup() {
  Serial.begin(115200);
  delay(100); 
  Serial.println("\n\nIniciando AquaSmart-Essencial...");

  if (!LittleFS.begin()) {
    Serial.println("Falha ao montar o LittleFS.");
  }

  // 1. CARREGAR CONFIGURAÇÕES (VITAL)
  // Esta função agora é a mais importante.
  // Ela DEVE carregar 'settings' com os valores do LittleFS
  // ou, se falhar, carregar com os valores Padrão de fábrica.
  loadConfiguration();

  // 2. INICIAR MÓDULOS ESSENCIAIS (VITAL)
  // Estes módulos não podem depender de Wi-Fi para iniciar.
  displayManager.begin(&connManager);
  buttonManager.begin();
  tempSensor.begin();
  
  // <-- MUDANÇA: 'timeManager' iniciado aqui, fora do bloco 'if'.
  // Ele deve ser capaz de funcionar (para 'millis()'-based timers)
  // mesmo sem uma sincronização NTP.
  timeManager.begin(); 

  // <-- MUDANÇA: 'relayControl' iniciado aqui.
  // Agora ele tem o 'timeManager' e as 'settings' (Padrão ou Custom)
  // e pode começar a trabalhar IMEDIATAMENTE.
  relayControl.begin(&tempSensor, &connManager, &settings, &timeManager, &displayManager);

  // 3. INICIAR MÓDULOS DE CONECTIVIDADE (SEGUNDO PLANO)
  // Injeção de dependências para o connManager
  connManager.setRelayControl(&relayControl);
  connManager.setSettings(&settings);
  connManager.setTimeManager(&timeManager);
  connManager.setWeatherManager(&weatherManager);
  
  // <-- MUDANÇA: O 'if' foi removido.
  // 'connManager.begin()' agora NÃO PODE ser bloqueante.
  // Ele deve apenas iniciar o processo (ex: WiFiManager em modo AP+STA)
  // e o 'connManager.handle()' no loop cuidará do resto.
  connManager.begin(&displayManager);

  // <-- MUDANÇA: 'otaManager' iniciado fora do 'if'.
  // O 'otaManager.handle()' no loop deve verificar o status do Wi-Fi
  // antes de tentar qualquer coisa.
  otaManager.begin(&displayManager);
  
  weatherManager.begin(&settings);

  Serial.println("Setup concluído. O sistema está em execução.");
  // Neste ponto, o relayControl já está monitorando a temperatura
  // usando as configurações Padrão ou Personalizadas.
}

void loop() {
  // 1. Funções de resposta rápida (rodam a cada ciclo)
  
  // <-- MUDANÇA: connManager.handle() agora é responsável por
  // gerenciar o estado do WiFiManager e iniciar os servidores
  // (WebServer, WebSockets) assim que a conexão for estabelecida.
  connManager.handle();
  
  buttonManager.handle();
  otaManager.handle();
  
  // <-- MUDANÇA: timeManager.update() agora também é responsável
  // por tentar sincronizar o NTP periodicamente, SE o Wi-Fi estiver conectado.
  timeManager.update();

  // 2. Bloco de Funções Periódicas (A ROTINA VITAL)
  static unsigned long previousMillis = 0;
  if (millis() - previousMillis >= UPDATE_INTERVAL) {
    previousMillis = millis();

    std::optional<float> tempOptional = tempSensor.getTemperature();

    if (tempOptional.has_value()) {
      float currentTemp = tempOptional.value();

      // Lógica de controle principal (SEMPRE RODA)
      relayControl.updateAuto(currentTemp);

      // Atualização de status
      bool heaterStatus = relayControl.isHeaterOn();
      bool lumenStatus = relayControl.isLumenOn();
      
      // <-- MUDANÇA: Esta variável é a chave para o DisplayManager
      bool isConnected = (WiFi.status() == WL_CONNECTED);

      String countdownStr = "";
      if (timeManager.isCountdownActive(TimerID::HEATER_SAFETY_TIMER)) {
          countdownStr = timeManager.getCountdownString(TimerID::HEATER_SAFETY_TIMER);
      }
      
      // Envia status para a Web (só funciona se houver clientes conectados)
      connManager.sendStatus(currentTemp, heaterStatus, lumenStatus, countdownStr);
      
      // Atualiza o Display
      if (!buttonManager.isResetModeActive()) {
          // <-- MUDANÇA: O DisplayManager agora recebe 'isConnected'.
          // É RESPONSABILIDADE DELE implementar a lógica de 
          // alternar a tela (40s/20s) se 'isConnected' for 'false'.
          displayManager.update(currentTemp, heaterStatus, lumenStatus, isConnected, countdownStr);
      }
      
      // Log de temperatura
      if (timeManager.shouldLogNewHour()) {
          logTemperatureHistory(currentTemp);
      }
    } else {
      // Falha no sensor (Rotina de Segurança)
      connManager.sendSystemMessage("ERRO: Falha na leitura do sensor!");
      relayControl.controlHeater(false, TriggerSource::AUTO); // Desliga aquecedor
      relayControl.controlLumen(false, TriggerSource::AUTO); // Desliga luz
    }
  }

  // 3. Bloco para atualizar dados do Clima (só roda com Wi-Fi e NTP)
  static int lastWeatherUpdateDay = -1;
  static unsigned long lastRetryAttempt = 0;
  const long RETRY_INTERVAL = 60000; 

  // Esta lógica já estava correta, pois checa o Wi-Fi.
  if ((WiFi.status() == WL_CONNECTED) && (timeManager.getEpochTime() > 0)) {
  
    int currentHour = timeManager.getHour();
    time_t now = timeManager.getEpochTime();
    struct tm * timeinfo;
    timeinfo = localtime(&now);
    int currentDay = timeinfo->tm_mday;

    if (currentDay != lastWeatherUpdateDay) {
      if (currentHour == 1 && (millis() - lastRetryAttempt > RETRY_INTERVAL)) {
        Serial.println("[Weather] Tentando atualizar dados de nascer/pôr do sol...");
        if (weatherManager.updateSunriseSunset()) {
          Serial.println("[Weather] ✅ Dados de nascer/pôr do sol atualizados para hoje.");
          lastWeatherUpdateDay = currentDay;
        } else {
          Serial.println("[Weather] ❌ Falha ao atualizar. Tentando novamente em 1 minuto.");
          lastRetryAttempt = millis();
        }
      }
    }
  }
}

// --- Função para registrar histórico de temperatura ---
// Armazena as últimas 10 leituras de temperatura em um arquivo JSON
void logTemperatureHistory(float temp) {
    const char* historyDir = "/json";
    const char* historyFile = "/json/history.json";
    const size_t MAX_FILE_SIZE = 512; // 512 KB

    if (ESP.getFreeHeap() < 4096) {
        //Serial.printf("[History] ❌ Memória baixa (%u bytes), pulando registro.\n", ESP.getFreeHeap());
        return;
    }

    //unsigned long currentTime = timeManager.getLocalEpochTime();
    unsigned long currentTime = timeManager.getEpochTime();
    if (currentTime == 0) {
        //Serial.println("[History] ❌ NTP não sincronizado, ignorando registro.");
        return;
    }
    if (isnan(temp) || temp < -01 || temp > 50) {
        //Serial.println("[History] ❌ Temperatura inválida ignorada.");
        return;
    }

    if (!LittleFS.exists(historyDir)) {
        LittleFS.mkdir(historyDir);
    }

    JsonDocument doc;
    JsonArray array;

    // Lê arquivo existente
    File file = LittleFS.open(historyFile, "r");
    if (file) {
        DeserializationError error = deserializeJson(doc, file);
        if (error) {
            //Serial.printf("[History] ⚠️ Arquivo corrompido (%s), recriando.\n", error.c_str());
            doc.clear();
        }
        file.close();
    }

    array = doc.as<JsonArray>();
    if (array.isNull()) {
        array = doc.to<JsonArray>();
    }

    // 🔹 Limita o tamanho do arquivo a 1KB
    while (LittleFS.exists(historyFile) && LittleFS.open(historyFile, "r").size() >= MAX_FILE_SIZE && array.size() > 0) {
        array.remove(0); // Remove o mais antigo
    }

    // Adiciona novo ponto
    JsonObject newPoint = array.add<JsonObject>();
    if (newPoint.isNull()) {
        //Serial.println("[History] ❌ Falha ao criar novo ponto.");
        return;
    }
    newPoint["time"] = currentTime;
    newPoint["temp"] = temp;

    // Salva no arquivo
    File writeFile = LittleFS.open(historyFile, "w");
    if (!writeFile) {
        //Serial.println("[History] ❌ Falha ao abrir para escrita.");
        return;
    }
    //size_t bytesWritten = serializeJson(doc, writeFile);
    writeFile.close();

    //Serial.printf("[History] ✅ %.1f°C salva (%u bytes)\n", temp, bytesWritten);
}

// --- Implementação das Funções de Configuração ---
void loadConfiguration() {
  if (LittleFS.exists("/json/config.json")) {
    File configFile = LittleFS.open("/json/config.json", "r");
    if (configFile) {
      //Serial.println("Lendo config.json...");
      JsonDocument doc;
      DeserializationError error = deserializeJson(doc, configFile);
      if (error) {
        //Serial.println("Falha ao ler o arquivo, usando padrões.");
      } else {
        // Carregando valores com verificação para todos os campos String
        if (!doc["profile"].isNull()) settings.profile = doc["profile"].as<String>();
        
        // Carrega os dados de temperatura salvos
        settings.temperature.min = doc["temperature"]["min"] | settings.temperature.min;
        settings.temperature.ideal = doc["temperature"]["ideal"] | settings.temperature.ideal;
        settings.temperature.max = doc["temperature"]["max"] | settings.temperature.max;

        // Carrega os dados do heater salvos
        if (!doc["heater"]["mode"].isNull()) settings.heater.mode = doc["heater"]["mode"].as<String>();


        // Carrega os dados de iluminação salvos
        if (!doc["lighting"]["mode"].isNull()) settings.lighting.mode = doc["lighting"]["mode"].as<String>();
        settings.lighting.on_hour = doc["lighting"]["on_hour"] | settings.lighting.on_hour;
        settings.lighting.on_minute = doc["lighting"]["on_minute"] | settings.lighting.on_minute;
        settings.lighting.off_hour = doc["lighting"]["off_hour"] | settings.lighting.off_hour;
        settings.lighting.off_minute = doc["lighting"]["off_minute"] | settings.lighting.off_minute;

        // Carrega os dados de cidade e estado salvos
        if (!doc["lighting"]["city"].isNull()) {
          settings.lighting.city = doc["lighting"]["city"].as<String>();
        }
        if (!doc["lighting"]["state"].isNull()) {
          settings.lighting.state = doc["lighting"]["state"].as<String>();
        }

        settings.lighting.latitude = doc["lighting"]["latitude"] | settings.lighting.latitude;
        settings.lighting.longitude = doc["lighting"]["longitude"] | settings.lighting.longitude;

        // Carrega os dados de alertas
        settings.alerts.on_temperature = doc["alerts"]["on_temperature"] | settings.alerts.on_temperature;
        settings.alerts.on_equipment = doc["alerts"]["on_equipment"] | settings.alerts.on_equipment;
        if (!doc["alerts"]["email"].isNull()) settings.alerts.email = doc["alerts"]["email"].as<String>();
        
        // Carrega os dados do clima salvos
        if (!doc["weather"].isNull()) {
            settings.weather.sunrise = doc["weather"]["sunrise"] | 0;
            settings.weather.sunset = doc["weather"]["sunset"] | 0;
        }

        //Serial.println("Configuração personalizada carregada.");
      }
      configFile.close();
    }
  } else {
    //Serial.println("config.json não encontrado. Criando e salvando padrão...");
    saveConfiguration();
  }
}

// Função para salvar as configurações no arquivo JSON
void saveConfiguration() {
  const char* configDir = "/json";
  if (!LittleFS.exists(configDir)) {
      if (LittleFS.mkdir(configDir)) {
          //Serial.println("Diretório '/json' criado com sucesso.");
      } else {
          //Serial.println("Falha ao criar o diretório '/json'.");
          return;
      }
  }

  File configFile = LittleFS.open("/json/config.json", "w");
  if (!configFile) {
    //Serial.println("Falha ao criar o arquivo de configuração para escrita.");
    return;
  }

  JsonDocument doc;
  doc["profile"] = settings.profile;

  // --- SEÇÃO DE TEMPERATURA ---
  doc["temperature"]["min"] = settings.temperature.min;
  doc["temperature"]["ideal"] = settings.temperature.ideal;
  doc["temperature"]["max"] = settings.temperature.max;

  // --- SEÇÃO DO HEATER ---
  doc["heater"]["mode"] = settings.heater.mode;
  doc["heater"]["on_hour"] = settings.heater.on_hour;
  doc["heater"]["on_minute"] = settings.heater.on_minute;
  doc["heater"]["off_hour"] = settings.heater.off_hour;
  doc["heater"]["off_minute"] = settings.heater.off_minute;

  // --- SEÇÃO DE ILUMINAÇÃO ---
  // Use a mesma sintaxe direta. Não crie uma variável 'lighting' separada.
  doc["lighting"]["mode"] = settings.lighting.mode;
  doc["lighting"]["on_hour"] = settings.lighting.on_hour;
  doc["lighting"]["on_minute"] = settings.lighting.on_minute;
  doc["lighting"]["off_hour"] = settings.lighting.off_hour;
  doc["lighting"]["off_minute"] = settings.lighting.off_minute;
  doc["lighting"]["city"] = settings.lighting.city;
  doc["lighting"]["state"] = settings.lighting.state;
  doc["lighting"]["latitude"] = settings.lighting.latitude;
  doc["lighting"]["longitude"] = settings.lighting.longitude;

  // --- SEÇÃO DE CLIMA ---
  // Use a mesma sintaxe direta. Não crie uma variável 'weather' separada.
  doc["weather"]["sunrise"] = settings.weather.sunrise;
  doc["weather"]["sunset"] = settings.weather.sunset;

  // --- SEÇÃO DE ALERTAS ---
  doc["alerts"]["on_temperature"] = settings.alerts.on_temperature;
  doc["alerts"]["on_equipment"] = settings.alerts.on_equipment;
  doc["alerts"]["email"] = settings.alerts.email;

/*
  if (serializeJson(doc, configFile) == 0) {
    Serial.println("Falha ao escrever no arquivo de configuração.");
  } else {
    Serial.println("Configuração salva com sucesso.");
  }
*/
  configFile.close();
}

// Função para carregar as configurações padrão
void loadDefaultConfiguration() {
    // Aqui você define os valores padrão para cada campo da sua struct 'settings'
    // Estes devem ser os mesmos valores que você definiu em Config.h como padrão.
    settings.profile = "custom";

    settings.temperature.min = 22.0;
    settings.temperature.ideal = 25.0;
    settings.temperature.max = 28.0;

    settings.heater.mode = "auto";

    settings.lighting.mode = "sunrise";
    settings.lighting.on_hour = 07;
    settings.lighting.on_minute = 0;
    settings.lighting.off_hour = 20;
    settings.lighting.off_minute = 0;
    settings.lighting.city = "Sao Paulo"; // Valor padrão
    settings.lighting.state = "SP";       // Valor padrão
    settings.lighting.latitude = -23.55;  // Padrão para SP
    settings.lighting.longitude = -46.63; // Padrão para SP

    settings.alerts.on_temperature = true;
    settings.alerts.on_equipment = true;
    settings.alerts.email = "";

    // WeatherSettings não tem valores padrão que o usuário altera,
    // apenas a API key (que vem de Credentials.h) e os timestamps.
    // settings.weather.api_key = OPENWEATHERMAP_API_KEY; // Já é default
    settings.weather.sunrise = 0;
    settings.weather.sunset = 0;

    //Serial.println("[Config] Configuracoes padrao carregadas na memoria.");
}
