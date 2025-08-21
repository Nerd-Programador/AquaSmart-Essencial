import { sendCommand } from './websocket.js';

// TOGGLE padrão da index
export function toggleHeater() {
    console.log("Enviando: TOGGLE_HEATER");
    sendCommand('TOGGLE_HEATER');
}

export function toggleLumen() {
    console.log("Enviando: TOGGLE_LUMEN");
    sendCommand('TOGGLE_LUMEN');
}

// ON/OFF da setting → conversão para TOGGLE
export function setHeater(state) {
    console.log("Enviando (via setting): TOGGLE_HEATER");
    sendCommand('TOGGLE_HEATER');
}

export function setLumen(state) {
    console.log("Enviando (via setting): TOGGLE_LUMEN");
    sendCommand('TOGGLE_LUMEN');
}
