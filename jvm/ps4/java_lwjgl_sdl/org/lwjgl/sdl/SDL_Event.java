package org.lwjgl.sdl;

/* Un evenement : seuls les champs que le jeu lit. */
public final class SDL_Event implements AutoCloseable {
    int type;
    long fenetre;
    final SDL_KeyboardEvent key = new SDL_KeyboardEvent();
    final SDL_MouseButtonEvent button = new SDL_MouseButtonEvent();
    final SDL_MouseMotionEvent motion = new SDL_MouseMotionEvent();
    final SDL_MouseWheelEvent wheel = new SDL_MouseWheelEvent();
    final SDL_TextInputEvent text = new SDL_TextInputEvent();
    final SDL_TextEditingEvent edit = new SDL_TextEditingEvent();
    final SDL_DropEvent drop = new SDL_DropEvent();
    final SDL_DisplayEvent display = new SDL_DisplayEvent();
    final SDL_WindowEvent window = new SDL_WindowEvent();

    public static SDL_Event malloc() { return new SDL_Event(); }

    void copier(SDL_Event e) {
        type = e.type;
        fenetre = e.fenetre;
        key.type = e.type;
        key.scancode = e.key.scancode;
        key.key = e.key.key;
        key.mod = e.key.mod;
        key.repeat = e.key.repeat;
        button.button = e.button.button;
        motion.x = e.motion.x;
        motion.y = e.motion.y;
        motion.xrel = e.motion.xrel;
        motion.yrel = e.motion.yrel;
        wheel.x = e.wheel.x;
        wheel.y = e.wheel.y;
        text.texte = e.text.texte;
        window.data1 = e.window.data1;
        window.data2 = e.window.data2;
        display.displayID = 1;
    }

    public int type() { return type; }
    public SDL_KeyboardEvent key() { return key; }
    public SDL_MouseButtonEvent button() { return button; }
    public SDL_MouseMotionEvent motion() { return motion; }
    public SDL_MouseWheelEvent wheel() { return wheel; }
    public SDL_TextInputEvent text() { return text; }
    public SDL_TextEditingEvent edit() { return edit; }
    public SDL_DropEvent drop() { return drop; }
    public SDL_DisplayEvent display() { return display; }
    public SDL_WindowEvent window() { return window; }

    @Override
    public void close() {}
}
