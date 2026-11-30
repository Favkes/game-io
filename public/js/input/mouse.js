

const INPUT_RATE = 30;


export function mouseInit(canvas, onInput) {
    let mouseX = 0;
    let mouseY = 0;
    let positionChanged = false;

    canvas.addEventListener("pointermove", (event) => {
        // console.log(event.offsetX, event.offsetY);
        mouseX = event.offsetX;
        mouseY = event.offsetY;
        positionChanged = true;
    });
    setInterval(() => {
        if (!positionChanged) return;

        onInput({
            type: "mouse_move",
            x: mouseX,
            y: mouseY
        });

        positionChanged = false;
    }, 1000 / INPUT_RATE);

    canvas.addEventListener("pointerdown", (event) => {
        // console.log(event.button, "down");
        onInput({
            type: "mouse_down",
            button: event.button,
            x: event.offsetX,
            y: event.offsetY
        });
    });
    canvas.addEventListener("pointerup", (event) => {
        // console.log(event.button, "up");
        onInput({
            type: "mouse_up",
            button: event.button,
            x: event.offsetX,
            y: event.offsetY
        });
    });
    canvas.addEventListener("contextmenu", (event) => {
        event.preventDefault();
    });
}