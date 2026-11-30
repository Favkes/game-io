

let socket = null;

// Establishes connection with game server, creates conn-incoming, conn-close and conn-error handlers
export function connect(onMessage, onClose) {
    const protocol = location.protocol === "https:" ? "wss:" : "ws:";
    socket = new WebSocket(`${protocol}//${location.host}/ws`);

    socket.addEventListener("message", (event) => {
        let data;

        try {
            data = JSON.parse(event.data);
        } catch (error) {
            console.warn("Invalid JSON received:", event.data, ":(");
            return;
        }

        onMessage(data);
    });

    socket.addEventListener("close", (event) => {
        console.log("Disconnected:", event.code, event.reason);
        
        onClose();

        socket = null;
    });
    socket.addEventListener("error", (event) => {
        console.error("WebSocket error:", event);
    });
}

// Closes existing socket connection (if it is open);
export function disconnect() {
    // 1000 is standard code for WS exit
    socket?.close(1000, "Player left");
}

// Strigifies and sends specified data through the existing socket (if it is open)
export function send(data) {
    if (socket?.readyState !== WebSocket.OPEN) {
        return false;
    }

    socket.send(JSON.stringify(data));
    return true;
}
