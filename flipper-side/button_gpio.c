/*
 * Button GPIO - drives the Flipper's PA7 pin (header pin 2) HIGH while
 * the OK button is held, and LOW the rest of the time. Also includes
 * built-in wiring reference pages (LEFT/RIGHT to navigate) so the app
 * is self-documenting for an arduino + servo "OK button as a switch"
 * project.
 *
 * Page 1: live PA7 state
 * Page 2: Flipper -> Arduino wiring
 * Page 3: Arduino -> Servo wiring
 * Page 4: Servo color reference + recommended model
 *
 * Wiring:
 *   Flipper pin 2 (PA7) -> Arduino digital pin 2
 *   Flipper pin 8 (GND) -> Arduino GND
 *
 * Arduino side (with INPUT_PULLUP):
 *   - idle:  PA7 = LOW  -> arduino pin 2 reads HIGH (pullup default)
 *   - held:  PA7 = HIGH -> arduino pin 2 reads LOW  -> "pressed"
 *
 * So in your arduino code, `digitalRead(btnPin) == LOW` means
 * "flipper OK button is currently held".
 *
 * NOTE: PC3 (pin 7) is electrically tied to the Flipper's own OK button
 * circuitry. Driving it as an output while pressing OK can hard-lock the
 * firmware - PA7 has no such conflict.
 */

#include <furi.h>
#include <furi_hal.h>
#include <furi_hal_resources.h>
#include <gui/gui.h>
#include <input/input.h>
#include <stdlib.h>
#include <string.h>

#define PAGE_COUNT 4

typedef struct {
    bool pressed;
    bool running;
    int page;
} ButtonGpioApp;

// Draw a labeled box with a header divider. Returns the y-coordinate
// of the divider line, so callers know where it's safe to start
// drawing body text below it.
static int draw_box(Canvas* canvas, int x, int y, int w, int h, const char* title) {
    canvas_draw_rframe(canvas, x, y, w, h, 3);
    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, x + 4, y + 9, title);
    int divider_y = y + 13;
    canvas_draw_line(canvas, x + 2, divider_y, x + w - 2, divider_y);
    return divider_y;
}

// Page 0: live state
static void draw_page_status(Canvas* canvas, ButtonGpioApp* app) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 12, "Button GPIO");
    canvas_draw_line(canvas, 0, 15, 128, 15);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 28, "Hold OK -> PA7 = HIGH");
    canvas_draw_str(canvas, 2, 40, "Release -> PA7 = LOW");

    canvas_set_font(canvas, FontPrimary);
    if(app->pressed) {
        canvas_draw_str(canvas, 2, 58, "PA7: HIGH (pressed)");
    } else {
        canvas_draw_str(canvas, 2, 58, "PA7: LOW (idle)");
    }
}

// Page 1: Flipper -> Arduino wiring
static void draw_page_wiring_flipper(Canvas* canvas) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "Flipper -> Arduino");

    draw_box(canvas, 4, 16, 56, 44, "Flipper");
    draw_box(canvas, 76, 16, 50, 44, "Arduino");

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 8, 38, "Pin 2 (PA7)");
    canvas_draw_str(canvas, 8, 52, "Pin 8 (GND)");
    canvas_draw_str(canvas, 80, 38, "Digital 2");
    canvas_draw_str(canvas, 80, 52, "GND");

    canvas_draw_line(canvas, 60, 35, 76, 35);
    canvas_draw_line(canvas, 60, 49, 76, 49);
}

// Page 2: Arduino -> Servo wiring
static void draw_page_wiring_servo(Canvas* canvas) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "Arduino -> Servo");

    draw_box(canvas, 4, 16, 56, 46, "Arduino");
    draw_box(canvas, 76, 16, 48, 46, "Servo");

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 8, 38, "Pin 9");
    canvas_draw_str(canvas, 8, 50, "5V");
    canvas_draw_str(canvas, 8, 60, "GND");
    canvas_draw_str(canvas, 80, 38, "Signal");
    canvas_draw_str(canvas, 80, 50, "Power");
    canvas_draw_str(canvas, 80, 60, "Ground");

    canvas_draw_line(canvas, 60, 35, 76, 35);
    canvas_draw_line(canvas, 60, 47, 76, 47);
    canvas_draw_line(canvas, 60, 57, 76, 57);
}

// Page 3: servo color reference + recommended model
static void draw_page_servo_info(Canvas* canvas) {
    canvas_set_font(canvas, FontPrimary);
    canvas_draw_str(canvas, 2, 10, "Servo Wire Colors");
    canvas_draw_line(canvas, 0, 13, 128, 13);

    canvas_set_font(canvas, FontSecondary);
    canvas_draw_str(canvas, 2, 26, "Brown  -> GND");
    canvas_draw_str(canvas, 2, 38, "Red    -> 5V (Power)");
    canvas_draw_str(canvas, 2, 50, "Yellow -> Signal");

    canvas_draw_str(canvas, 2, 62, "Recommended: SG90 micro");
}

// Small dot-row indicator showing which page we're on, drawn at the
// bottom center of the screen so it doesn't collide with page content.
static void draw_page_indicator(Canvas* canvas, int page) {
    int spacing = 7;
    int start_x = 64 - ((PAGE_COUNT - 1) * spacing) / 2;
    int y = 63;

    for(int i = 0; i < PAGE_COUNT; i++) {
        int x = start_x + i * spacing;
        if(i == page) {
            canvas_draw_disc(canvas, x, y, 2);
        } else {
            canvas_draw_circle(canvas, x, y, 2);
        }
    }
}

// Draw callback - dispatches to the current page, plus a footer hint
static void draw_callback(Canvas* canvas, void* ctx) {
    ButtonGpioApp* app = ctx;
    canvas_clear(canvas);

    switch(app->page) {
    case 0:
        draw_page_status(canvas, app);
        break;
    case 1:
        draw_page_wiring_flipper(canvas);
        break;
    case 2:
        draw_page_wiring_servo(canvas);
        break;
    case 3:
        draw_page_servo_info(canvas);
        break;
    default:
        break;
    }

    draw_page_indicator(canvas, app->page);
}

// Input callback - track OK press/release, navigate pages, exit on back
static void input_callback(InputEvent* event, void* ctx) {
    ButtonGpioApp* app = ctx;

    if(event->key == InputKeyOk) {
        if(event->type == InputTypePress) {
            app->pressed = true;
        } else if(event->type == InputTypeRelease) {
            app->pressed = false;
        }
    }

    if(event->type == InputTypeShort) {
        if(event->key == InputKeyRight) {
            app->page = (app->page + 1) % PAGE_COUNT;
        } else if(event->key == InputKeyLeft) {
            app->page = (app->page - 1 + PAGE_COUNT) % PAGE_COUNT;
        } else if(event->key == InputKeyBack) {
            app->running = false;
        }
    }
}

int32_t button_gpio_app(void* p) {
    UNUSED(p);

    ButtonGpioApp* app = malloc(sizeof(ButtonGpioApp));
    app->pressed = false;
    app->running = true;
    app->page = 0;

    // Set up GUI
    Gui* gui = furi_record_open(RECORD_GUI);
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, draw_callback, app);
    view_port_input_callback_set(view_port, input_callback, app);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    // Configure PA7 (header pin 2) as a push-pull output, start LOW
    const GpioPin* pin = &gpio_ext_pa7;
    furi_hal_gpio_init_simple(pin, GpioModeOutputPushPull);
    furi_hal_gpio_write(pin, false);

    bool last_state = false;

    // Main loop
    while(app->running) {
        if(app->pressed != last_state) {
            furi_hal_gpio_write(pin, app->pressed);
            last_state = app->pressed;
        }
        view_port_update(view_port);
        furi_delay_ms(20);
    }

    // Cleanup - leave the pin LOW and reset it to a safe input state
    furi_hal_gpio_write(pin, false);
    furi_hal_gpio_init_simple(pin, GpioModeAnalog);

    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);
    free(app);

    return 0;
}
