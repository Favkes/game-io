import { connect, send, disconnect } from "./net/websocket.js";
import { keyboardInit } from "./input/keyboard.js";
import { mouseInit } from "./input/mouse.js";

async function main() {
    // canvas resizing logic
    const canvas = document.querySelector("#game-canvas");
    function resize() {
        canvas.width = canvas.clientWidth;
        canvas.height = canvas.clientHeight;
    }
    window.addEventListener("resize", resize);
    resize();

    function onInput(input) {
        // console.log(input.type);
        send(input);
    }
    keyboardInit(canvas, onInput);
    mouseInit(canvas, onInput);


    function onMessage(message) {
        console.log("Incoming:", message);
    }
    function onClose() {
        disconnect();

        playbtn.hidden = false;
        leavebtn.hidden = true;
    }
    const playbtn = document.querySelector('[data-action="play"]');
    const leavebtn = document.querySelector('[data-action="leave"]');
    playbtn.addEventListener("click", () => {
        connect(onMessage, onClose);
        canvas.focus();

        playbtn.hidden = true;
        leavebtn.hidden = false;
    });
    leavebtn.addEventListener("click", () => {
        onClose();
    });
}

main();
