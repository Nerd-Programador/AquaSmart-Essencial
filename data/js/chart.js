// Módulo para gerenciar o gráfico de temperaturas
let temperatureChart = null;
let chartUpdateInterval = null; // Variável para controlar o setInterval

// Função para buscar dados e atualizar o gráfico
async function updateChartData() {
    if (!temperatureChart) return;

    try {
        const response = await fetch('/json/history.json');
        if (!response.ok) throw new Error('Erro de rede ao buscar histórico');
        
        const historicalData = await response.json();

        // Prepara os novos dados para o gráfico
        const newLabels = [];
        const newData = [];
        historicalData.slice(-10).forEach(point => {
            const time = new Date(point.time * 1000);
            newLabels.push(time.toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit' }));
            newData.push(point.temp.toFixed(1));
        });

        // Atualiza os dados do gráfico existente
        temperatureChart.data.labels = newLabels;
        temperatureChart.data.datasets[0].data = newData;
        
        // Redesenha o gráfico
        temperatureChart.update();

    } catch (error) {
        console.error("Não foi possível atualizar o histórico do gráfico:", error);
    }
}

// Função para inicializar o gráfico
export async function initTemperatureChart() { // A função precisa ser async
    const ctx = document.getElementById('temperatureChart').getContext('2d');

    let labels = [];
    let data = [];

    try {
        const response = await fetch('/json/history.json'); // 1. Faz o pedido

        // 2. VERIFICA O SUCESSO ANTES DE QUALQUER COISA
        if (!response.ok) {
            throw new Error(`Erro de rede: ${response.status} ${response.statusText}`);
        }

        // 3. Só se a resposta for OK, tenta ler o JSON
        const historicalData = await response.json();

        // 4. Processa os dados
        historicalData.slice(-10).forEach(point => {
            const time = new Date(point.time * 1000);
            labels.push(time.toLocaleTimeString('pt-BR', { hour: '2-digit', minute: '2-digit' }));
            data.push(point.temp.toFixed(1));
        });

    } catch (error) {
        console.error("Não foi possível carregar o histórico:", error);
    }

    temperatureChart = new Chart(ctx, {
        type: 'line',
        data: {
            labels: labels,
            datasets: [{
                label: 'Temperatura (°C)',
                data: data,
                borderColor: '#38b2ac',
                backgroundColor: 'rgba(56, 178, 172, 0.1)',
                borderWidth: 2,
                fill: true,
                tension: 0.4,
                pointBackgroundColor: '#38b2ac',
                pointBorderColor: '#ffffff',
                pointBorderWidth: 2,
                pointRadius: 4,
                pointHoverRadius: 6
            }]
        },
        options: {
            responsive: true,
            maintainAspectRatio: false,
            plugins: {
                legend: {
                    labels: {
                        color: '#e2e8f0',
                        font: {
                            size: 12
                        },
                        boxWidth: 0 // Oculta a caixa de legenda
                    }
                }
            },
            scales: {
                x: {
                    ticks: {
                        color: '#e2e8f0',
                        font: {
                            size: 10
                        }
                    },
                    grid: {
                        color: 'rgba(226, 232, 240, 0.2)'
                    }
                },
                y: {
                    ticks: {
                        color: '#e2e8f0',
                        font: {
                            size: 10
                        },
                        stepSize: 1,
                        autoSkip: false,

                        // Formatação dos rótulos do eixo Y
                        callback: function (value) {
                            return value.toFixed(1) + '°C';
                        }
                    },
                    grid: {
                        color: 'rgba(226, 232, 240, 0.2)'
                    },
                    min: 15,
                    max: 30,
                    //count: 20
                }
            },
            elements: {
                point: {
                    hoverBackgroundColor: '#38b2ac'
                }
            }
        }
    });

    // Após criar o gráfico, inicia a atualização periódica
    clearInterval(chartUpdateInterval); // Garante que não haja intervalos duplicados
    // A cada 1 minuto (60000 ms), busca os novos dados do histórico
    chartUpdateInterval = setInterval(updateChartData, 60000);
}
/*
// Função para adicionar nova temperatura ao gráfico
export function addTemperaturePoint(temperature) {
    if (!temperatureChart) return;

    const now = new Date();
    const timeLabel = now.toLocaleTimeString('pt-BR', {
        hour: '2-digit',
        minute: '2-digit'
    });

    // Adicionar novo ponto
    temperatureChart.data.labels.push(timeLabel);
    temperatureChart.data.datasets[0].data.push(temperature);

    // Manter apenas os últimos 10 pontos (5 horas)
    if (temperatureChart.data.labels.length > 10) {
        temperatureChart.data.labels.shift();
        temperatureChart.data.datasets[0].data.shift();
    }

    temperatureChart.update('none'); // Atualização sem animação para melhor performance
}
*/
/*
// Função para simular dados históricos (para demonstração)
export function simulateHistoricalData() {
    // Esta função pode ser chamada para popular o gráfico com dados simulados
    // Em um ambiente real, você obteria esses dados do seu backend/ESP8266
    setInterval(() => {
        // Simular uma nova leitura de temperatura a cada 30 segundos (para demonstração)
        // Em produção, isso seria baseado nos dados reais do sensor
        const currentTemp = 20 + Math.random() * 8; // Temperatura entre 25-28°C
        addTemperaturePoint(currentTemp);
    }, 3000); // 30 segundos para demonstração (em produção seria 30 minutos)
}
*/
