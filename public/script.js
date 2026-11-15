

async function main() {
    const playbtn = document.querySelector('[data-action="play"]');
    playbtn.addEventListener("click", () => {
        const protocol = location.protocol === "https:" ? "wss:" : "ws:";
        const socket = new WebSocket(`${protocol}//${location.host}/ws`);

        socket.addEventListener("open", () => {
            console.log("Connected with game server.");
            socket.send("Hello :>");
        });
    });
}

main();
