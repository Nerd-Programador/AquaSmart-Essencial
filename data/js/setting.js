
// AquaSmart Settings - v2.0 com Comunicação Real (GET/POST)
class AquaSmartSettings {
    constructor() {
        this.settings = {}; // Inicia vazio, será preenchido pelo ESP
        this.currentStatus = {
            temperature: "--",
            heaterOn: false,
            lightOn: false
        };

        this.elements = {}; // Objeto para guardar os elementos do DOM
        this.socket = null; // Objeto para o WebSocket

        this.weatherUpdateInterval = null; // Para controlar o setInterval
        this.init(); // Inicia tudo
    }

    async init() {
        this.mapDOMElements();  // mapeia todos os elementos do DOM

        // popula os estados e prepara evento de troca de UF
        populateStates(this.elements.stateSelect, this.elements.citySelect);
        this.elements.stateSelect.addEventListener('change', () => {
            populateCities(this.elements.stateSelect.value, this.elements.citySelect);
        });

        // 🔹 evento para pegar lat/lon assim que escolher a cidade
        this.elements.citySelect.addEventListener('change', () => {
            const selectedOption = this.elements.citySelect.selectedOptions[0];
            if (selectedOption) {
                const lat = parseFloat(selectedOption.dataset.lat);
                const lon = parseFloat(selectedOption.dataset.lon);
                this.settings.lighting.latitude = lat;
                this.settings.lighting.longitude = lon;
            }
        });

        this.connectWebSocket();
        await this.loadSettingsFromServer(); // depois disso o populateForm() já preenche a cidade e estado
        this.bindEvents();
        this.updateVisualElements();
        this.setupSectionToggles();

        this.updateUptime();
        setInterval(() => this.updateUptime(), 10000);
        this.startWeatherUpdates();
    }

    // Atualiza a exibição do nascer e pôr do sol
    async updateWeatherDisplay() {
        try {
            const response = await fetch('/weather_data');
            if (!response.ok) return;

            const data = await response.json();

            // Verifica se os dados recebidos são válidos (maior que zero)
            if (data.sunrise > 0) {
                const sunriseDate = new Date(data.sunrise * 1000);
                this.elements.sunriseTime.value = sunriseDate.toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit' });

                // Se já temos o nascer do sol, podemos parar de verificar
                if (data.sunset > 0) {
                    clearInterval(this.weatherUpdateInterval);
                }
            }
            if (data.sunset > 0) {
                const sunsetDate = new Date(data.sunset * 1000);
                this.elements.sunsetTime.value = sunsetDate.toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit' });
            }

        } catch (error) {
            console.error("Erro ao buscar dados do clima:", error);
            clearInterval(this.weatherUpdateInterval); // Para em caso de erro
        }
    }

    // Inicia atualizações periódicas do clima
    startWeatherUpdates() {
        // Limpa qualquer intervalo anterior para segurança
        clearInterval(this.weatherUpdateInterval);
        // Chama a função a cada 5 segundos
        this.weatherUpdateInterval = setInterval(() => this.updateWeatherDisplay(), 5000);
    }

    // Atualiza o uptime do servidor
    updateUptime() {
        const uptimeStatusSpan = document.getElementById('uptimeStatus');
        if (!uptimeStatusSpan) return;

        fetch('/uptime')
            .then(response => {
                if (!response.ok) throw new Error('Falha ao buscar uptime');
                return response.json();
            })
            .then(data => {
                if (data.uptime) {
                    uptimeStatusSpan.textContent = data.uptime;
                }
            })
            .catch(error => {
                uptimeStatusSpan.textContent = "Erro";
                console.error("Erro ao atualizar uptime:", error);
            });
    }

    // Conecta ao WebSocket do ESP
    connectWebSocket() {
        this.socket = new WebSocket(`ws://${window.location.hostname}:81/`);
        this.socket.onopen = () => console.log("WebSocket (Settings) Conectado.");
        this.socket.onmessage = (event) => this.handleWebSocketMessage(event);
        this.socket.onclose = () => setTimeout(() => this.connectWebSocket(), 3000);
    }

    // Lida com mensagens recebidas do WebSocket
    handleWebSocketMessage(event) {
        try {
            const data = JSON.parse(event.data);
            if (data.temperature !== undefined) {
                this.currentStatus = { temperature: data.temperature, heaterOn: data.heater, lightOn: data.lumen };
                this.updateStatusBar();
            }
        } catch (e) {
            if (event.data.startsWith("mensagem:")) {
                this.showToast(event.data.replace("mensagem:", "").trim(), 'info');
            }
        }
    }

    // Envia comandos para o ESP via WebSocket
    sendCommand(command) {
        if (this.socket && this.socket.readyState === WebSocket.OPEN) {
            this.socket.send(command);
        } else {
            this.showToast('Erro: Não conectado ao dispositivo.', 'error');
        }
    }

    // Restaura as configurações padrão
    async resetToDefaults() { // Tornar a função assíncrona
        if (confirm('Tem certeza que deseja restaurar as configurações padrão? Isso apagará todas as suas personalizações.')) {
            try {
                // Envia uma requisição POST para a nova rota no ESP
                const response = await fetch('/reset_settings', {
                    method: 'POST',
                    headers: { 'Content-Type': 'application/json' } // Pode ser text/plain também, já que não enviamos corpo
                });

                if (!response.ok) {
                    throw new Error(`Erro do servidor: ${response.statusText}`);
                }

                // Após o reset no ESP, recarrega as configurações do servidor
                // para que a UI reflita os novos valores padrão.
                await this.loadSettingsFromServer();
                this.showToast('Configurações restauradas para o padrão!', 'info');

            } catch (error) {
                console.error('Falha ao restaurar configurações:', error);
                this.showToast('Erro ao restaurar. Verifique a conexão.', 'error');
            }
        }
    }

    // Carrega as configurações do ESP via HTTP
    async loadSettingsFromServer() {
        try {
            const response = await fetch('/json/config.json');
            if (!response.ok) throw new Error('Falha ao buscar config.json');

            const configData = await response.json();

            // Converte os horários do C++ para o formato HH:mm do HTML
            configData.lighting.scheduleOn = `${String(configData.lighting.on_hour).padStart(2, '0')}:${String(configData.lighting.on_minute).padStart(2, '0')}`;
            configData.lighting.scheduleOff = `${String(configData.lighting.off_hour).padStart(2, '0')}:${String(configData.lighting.off_minute).padStart(2, '0')}`;

            this.settings = configData;
            this.populateForm();

        } catch (error) {
            console.error("Erro ao carregar configurações:", error);
            this.showToast('Não foi possível carregar as configurações do dispositivo.', 'error');
        }
    }

    // Salva as configurações no ESP via HTTP
    async saveSettings() {
        // Coleta os dados do formulário
        const newSettings = {
            profile: this.elements.profileSelect.value,
            temperature: {
                min: parseFloat(this.elements.tempMin.value),
                ideal: parseFloat(this.elements.tempIdeal.value),
                max: parseFloat(this.elements.tempMax.value)
            },
            heater: {
                mode: this.elements.heaterMode.value,
                scheduleOn: this.elements.heaterOnTime.value,
                scheduleOff: this.elements.heaterOffTime.value
            },
            lighting: {
                mode: this.elements.lightMode.value,
                // Converte os horários do HTML para o formato C++ (horas e minutos)
                scheduleOn: this.elements.lightOn.value,
                scheduleOff: this.elements.lightOff.value,
                // Adiciona a cidade e o estado ao objeto enviado
                latitude: parseFloat(this.elements.citySelect.selectedOptions[0].dataset.lat),
                longitude: parseFloat(this.elements.citySelect.selectedOptions[0].dataset.lon)
            },
            alerts: {
                on_temperature: this.elements.alertTemp.checked,
                on_equipment: this.elements.alertEquipment.checked,
                email: this.elements.notificationEmail.value
            }
        };

        this.elements.saveBtn.innerHTML = '<div class="loading"></div> Salvando...';
        this.elements.saveBtn.disabled = true;

        try {
            const response = await fetch('/settings', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify(newSettings)
            });

            if (!response.ok) throw new Error(`Erro do servidor: ${response.statusText}`);

            this.showToast('Configurações salvas com sucesso!', 'success');
            // Atualiza o estado local com os dados que acabaram de ser salvos
            this.loadSettingsFromServer();

        } catch (error) {
            console.error('Falha ao salvar configurações:', error);
            this.showToast('Erro ao salvar. Verifique a conexão.', 'error');
        } finally {
            this.elements.saveBtn.innerHTML = '<svg width="16" height="16" viewBox="0 0 24 24"><polyline points="20,6 9,17 4,12"/></svg> Salvar Configurações';
            this.elements.saveBtn.disabled = false;
        }
    }

    exportSettings() {
        // Cria um link temporário
        const link = document.createElement('a');
        // Aponta o link para a nova rota de download no ESP
        link.href = '/download_config';
        // Define o nome do arquivo que será baixado
        link.download = 'aquasmart_config.json';
        // Simula um clique no link para iniciar o download
        document.body.appendChild(link); // Necessário para Firefox
        link.click();
        document.body.removeChild(link); // Remove o link após o clique

        this.showToast('Configurações exportadas com sucesso!', 'success');
    }

    // --- MÉTODOS AUXILIARES DA UI (A MAIORIA JÁ EXISTE NO SEU CÓDIGO) ---

    // Mapeamento dos elementos do DOM
    mapDOMElements() {
        this.elements.saveBtn = document.getElementById('saveBtn');
        this.elements.profileSelect = document.getElementById('profileSelect');

        // Temperature inputs
        this.elements.tempMin = document.getElementById('tempMin');
        this.elements.tempIdeal = document.getElementById('tempIdeal');
        this.elements.tempMax = document.getElementById('tempMax');

        // Heater controls
        this.elements.heaterMode = document.getElementById('heaterMode');
        this.elements.heaterScheduleGroup = document.getElementById('heaterScheduleGroup');
        this.elements.heaterOnTime = document.getElementById('heaterOnTime');
        this.elements.heaterOffTime = document.getElementById('heaterOffTime');

        // Light controls
        this.elements.lightMode = document.getElementById('lightMode');
        this.elements.lightOn = document.getElementById('lightOn');
        this.elements.lightOff = document.getElementById('lightOff');
        this.elements.lightScheduleGroup = document.getElementById('lightScheduleGroup');
        this.elements.sunriseLocationGroup = document.getElementById('sunriseLocationGroup');
        this.elements.stateSelect = document.getElementById('stateSelect');
        this.elements.citySelect = document.getElementById('citySelect');
        this.elements.sunriseTime = document.getElementById('sunriseTime');
        this.elements.sunsetTime = document.getElementById('sunsetTime');

        // Alert controls
        this.elements.alertTemp = document.getElementById('alertTemp');
        this.elements.alertEquipment = document.getElementById('alertEquipment');
        this.elements.notificationEmail = document.getElementById('notificationEmail');

        // Adicione outros elementos conforme necessário
    }

    // Vincula eventos aos elementos do DOM
    bindEvents() {
        // Form submission
        document.getElementById('settingsForm').addEventListener('submit', (e) => {
            e.preventDefault();
            this.saveSettings();
        });

        // Profile selection
        document.getElementById('profileSelect').addEventListener('change', (e) => {
            this.loadProfile(e.target.value);
        });

        // Temperature inputs
        ['tempMin', 'tempIdeal', 'tempMax'].forEach(id => {
            document.getElementById(id).addEventListener('input', () => {
                this.validateTemperature();
                this.updateTempRangeVisual();
            });
        });

        // Heater mode
        document.getElementById('heaterMode').addEventListener('change', (e) => {
            this.toggleHeaterControls(e.target.value);
        });

        // Light mode
        document.getElementById('lightMode').addEventListener('change', (e) => {
            this.toggleLightControls(e.target.value);
        });

        // Light schedule
        ['lightOn', 'lightOff'].forEach(id => {
            document.getElementById(id).addEventListener('change', () => {
                this.updateLightTimeline();
            });
        });

        // Manual controls
        document.getElementById('heaterOnBtn').addEventListener('click', () => {
            this.controlHeater(true);
        });

        document.getElementById('heaterOffBtn').addEventListener('click', () => {
            this.controlHeater(false);
        });

        document.getElementById('lightOnBtn').addEventListener('click', () => {
            this.controlLight(true);
        });

        document.getElementById('lightOffBtn').addEventListener('click', () => {
            this.controlLight(false);
        });


        // Action buttons
        document.getElementById('resetBtn').addEventListener('click', () => {
            this.resetToDefaults();
        });

        document.getElementById('exportBtn').addEventListener('click', () => {
            this.exportSettings();
        });

        // Header buttons
        document.getElementById('profileBtn').addEventListener('click', () => {
            this.showProfileModal();
        });

        document.getElementById('saveAllBtn').addEventListener('click', () => {
            this.saveSettings();
        });

        // Modal controls
        const modal = document.getElementById('profileModal');
        const closeBtn = modal.querySelector('.modal-close');

        closeBtn.addEventListener('click', () => {
            this.hideModal();
        });

        modal.addEventListener('click', (e) => {
            if (e.target === modal) {
                this.hideModal();
            }
        });

        // Keyboard shortcuts
        document.addEventListener('keydown', (e) => {
            if (e.ctrlKey || e.metaKey) {
                switch (e.key) {
                    case 's':
                        e.preventDefault();
                        this.saveSettings();
                        break;
                    case 'r':
                        e.preventDefault();
                        this.resetToDefaults();
                        break;
                }
            }
            if (e.key === 'Escape') {
                this.hideModal();
            }
        });
    }

    // Exibe um modal para seleção de perfil
    toggleHeaterControls(mode) {
        // Mostra o grupo de agendamento do aquecedor APENAS se o modo for 'schedule'
        this.elements.heaterScheduleGroup.style.display = mode === 'schedule' ? 'block' : 'none';
    }

    // Alterna os controles do aquecedor com base no modo selecionado
    toggleLightControls(mode) {
        this.elements.lightScheduleGroup.style.display = mode === 'schedule' ? 'block' : 'none';
        this.elements.sunriseLocationGroup.style.display = mode === 'sunrise' ? 'block' : 'none';
    }

    // Configura os toggles de seção
    setupSectionToggles() {
        document.querySelectorAll('.section-header').forEach(header => {
            const section = header.parentElement;
            const toggle = header.querySelector('.section-toggle svg');

            // Inicializar todas as seções como recolhidas
            section.classList.remove('expanded');
            toggle.style.transform = 'rotate(-90deg)';

            header.addEventListener('click', () => {
                const content = section.querySelector('.section-content');

                // Toggle da classe expanded
                section.classList.toggle('expanded');

                // Atualizar ícone
                const isExpanded = section.classList.contains('expanded');
                toggle.style.transform = isExpanded ? 'rotate(0deg)' : 'rotate(-90deg)';
            });
        });
    }

    // Configura a validação em tempo real dos campos do formulário
    setupValidation() {
        // Real-time validation for all inputs
        document.querySelectorAll('.form-input').forEach(input => {
            input.addEventListener('blur', () => {
                this.validateField(input);
            });

            input.addEventListener('input', () => {
                this.clearFieldError(input);
            });
        });
    }

    // Valida um campo específico
    validateField(input) {
        const value = input.value;
        const id = input.id;
        let isValid = true;
        let errorMessage = '';

        switch (id) {
            case 'tempMin':
            case 'tempIdeal':
            case 'tempMax':
                if (value < 15 || value > 35) {
                    isValid = false;
                    errorMessage = 'Temperatura deve estar entre 15°C e 35°C';
                }
                break;
            case 'notificationEmail':
                if (value && !this.isValidEmail(value)) {
                    isValid = false;
                    errorMessage = 'Email inválido';
                }
                break;
        }

        this.showFieldError(input, isValid ? '' : errorMessage);
        return isValid;
    }

    // Mostra ou esconde mensagens de erro nos campos
    showFieldError(input, message) {
        const errorElement = document.getElementById(input.id + 'Error');
        if (errorElement) {
            errorElement.textContent = message;
            errorElement.classList.toggle('show', !!message);
        }
        input.classList.toggle('error', !!message);
    }

    // Limpa a mensagem de erro de um campo
    clearFieldError(input) {
        this.showFieldError(input, '');
    }

    // Valida os campos de temperatura
    validateTemperature() {
        const min = parseFloat(document.getElementById('tempMin').value);
        const ideal = parseFloat(document.getElementById('tempIdeal').value);
        const max = parseFloat(document.getElementById('tempMax').value);

        let isValid = true;

        if (min >= ideal) {
            this.showFieldError(document.getElementById('tempMin'), 'Mínima deve ser menor que a ideal');
            isValid = false;
        }

        if (ideal >= max) {
            this.showFieldError(document.getElementById('tempIdeal'), 'Ideal deve ser menor que a máxima');
            isValid = false;
        }

        if (max <= ideal) {
            this.showFieldError(document.getElementById('tempMax'), 'Máxima deve ser maior que a ideal');
            isValid = false;
        }

        return isValid;
    }

    // Verifica se o email é válido
    isValidEmail(email) {
        const emailRegex = /^[^\s@]+@[^\s@]+\.[^\s@]+$/;
        return emailRegex.test(email);
    }

    // Alterna os controles do aquecedor com base no modo selecionado
    toggleLightControls(mode) {
        this.elements.lightScheduleGroup.style.display = mode === 'schedule' ? 'block' : 'none';
        this.elements.sunriseLocationGroup.style.display = mode === 'sunrise' ? 'block' : 'none';
    }

    // Alterna os controles do aquecedor com base no modo selecionado
    updateTempRangeVisual() {
        const min = parseFloat(document.getElementById('tempMin').value) || 0;
        const ideal = parseFloat(document.getElementById('tempIdeal').value) || 0;
        const max = parseFloat(document.getElementById('tempMax').value) || 0;

        // Update markers
        document.getElementById('tempMinMarker').textContent = min + '°C';
        document.getElementById('tempIdealMarker').textContent = ideal + '°C';
        document.getElementById('tempMaxMarker').textContent = max + '°C';

        // Update range bar
        const range = max - min;
        const idealPosition = range > 0 ? ((ideal - min) / range) * 100 : 50;
        const rangeElement = document.getElementById('tempRange');

        if (rangeElement) {
            rangeElement.style.width = '100%';
            rangeElement.style.background = `linear-gradient(90deg, 
                var(--primary-600) 0%, 
                var(--primary-400) ${idealPosition}%, 
                var(--primary-600) 100%)`;
        }
    }

    // Atualiza a linha do tempo da iluminação
    updateLightTimeline() {
        const onTime = document.getElementById('lightOn').value;
        const offTime = document.getElementById('lightOff').value;

        if (!onTime || !offTime) return;

        const onMinutes = this.timeToMinutes(onTime);
        const offMinutes = this.timeToMinutes(offTime);

        const startPercent = (onMinutes / 1440) * 100;
        const duration = offMinutes > onMinutes ?
            offMinutes - onMinutes :
            (1440 - onMinutes) + offMinutes;
        const widthPercent = (duration / 1440) * 100;

        const timelineActive = document.getElementById('lightTimelineActive');
        if (timelineActive) {
            timelineActive.style.left = startPercent + '%';
            timelineActive.style.width = widthPercent + '%';
        }
    }

    // Converte um horário em minutos
    timeToMinutes(timeString) {
        const [hours, minutes] = timeString.split(':').map(Number);
        return hours * 60 + minutes;
    }

    // Atualiza os elementos visuais da página
    updateVisualElements() {
        this.updateTempRangeVisual();
        this.updateLightTimeline();
    }

    // Controla o estado do aquecedor
    controlHeater(turnOn) {
        this.sendCommand('TOGGLE_HEATER');
    }
    
    // Controla o estado da iluminação
    controlLight(turnOn) {
        this.sendCommand('TOGGLE_LUMEN');
    }

    // Preenche o formulário com as configurações atuais
    populateForm() {
        // Temperature
        document.getElementById('tempMin').value = this.settings.temperature.min;
        document.getElementById('tempIdeal').value = this.settings.temperature.ideal;
        document.getElementById('tempMax').value = this.settings.temperature.max;

        // Heater
        document.getElementById('heaterMode').value = this.settings.heater.mode;
        // Converte os horários do C++ para o formato HH:mm do HTML
        if (this.settings.heater.on_hour !== undefined) {
            const onTime = `${String(this.settings.heater.on_hour).padStart(2, '0')}:${String(this.settings.heater.on_minute).padStart(2, '0')}`;
            this.elements.heaterOnTime.value = onTime;
        }
        if (this.settings.heater.off_hour !== undefined) {
            const offTime = `${String(this.settings.heater.off_hour).padStart(2, '0')}:${String(this.settings.heater.off_minute).padStart(2, '0')}`;
            this.elements.heaterOffTime.value = offTime;
        }

        // Lighting
        document.getElementById('lightMode').value = this.settings.lighting.mode;
        document.getElementById('lightOn').value = this.settings.lighting.scheduleOn;
        document.getElementById('lightOff').value = this.settings.lighting.scheduleOff;

        // Preenche os campos de cidade e estado com os valores vindos do ESP
        if (this.settings.lighting.latitude && this.settings.lighting.longitude) {
            // Chama função no listFromCity.js que seleciona automaticamente
            selectCityByCoordinates(
                this.settings.lighting.latitude,
                this.settings.lighting.longitude
            );
        }

        // Converte os timestamps (em segundos) para horários formatados
        if (this.settings.weather && this.settings.weather.sunrise > 0) {
            const sunriseDate = new Date(this.settings.weather.sunrise * 1000);
            this.elements.sunriseTime.value = sunriseDate.toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit' });
        } else {
            this.elements.sunriseTime.value = 'Aguardando...';
        }

        if (this.settings.weather && this.settings.weather.sunset > 0) {
            const sunsetDate = new Date(this.settings.weather.sunset * 1000);
            this.elements.sunsetTime.value = sunsetDate.toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit' });
        } else {
            this.elements.sunsetTime.value = 'Aguardando...';
        }

        // Alerts
        document.getElementById('alertTemp').checked = this.settings.alerts.temperature;
        document.getElementById('alertEquipment').checked = this.settings.alerts.equipment;
        document.getElementById('alertMaintenance').checked = this.settings.alerts.maintenance;
        document.getElementById('notificationEmail').value = this.settings.alerts.email;

        // Profile
        document.getElementById('profileSelect').value = this.settings.profile;

        // Update dependent controls
        this.toggleLightControls(this.settings.lighting.mode);
        this.toggleHeaterControls(this.settings.heater.mode);
    }

    // Exporta as configurações para um arquivo JSON
    exportSettings() {
        const dataStr = JSON.stringify(this.settings, null, 2);
        const dataBlob = new Blob([dataStr], { type: 'application/json' });
        const url = URL.createObjectURL(dataBlob);

        const link = document.createElement('a');
        link.href = url;
        link.download = 'aquasmart-config.json';
        link.click();

        URL.revokeObjectURL(url);
        this.showToast('Configurações exportadas com sucesso!', 'success');
    }

    // Atualiza a interface do usuário com os dados atuais
    updateUI() {
        this.populateForm();
        this.updateStatusBar();
        this.updateVisualElements();
    }

    // Atualiza a barra de status com os dados atuais
    updateStatusBar() {
        document.getElementById('currentTemp').textContent = `${this.currentStatus.temperature?.toFixed(1) || '--'}°C`;

        const heaterStatus = document.getElementById('heaterStatus');
        heaterStatus.textContent = this.currentStatus.heaterOn ? 'Ligado' : 'Desligado';
        heaterStatus.className = this.currentStatus.heaterOn ? 'status-value status-active' : 'status-value';

        const lightStatus = document.getElementById('lightStatus');
        lightStatus.textContent = this.currentStatus.lightOn ? 'Ligada' : 'Desligada';
        lightStatus.className = this.currentStatus.lightOn ? 'status-value status-active' : 'status-value';
    }

    // Inicia atualizações de status em tempo real
    startStatusUpdates() {
        // Simulate real-time updates
        setInterval(() => {
            // Simulate temperature fluctuation
            const variation = (Math.random() - 0.5) * 0.2;
            this.currentStatus.temperature = Math.round((this.currentStatus.temperature + variation) * 10) / 10;

            // Keep temperature within reasonable bounds
            this.currentStatus.temperature = Math.max(20, Math.min(30, this.currentStatus.temperature));

            this.updateStatusBar();
        }, 5000);
    }

    // Abre o modal de perfil
    showProfileModal() {
        const modal = document.getElementById('profileModal');
        modal.classList.add('show');
    }

    // Fecha o modal de perfil
    hideModal() {
        const modal = document.getElementById('profileModal');
        modal.classList.remove('show');
    }

    // Exibe uma mensagem de toast
    showToast(message, type = 'info') {
        const toast = document.getElementById('toast');
        const messageEl = toast.querySelector('.toast-message');

        messageEl.textContent = message;
        toast.className = `toast ${type} show`;

        setTimeout(() => {
            toast.classList.remove('show');
        }, 3000);
    }
}

// Service Worker registration for offline support
if ('serviceWorker' in navigator) {
    window.addEventListener('load', () => {
        navigator.serviceWorker.register('/sw.js')
            .then(registration => {
                console.log('SW registered: ', registration);
            })
            .catch(registrationError => {
                console.log('SW registration failed: ', registrationError);
            });
    });
}

// Initialize when DOM is loaded
document.addEventListener('DOMContentLoaded', () => {
    new AquaSmartSettings();
});
