let socket;
let onMessageCallback;

function connect() {
    socket = new WebSocket(`ws://${window.location.hostname}:81/`);
    
    socket.onopen = () => {
        console.log("WebSocket Conectado.");
        if(onMessageCallback) onMessageCallback({type: "status", data: "Conectado!"});
    };
    
    socket.onmessage = (event) => {
        if(onMessageCallback) onMessageCallback({type: "data", payload: event.data});
    };

    socket.onclose = () => {
        console.log("WebSocket Desconectado. Reconectando...");
        if(onMessageCallback) onMessageCallback({type: "status", data: "Reconectando..."});
        setTimeout(connect, 3000);
    };
}

export function initWebSocket(callback) {
    onMessageCallback = callback;
    connect();
}

export function sendCommand(command) {
    if (socket && socket.readyState === WebSocket.OPEN) {
        console.log(`Enviando comando: ${command}`);
        socket.send(command);
    } else {
        console.error("WebSocket não está conectado.");
    }
}