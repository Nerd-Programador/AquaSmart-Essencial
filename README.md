# 💧 AquaSmart Essencial - Sistema de Monitoramento Inteligente de Aquários 🐠

<div style="text-align: center;">
    <img src="img/Banner.png" alt="Aquarium Banner" width="60%"/>
</div>

O **AquaSmart Essencial** é a versão mais recente do nosso projeto open-source de automação e monitoramento de aquários. Desenvolvido para garantir um ambiente aquático seguro e estável, esta versão otimizada utiliza um microcontrolador **ESP8266** (NodeMCU), sensores de temperatura, display OLED e conectividade Wi-Fi. O sistema permite o controle automatizado do aquecedor e a exibição de dados relevantes, assegurando o conforto dos peixes e o controle em tempo real das condições do aquário com maior eficiência e menos componentes.

## 🔎 Visão Geral
Com a evolução das tecnologias de IoT, o AquaSmart Essencial aproveita a flexibilidade do ESP8266 para monitorar e controlar remotamente o aquário. Esta versão foca na otimização de hardware, reduzindo a quantidade de relés e simplificando o modo de operação, ao mesmo tempo em que mantém a capacidade de evitar a sobrecarga do aquecedor e garantir que o ambiente aquático se mantenha dentro dos parâmetros ideais de temperatura. O sistema não apenas desliga automaticamente o aquecedor quando necessário, mas também garante que, após qualquer interrupção de energia ou reinício, o sistema retorne a um estado seguro e funcional.




## ✨ Funcionalidades Principais

- **Monitoramento de Temperatura Avançado**: Utiliza o sensor **DS18B20** para leituras precisas e em tempo real da temperatura da água, essencial para a saúde dos habitantes do aquário.
- **Controle Inteligente do Aquecedor**: Gerencia automaticamente o aquecedor através de um único relé, com um sistema de segurança que o desliga em caso de falha ou superaquecimento, garantindo a estabilidade térmica e a segurança do equipamento.
- **Display OLED Intuitivo**: Exibe informações cruciais como a temperatura atual, o status do aquecedor e o tempo de funcionamento, proporcionando feedback visual imediato.
- **Conectividade Wi-Fi Robusta**: Permite a conexão à rede local para futuras expansões de monitoramento remoto e integração com serviços online, como a obtenção de dados climáticos.
- **Atualizações Over-the-Air (OTA)**: Facilita a manutenção e aprimoramento do sistema, permitindo atualizações de firmware sem a necessidade de conexão física.
- **Gerenciamento de Configurações Persistente**: Utiliza o **LittleFS** para armazenar configurações importantes, como a temperatura alvo e dados de calibração, garantindo que as preferências do usuário sejam mantidas mesmo após reinicializações.
- **Integração com Dados Climáticos**: Obtém informações climáticas externas para auxiliar na tomada de decisões sobre o ambiente do aquário, como a previsão de temperatura ambiente que pode influenciar a temperatura da água.

---




## 🔧 Arquitetura do Sistema

### Componentes Utilizados

- **NodeMCU ESP8266**: Microcontrolador principal, responsável por processar os dados dos sensores e controlar o aquecedor.
- **Sensor DS18B20**: Sensor de temperatura de alta precisão para monitoramento da água.
- **Módulo Relé (1 Canal)**: Controla o aquecedor de forma eficiente e segura, com a redução de relés para otimização do hardware.
- **Display OLED SSD1306**: Exibe as informações do sistema de forma clara e concisa.

### Estrutura de Arquivos

- **`src/main.cpp`**: O arquivo principal que orquestra todas as funcionalidades do sistema, incluindo a leitura de sensores, controle do aquecedor, atualização do display e gerenciamento da conectividade.
- **`src/Config.h`**: Define as configurações globais e pinagens dos componentes.
- **`src/TempSensor.h/.cpp`**: Gerencia a leitura e calibração do sensor de temperatura DS18B20.
- **`src/RelayControl.h/.cpp`**: Implementa a lógica de controle do relé do aquecedor, incluindo funcionalidades de segurança.
- **`src/DisplayManager.h/.cpp`**: Controla a exibição de dados no display OLED, formatando e apresentando as informações de forma amigável.
- **`src/ConnectionManager.h/.cpp`**: Responsável pela gestão da conexão Wi-Fi, incluindo a configuração via portal e a comunicação com o servidor web.
- **`src/TimeManager.h/.cpp`**: Gerencia as funções de tempo, como a obtenção da hora atual via NTP.
- **`src/OtaManager.h/.cpp`**: Habilita as atualizações Over-the-Air (OTA) para facilitar a manutenção do firmware.
- **`src/ButtonManager.h/.cpp`**: Gerencia a interação com botões físicos, se presentes, para controle manual ou navegação.
- **`src/WeatherManager.h/.cpp`**: Integração com APIs de clima para obter informações meteorológicas relevantes.
- **`platformio.ini`**: Arquivo de configuração do PlatformIO, definindo as dependências e o ambiente de compilação do projeto.

---




## 📦 Plataformas e Ferramentas

Este projeto foi desenvolvido com o **[PlatformIO](https://platformio.org/)**, um ecossistema de desenvolvimento embarcado de código aberto, que oferece uma plataforma unificada para o desenvolvimento de projetos IoT. Ele utiliza o microcontrolador **ESP8266 (NodeMCU)** e o sistema de arquivos **[LittleFS](https://arduino-esp8266.readthedocs.io/en/latest/filesystem.html)** para gerenciamento eficiente de dados e configurações.

---

## 📚 Bibliotecas Utilizadas

O AquaSmart Essencial faz uso das seguintes bibliotecas para suas funcionalidades:

### Conectividade e Rede

- **[ESP8266WiFi](https://github.com/esp8266/Arduino/tree/master/libraries/ESP8266WiFi)**: Essencial para gerenciar a conectividade Wi-Fi do ESP8266.
- **[WiFiManager](https://github.com/tzapu/WiFiManager)**: Simplifica a configuração inicial da rede Wi-Fi, criando um portal de configuração quando o dispositivo não consegue se conectar a uma rede conhecida.
- **[WebSockets](https://github.com/Links2004/arduinoWebSockets)**: Utilizada para comunicação em tempo real entre o ESP8266 e a interface web, permitindo a troca de dados de forma eficiente.
- **[NTPClient](https://github.com/arduino-libraries/NTPClient)**: Permite a sincronização da hora do sistema com servidores NTP, garantindo a precisão do tempo para funções como o histórico de temperatura.

### Sensores e Controle

- **[DallasTemperature](https://github.com/milesburton/Arduino-Temperature-Control-Library)**: Biblioteca para interface com o sensor de temperatura DS18B20, facilitando a leitura e conversão dos dados.
- **[ArduinoJson](https://github.com/bblanchon/ArduinoJson)**: Fundamental para a manipulação de dados JSON, utilizada para salvar e carregar configurações do LittleFS e para comunicação com APIs externas (como a de clima).

### Display e Interface

- **[U8g2](https://github.com/olikraus/u8g2)**: Biblioteca gráfica universal para displays OLED e LCD, utilizada para controlar o display SSD1306 e exibir as informações do aquário.

### Sistema e Atualização

- **[LittleFS](https://github.com/earlephilhower/LittleFS)**: Sistema de arquivos otimizado para microcontroladores, usado para armazenar configurações e dados históricos de forma persistente.
- **[Firebase ESP8266 Client](https://github.com/mobizt/Firebase-ESP8266)**: Para integração com o Firebase, permitindo o armazenamento de dados na nuvem e funcionalidades de controle remoto.

---




## 🚀 Como Instalar e Configurar

Para configurar e utilizar o AquaSmart Essencial, siga os passos abaixo:

1.  **Clone o repositório:**
    ```bash
    git clone https://github.com/Nerd-Programador/AquaSmart-Essencial.git
    ```

2.  **Abra o projeto no PlatformIO:**
    Navegue até o diretório `AquaSmart-Essencial` e abra-o com sua IDE preferida que tenha suporte ao PlatformIO (como o VS Code com a extensão PlatformIO).

3.  **Instale as bibliotecas necessárias:**
    O PlatformIO irá detectar automaticamente as bibliotecas listadas no `platformio.ini` e solicitará a instalação. Confirme a instalação para prosseguir.

4.  **Configure as credenciais Wi-Fi (opcional):**
    Se você deseja pré-configurar as credenciais Wi-Fi, edite o arquivo `src/Config.h` e preencha as macros `WIFI_SSID` e `WIFI_PASSWORD` com o nome da sua rede e senha, respectivamente. Caso contrário, o sistema iniciará um portal de configuração Wi-Fi na primeira vez que for ligado.

5.  **Carregue o código no ESP8266:**
    Conecte seu NodeMCU ESP8266 ao computador via USB e utilize a função de upload do PlatformIO para carregar o firmware. No VS Code, você pode usar o ícone de seta para a direita na barra inferior ou o comando `PlatformIO: Upload`.

    ```bash
    pio run --target upload
    ```

---




## 📊 Esquema de Conexão do Hardware

### Aqui está o esquema básico de conexão dos componentes:

- **Sensor DS18B20**: Conectado ao pino `D4` (GPIO2) do ESP8266.
- **Módulo Relé do Aquecedor**: Conectado ao pino `D5` (GPIO14) do ESP8266.
- **Módulo Relé da Iluminação**: Conectado ao pino `D6` (GPIO12) do ESP8266.
- **Display OLED SSD1306**: Conectado via I2C (SDA -> `D2` (GPIO4), SCL -> `D1` (GPIO5)). *Nota: Os pinos I2C podem ser compartilhados com os relés, dependendo da configuração do hardware e da biblioteca U8g2. Verifique a pinagem específica do seu NodeMCU.*

---




## 👨‍💻 Como Usar

Após a instalação e configuração, o AquaSmart Essencial operará da seguinte forma:

1.  **Conexão Wi-Fi**: O ESP8266 tentará se conectar à rede Wi-Fi configurada. Se não encontrar, ele criará um ponto de acesso para que você possa configurar as credenciais via navegador.

2.  **Monitoramento e Controle Automático**: A temperatura da água será monitorada constantemente pelo sensor DS18B20. O aquecedor será ligado ou desligado automaticamente para manter a temperatura dentro dos limites definidos nas configurações.

3.  **Interface Web (Portal Local)**: Você pode acessar o sistema através de um navegador web, digitando o endereço IP do ESP8266 (ou `aquasmart.local` se o mDNS estiver configurado) na barra de endereços. O portal local permite visualizar dados em tempo real, ajustar configurações como a temperatura alvo, e controlar manualmente o aquecedor e a iluminação.

4.  **Display OLED**: O display OLED mostrará as leituras da temperatura atual, o status do aquecedor (ligado/desligado), o tempo de funcionamento do aquecedor e, se configurado, informações climáticas externas.

5.  **Histórico de Temperatura**: O sistema registra o histórico de temperatura a cada hora, armazenando-o no LittleFS. Este histórico pode ser acessado via interface web para análise de tendências.

---




## ⚠️ Problemas Conhecidos

Esta versão do projeto **AquaSmart Essencial** é mais estável e otimizada, mas ainda pode apresentar algumas questões que estão sendo trabalhadas:

- **Reconexão Wi-Fi**: Embora a conectividade Wi-Fi seja robusta, em raras ocasiões, o dispositivo pode ter dificuldades em se reconectar automaticamente após uma queda de energia ou perda de sinal prolongada. Estamos trabalhando para tornar este processo ainda mais resiliente.
- **Sincronização da Interface Web**: Pequenas inconsistências podem ocorrer na sincronização de dados entre o dispositivo e a interface web em tempo real, especialmente em ambientes de rede com alta latência. A maioria das funcionalidades de controle e monitoramento funciona conforme o esperado, mas a equipe está otimizando a comunicação para garantir uma experiência mais fluida.

Se você encontrar outros problemas ou tiver sugestões para melhorias, sinta-se à vontade para [abrir um issue](https://github.com/Nerd-Programador/AquaSmart-Essencial/issues). Estamos sempre buscando maneiras de tornar o sistema mais confiável e eficiente!

---




## 🚀 Próximos Passos e Melhorias

Estamos continuamente aprimorando o AquaSmart Essencial. As próximas etapas e funcionalidades planejadas incluem:

- **Otimização da Comunicação Web**: Foco na melhoria da sincronização entre o dispositivo e a interface web, garantindo que todas as funcionalidades de controle e monitoramento remoto operem de forma instantânea e confiável.
- **Interface de Usuário Aprimorada**: Desenvolvimento de uma interface web mais intuitiva e responsiva, facilitando a configuração e o monitoramento do aquário em diferentes dispositivos.
- **Suporte a Mais Sensores**: Expansão da compatibilidade para incluir outros sensores de qualidade da água (pH, TDS, etc.), oferecendo um monitoramento ainda mais abrangente do ambiente aquático.
- **Alertas e Notificações Personalizáveis**: Implementação de um sistema de alertas que notifique o usuário via aplicativo móvel ou e-mail sobre condições anormais no aquário (temperatura fora da faixa, falha de equipamento, etc.).
- **Análise de Dados Históricos**: Melhorias na visualização e análise dos dados históricos de temperatura e outros parâmetros, permitindo ao usuário identificar tendências e otimizar o manejo do aquário.
- **Integração com Plataformas de IoT**: Exploração de integrações com plataformas de IoT populares para expandir as possibilidades de automação e controle.

---




## 👥 Contribuições

Contribuições são sempre bem-vindas! Se você deseja colaborar com o projeto AquaSmart Essencial, siga os passos abaixo:

1.  **Faça um fork** do repositório para sua conta do GitHub.
2.  **Crie uma nova branch** para suas alterações, utilizando um nome descritivo:
    ```bash
    git checkout -b minha-nova-funcionalidade
    ```
3.  **Realize suas alterações** e faça commits com mensagens claras e concisas.
4.  **Envie suas alterações** para o seu repositório forked:
    ```bash
    git push origin minha-nova-funcionalidade
    ```
5.  **Abra um Pull Request** no repositório original, descrevendo detalhadamente as mudanças propostas e o problema que elas resolvem ou a funcionalidade que adicionam.

---




## 📜 Licença

Este projeto está licenciado sob a [Licença MIT](LICENSE), o que significa que você pode utilizá-lo livremente para fins pessoais e comerciais, desde que mantenha a atribuição original.

---




## 🌐 Referências

- [Documentação do ESP8266](https://www.espressif.com/en/products/socs/esp8266)
- [PlatformIO](https://platformio.org/)
- [LittleFS](https://arduino-esp8266.readthedocs.io/en/latest/filesystem.html)
- [Sensor DS18B20](https://www.maximintegrated.com/en/products/sensors/DS18B20.html)
- [Biblioteca ESP8266WiFi](https://github.com/esp8266/Arduino/tree/master/libraries/ESP8266WiFi)
- [WiFiManager](https://github.com/tzapu/WiFiManager)
- [WebSockets](https://github.com/Links2004/arduinoWebSockets)
- [NTPClient](https://github.com/arduino-libraries/NTPClient)
- [DallasTemperature](https://github.com/milesburton/Arduino-Temperature-Control-Library)
- [ArduinoJson](https://github.com/bblanchon/ArduinoJson)
- [U8g2](https://github.com/olikraus/u8g2)
- [Firebase ESP8266 Client](https://github.com/mobizt/Firebase-ESP8266)



