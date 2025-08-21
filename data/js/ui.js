import { sendCommand } from './websocket.js';
import { toggleHeater, toggleLumen } from './actuators.js';

// Mapeamento dos elementos da UI
const tempValueElem = document.getElementById('tempValue');
const heaterToggleElem = document.getElementById('heater-toggle');
const lumenToggleElem = document.getElementById('lumen-toggle');
const messageElem = document.getElementById('mensagem');

// Guarda a referência do nosso timer para que possamos cancelá-lo
let messageTimeoutId = null;

// Função para iniciar os listeners da UI
export function initUI() {
    heaterToggleElem.addEventListener('click', toggleHeater); // Usa a função centralizada
    lumenToggleElem.addEventListener('click', toggleLumen);   // Usa a função centralizada
}

// Funções para atualizar a UI
export function updateTemperature(temp) {
    if (temp === -127) {
        tempValueElem.textContent = "ERRO";
        tempValueElem.style.color = "red";
    } else {
        tempValueElem.textContent = temp.toFixed(1);
        // Lógica de cor pode ser adicionada aqui
    }
}

export function updateRelayState(relay, state) {
    const toggleElement = document.getElementById(`${relay}-toggle`);
    if (toggleElement) {
        toggleElement.checked = state;
    }
}

export function displaySystemMessage(message) {
    // 1. Lógica para limpar a mensagem do timer quando ele termina
    if (message === "__CLEAR_TIMER__") {
        // Só limpa a mensagem se a mensagem atual for a do timer
        if (messageElem.textContent.includes("⏳")) {
            messageElem.textContent = '';
        }
        return; // Termina a execução aqui
    }

    // 2. Cancela qualquer timer de "apagar mensagem" que já estivesse agendado
    clearTimeout(messageTimeoutId);

    // 3. Exibe a nova mensagem imediatamente
    messageElem.textContent = message;

    // 4. Se a mensagem for a do timer do Heater, ela deve ser "permanente"
    //    Então, não agendamos para apagar.
    if (message.includes("⏳")) {
        return; 
    }

    // 5. Para qualquer outra mensagem, agenda para ser apagada em 5 segundos
    messageTimeoutId = setTimeout(() => {
        // Verifica de novo se a mensagem é a do timer antes de apagar
        // Isso evita que uma mensagem temporária apague um timer que chegou depois.
        if (!messageElem.textContent.includes("⏳")) {
            messageElem.textContent = ''; // Limpa a área da mensagem
        }
    }, 5000); // 5000 milissegundos = 5 segundos
}
