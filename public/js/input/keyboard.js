

export function keyboardInit(canvas, onInput) {
    canvas.addEventListener("keydown", (event) => {
        if (event.repeat) return;
        // console.log(event.code, "down");
        onInput({
            type: "key_down",
            button: event.code
        });
    });
    canvas.addEventListener("keyup", (event) => {
        if (event.repeat) return;
        // console.log(event.code, "up");
        onInput({
            type: "key_up",
            button: event.code
        });
    });
}
