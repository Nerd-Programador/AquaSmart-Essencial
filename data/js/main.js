import { initWebSocket } from './websocket.js';
import { initUI, updateTemperature, updateRelayState, displaySystemMessage } from './ui.js';
import { initTemperatureChart} from './chart.js';

// Função para processar mensagens recebidas do WebSocket
function handleData(dataString) {
    try {
        const data = JSON.parse(dataString);
        console.log("Dados recebidos:", data);

        if(data.temperature !== undefined) {
            updateTemperature(data.temperature);
        }
        if(data.heater !== undefined) {
            updateRelayState('heater', data.heater);
        }
        if(data.lumen !== undefined) {
            updateRelayState('lumen', data.lumen);
        }

        // Verifica se a propriedade 'heaterTimer' foi recebida
        if (data.heaterTimer !== undefined) {
            
            // Se a string do timer NÃO estiver vazia, formata e exibe a mensagem
            // com o emoji que a sua UI já reconhece.
            if (data.heaterTimer.length > 0) {
                const timerMessage = `⏳ Timer: ${data.heaterTimer}`;
                displaySystemMessage(timerMessage);
            } 
            // Se a string estiver vazia, significa que o timer terminou ou foi resetado.
            // Usamos a mensagem especial que sua UI já entende para limpar a mensagem do timer.
            else {
                displaySystemMessage('__CLEAR_TIMER__');
            }
        }

    } catch (e) {
        // Se não for JSON, pode ser uma mensagem de status simples
        if (dataString.startsWith("mensagem:")) {
            displaySystemMessage(dataString.replace("mensagem:", "").trim());
        }
        console.log("Recebida mensagem de texto:", dataString);
    }
}

// Inicia o sistema quando a página carregar
window.addEventListener('DOMContentLoaded', () => {
    initUI();
    initTemperatureChart();
    
    initWebSocket(messageEvent => {
        if (messageEvent.type === 'status') {
            displaySystemMessage(messageEvent.data);
        } else if (messageEvent.type === 'data') {
            handleData(messageEvent.payload);
        }
    });
});