#include "DisplayManager.h"
#include "Config.h"
#include "ConnectionManager.h"

// Implementação do Construtor
DisplayManager::DisplayManager() : _display(U8G2_R0, U8X8_PIN_NONE, I2C_SCL_PIN, I2C_SDA_PIN) {}

// Implementação do método begin()
void DisplayManager::begin(ConnectionManager* conn) {
    // Inicia a comunicação I2C com os pinos corretos antes de iniciar o display
    Wire.begin(I2C_SDA_PIN, I2C_SCL_PIN);
    _display.begin();
    _display.clear(); // Limpa qualquer lixo inicial

    _connManager = conn;
}

// Implementação do método principal de desenho
void DisplayManager::update(float temperature, bool heaterOn, bool lumenOn, bool wifiConnected, const String& countdownStr) {
    // Verifica se a mensagem temporária expirou
    if (_messageText.length() > 0 && millis() > _messageEndTime) {
        _messageText = ""; // Limpa a mensagem para a próxima renderização
    }

    _display.firstPage();
    do {
        // --- SEÇÃO 1: Barra Superior (até o pixel 16) ---
        // PRIORIDADE 1: Se o timer do aquecedor estiver ativo, MOSTRA O TIMER.
        if (!countdownStr.isEmpty()) {
            _display.setFont(u8g2_font_helvB08_tf);
            _display.setCursor(0, 10);
            
            String timerText = "Timer: " + countdownStr;
            _display.print(timerText);
        }
        // PRIORIDADE 2: Se NÃO houver timer, mostra outras mensagens temporárias.
        else if (_messageText.length() > 0) {
            _display.setFont(u8g2_font_helvB08_tf);
            _display.setCursor(0, 10);
            _display.drawUTF8(0, 10, _messageText.c_str());
        } else {
            // Prioridade 3: Ícone do WiFi, se não houver nada mais importante
            if (wifiConnected) {
                // Obtém a força do sinal Wi-Fi (lógica inalterada)
                int rssi = _connManager->getWifiSignalStrength();
                int numBars = 0;

                if (rssi > -55) {       // Limites ajustados para melhor distribuição
                    numBars = 4;
                } else if (rssi > -68) {
                    numBars = 3;
                } else if (rssi > -80) {
                    numBars = 2;
                } else if (rssi >= -90) { // Inclui sinais mais fracos
                    numBars = 1;
                }

                // --- LÓGICA DE DESENHO OTIMIZADA ---
                
                // Parâmetros visuais das barras para facilitar o ajuste
                const int maxBars = 4;
                const int barWidth = 3;
                const int barSpacing = 1;
                const int baseHeight = 3;      // Altura da barra menor
                const int heightIncrement = 2; // Quanto cada barra cresce em relação à anterior
                const int bottomY = 15;        // Posição Y da base de todas as barras

                // Calcula a posição inicial para alinhar o ícone inteiro à direita
                int totalIconWidth = (maxBars * barWidth) + ((maxBars - 1) * barSpacing);
                int startX = SCREEN_WIDTH - totalIconWidth - 2; // -2 para uma pequena margem

                // Loop para desenhar as 4 barras
                for (int i = 0; i < maxBars; i++) {
                    int currentBarHeight = baseHeight + (i * heightIncrement);
                    int currentX = startX + (i * (barWidth + barSpacing));
                    int topY = bottomY - currentBarHeight;
                    
                    // 1. Desenha a moldura (o contorno vazio) de cada barra
                    _display.drawFrame(currentX, topY, barWidth, currentBarHeight);
                    
                    // 2. Preenche a barra somente se a força do sinal for suficiente
                    // A variável 'i' vai de 0 a 3. Comparamos com 'numBars' (que vai de 1 a 4).
                    if (i < numBars) {
                        _display.drawBox(currentX, topY, barWidth, currentBarHeight);
                    }
                }
            }
        }

        // --- SEÇÃO 2: Área Principal (do pixel 18 para baixo) ---
        if (!_lockMainScreen) {
            _drawMainScreen(temperature, heaterOn, lumenOn);
        }

    } while (_display.nextPage());
}

// Função privada para definir uma mensagem temporária
void DisplayManager::showTemporaryMessage(const String& message, int duration_ms) {
    _messageText = message;
    _messageEndTime = millis() + duration_ms;
}

// Função privada para desenhar a área principal persistente
void DisplayManager::_drawMainScreen(float temperature, bool heaterOn, bool lumenOn) {
    // --- SEÇÃO 2: Área Principal (do pixel 16 para baixo) ---
    
    // 1. Desenha a Temperatura e o "°C" (Lógica Inalterada)
    _display.setFont(u8g2_font_logisoso42_tr);
    _display.setCursor(0, 60);
    String tempStr = String(temperature, 1);
    _display.print(tempStr);

    _display.setFont(u8g2_font_ncenB10_tr); 
    int x_pos_after_number = _display.getCursorX();
    _display.setCursor(x_pos_after_number + 1, 28); 
    _display.print(F("o"));

    _display.setFont(u8g2_font_logisoso22_tr);
    int x_pos_after_degree = _display.getCursorX();
    _display.setCursor(x_pos_after_degree + 1, 40); 
    _display.print(F("C"));
    
    // --- 4. ÍCONES DE STATUS EMPILHADOS NA VERTICAL À DIREITA ---
    
    // Define uma posição X fixa para alinhar todos os ícones à direita
    int icon_x_pos = SCREEN_WIDTH - 25; 

    _display.setFont(u8g2_font_open_iconic_all_2x_t); // Define a fonte de ícones
    
    // Desenha o ícone do aquecedor em uma posição Y específica
    if (heaterOn) {
        _display.drawGlyph(icon_x_pos, 60, 168); // Posição Y = 38
    }
}

// Tela de conexão
void DisplayManager::drawConnectingScreen() {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_open_iconic_www_2x_t);
        _display.drawGlyph(50, 60, 72); // Ícone de conexão

        _display.setFont(u8g2_font_ncenB08_tr);
        _display.drawStr(5, 12, "Conectando ao WiFi...");

        // Mostra o SSID salvo
        String ssid = WiFi.SSID();
        if (ssid.length() > 0) {
            _display.drawUTF8(5, 30, ssid.c_str());
        }
    } while (_display.nextPage());
}

// Tela de falha de conexão
void DisplayManager::drawFailedConnectionScreen() {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_ncenB08_tr);
        _display.drawStr(0, 35, "Falha na conexao!");
        _display.drawStr(0, 55, "Reiniciando...");
    } while (_display.nextPage());
}

// Tela de conexão bem-sucedida
void DisplayManager::drawConnectedScreen(String ipAddress) {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_ncenB08_tr);
        _display.drawStr(0, 16, "Conectado!");
        _display.drawStr(0, 30, "IP:");
        _display.drawStr(0, 55, ipAddress.c_str());
        _display.setFont(u8g2_font_streamline_all_t);
        _display.drawGlyph(80, 40, 525); // Código do ícone de Wi-Fi
        //_display.setFont(u8g2_font_open_iconic_www_2x_t);
        //_display.drawGlyph(80, 40, 78); // Ícone de conexão
    } while (_display.nextPage());
}

// Tela de reset de fábrica
void DisplayManager::drawFactoryResetScreen() {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_ncenB08_tr);
        _display.drawStr(0, 25, "Reset de Fabrica");
        _display.drawStr(0, 45, "Apagando dados...");
        _display.drawStr(0, 60, "Reiniciando...");
    } while (_display.nextPage());
}

// Tela de reinício
void DisplayManager::drawRebootScreen() {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_ncenB10_tr); // Fonte um pouco maior
        _display.drawStr(15, 40, "Reiniciando...");
    } while (_display.nextPage());
}

// Tela de confirmação de reset
void DisplayManager::drawResetConfirmationScreen() {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_helvB08_tf);
        _display.drawStr(15, 10, "Reset de Fabrica?");
        _display.drawStr(0, 24, "[lumen] > Sim");
        _display.drawUTF8(0, 35, "[Heate] > Não");
        _display.drawUTF8(0, 50, "Pressione um botão");
        _display.drawStr(0, 60, "para confirmar.");

        _display.setFont(u8g2_font_streamline_all_t);
        int iconX = SCREEN_WIDTH - 25; // Posição Horizontal do ícone
        int iconY = 40; // Posição Vertical do ícone
        _display.drawGlyph(iconX, iconY, 346); // 346 = símbolo de alerta
    } while (_display.nextPage());
}

// Tela de atualização
void DisplayManager::drawOtaUpdateScreen(int percentage) {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_open_iconic_www_2x_t); // Fonte de ícones
        _display.drawGlyph(15, 22, 76); // Ícone de nuvem

        _display.setFont(u8g2_font_ncenB08_tr);
        _display.drawStr(35, 15, "Atualizando...");
        
        // Desenha a barra de progresso
        _display.drawFrame(10, 30, 104, 12);
        _display.drawBox(12, 32, percentage, 8);

        String progressStr = String(percentage) + "%";
        _display.drawStr(50, 55, progressStr.c_str());

    } while (_display.nextPage());
}

// --- Nova tela de erro OTA ---
void DisplayManager::drawOtaErrorScreen(const String& errorMsg) {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_open_iconic_all_1x_t); 
        _display.drawGlyph(15, 10, 280); // Ícone de alerta (⚠)

        _display.setFont(u8g2_font_ncenB08_tr);
        _display.drawStr(35, 10, "Erro na OTA!");

        // Mensagem dinâmica
        _display.drawStr(10, 35, errorMsg.c_str());

        _display.setFont(u8g2_font_profont12_tr);
        _display.drawStr(10, 55, "Reiniciando...");
    } while (_display.nextPage());
}

// Tela de instruções de configuração do Wi-Fi
void DisplayManager::drawConfigPortalScreen() {
    _display.firstPage();
    do {
        _display.setFont(u8g2_font_helvB08_tf);
        _display.drawUTF8(0, 12, "Configuração Wi-Fi");
        _display.drawStr(0, 30, "1. Conecte-se a rede:");
        _display.drawStr(0, 45, "   AquaSmart-Setup");
        _display.drawStr(0, 60, "2. Abra: 192.168.4.1");

        // Ícone de Wi-Fi no canto superior direito
        _display.setFont(u8g2_font_streamline_all_t);
        int iconX = SCREEN_WIDTH - 22; // Posição Horizontal do ícone
        int iconY = 60; // Posição Vertical do ícone
        _display.drawGlyph(iconX, iconY, 510); // 65 = símbolo Wi-Fi estilizado
    } while (_display.nextPage());
}

