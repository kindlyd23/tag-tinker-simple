/*
 * Startup animation: the mask fades in, its eyes flicker on, it slides to the
 * right and the title types out. Drawn as orange on black: lit pixels are
 * "off" pixels, so the backlight shows through them.
 */

#include "tagtinker_splash.h"
#include "tagtinker_splash_face.h"

#include <furi.h>
#include <gui/gui.h>
#include <input/input.h>
#include <string.h>

#define SPLASH_FRAME_MS     80U
#define SPLASH_FRAMES       38U
#define SPLASH_FADE_FRAMES  8U
#define SPLASH_SLIDE_START  14U
#define SPLASH_SLIDE_FRAMES 5U
#define SPLASH_TEXT_START   19U
#define SPLASH_BAR_START    24U

#define SPLASH_SCREEN_W   128
#define SPLASH_FACE_X_MID ((SPLASH_SCREEN_W - SPLASH_FACE_W) / 2)
#define SPLASH_FACE_X_END (SPLASH_SCREEN_W - SPLASH_FACE_W)

#define SPLASH_BAR_X 3
#define SPLASH_BAR_Y 52
#define SPLASH_BAR_W 46

/* 4x4 ordered-dither thresholds, used for the fade-in dissolve. */
static const uint8_t splash_bayer[4][4] = {
    {0, 8, 2, 10},
    {12, 4, 14, 6},
    {3, 11, 1, 9},
    {15, 7, 13, 5},
};

/* One character per frame: '1' = eyes lit. */
static const char splash_eyes[] = "000000101011011111111111111111111111111111";

typedef struct {
    volatile uint8_t frame;
    volatile bool skip;
} SplashCtx;

static void splash_draw_eye(Canvas* canvas, int32_t cx, int32_t cy, uint8_t frame) {
    const size_t r = 5U + ((frame >> 1) & 1U);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_disc(canvas, cx, cy, r);
    canvas_set_color(canvas, ColorBlack);
    canvas_draw_circle(canvas, cx, cy, 3);
    canvas_set_color(canvas, ColorWhite);
    canvas_draw_dot(canvas, cx, cy);
}

/* Draws up to *remaining characters of text, then reduces *remaining. */
static void splash_draw_typed(
    Canvas* canvas,
    uint8_t x,
    uint8_t y,
    const char* text,
    uint8_t* remaining) {
    char buf[12];
    size_t len = strlen(text);
    if(len > sizeof(buf) - 1U) len = sizeof(buf) - 1U;
    const size_t show = (*remaining < len) ? *remaining : len;
    if(show == 0U) return;
    memcpy(buf, text, show);
    buf[show] = '\0';
    canvas_draw_str(canvas, x, y, buf);
    *remaining = (uint8_t)(*remaining - show);
}

static void splash_draw_cb(Canvas* canvas, void* context) {
    const SplashCtx* s = context;
    const uint8_t f = s->frame;

    canvas_set_color(canvas, ColorBlack);
    canvas_draw_box(canvas, 0, 0, SPLASH_SCREEN_W, 64);
    canvas_set_color(canvas, ColorWhite);

    /* The face starts centred and slides to the right edge. */
    int32_t face_x = SPLASH_FACE_X_MID;
    if(f >= SPLASH_SLIDE_START) {
        const uint8_t step = (uint8_t)(f - SPLASH_SLIDE_START);
        face_x = (step >= SPLASH_SLIDE_FRAMES) ?
                     SPLASH_FACE_X_END :
                     SPLASH_FACE_X_MID +
                         (SPLASH_FACE_X_END - SPLASH_FACE_X_MID) * step / SPLASH_SLIDE_FRAMES;
    }

    /* Dissolve in with an ordered dither. */
    const uint8_t level =
        (f >= SPLASH_FADE_FRAMES) ? 16U : (uint8_t)(f * 16U / SPLASH_FADE_FRAMES);
    for(uint8_t y = 0; y < SPLASH_FACE_H; y++) {
        for(uint8_t x = 0; x < SPLASH_FACE_W; x++) {
            const uint8_t bits = splash_face[y * SPLASH_FACE_ROW_BYTES + (x >> 3)];
            if(((bits >> (x & 7U)) & 1U) && level > splash_bayer[y & 3U][x & 3U]) {
                canvas_draw_dot(canvas, face_x + x, y);
            }
        }
    }

    /* Eyes flicker on. */
    const size_t eyes_len = sizeof(splash_eyes) - 1U;
    if(splash_eyes[(f < eyes_len) ? f : eyes_len - 1U] == '1') {
        splash_draw_eye(canvas, face_x + SPLASH_EYE_L_X, SPLASH_EYE_L_Y, f);
        splash_draw_eye(canvas, face_x + SPLASH_EYE_R_X, SPLASH_EYE_R_Y, f);
    }

    /* Title types out on the left once the face has moved over. */
    if(f >= SPLASH_TEXT_START) {
        uint8_t remaining = (uint8_t)((f - SPLASH_TEXT_START) * 2U);
        canvas_set_color(canvas, ColorWhite);
        canvas_set_font(canvas, FontPrimary);
        splash_draw_typed(canvas, 3, 18, "TAG", &remaining);
        splash_draw_typed(canvas, 3, 31, "TINKER", &remaining);
        canvas_set_font(canvas, FontSecondary);
        splash_draw_typed(canvas, 3, 44, "LITE", &remaining);
    }

    if(f >= SPLASH_BAR_START) {
        const uint8_t span = (uint8_t)(SPLASH_FRAMES - 1U - SPLASH_BAR_START);
        uint8_t fill = (uint8_t)((f - SPLASH_BAR_START) * (SPLASH_BAR_W - 2U) / span);
        if(fill > SPLASH_BAR_W - 2U) fill = SPLASH_BAR_W - 2U;
        canvas_set_color(canvas, ColorWhite);
        canvas_draw_frame(canvas, SPLASH_BAR_X, SPLASH_BAR_Y, SPLASH_BAR_W, 6);
        canvas_draw_box(canvas, SPLASH_BAR_X + 1, SPLASH_BAR_Y + 1, fill, 4);
    }
}

static void splash_input_cb(InputEvent* event, void* context) {
    SplashCtx* s = context;
    if(event->type == InputTypePress) s->skip = true;
}

void tagtinker_splash_play(void) {
    SplashCtx ctx = {.frame = 0, .skip = false};

    Gui* gui = furi_record_open(RECORD_GUI);
    ViewPort* view_port = view_port_alloc();
    view_port_draw_callback_set(view_port, splash_draw_cb, &ctx);
    view_port_input_callback_set(view_port, splash_input_cb, &ctx);
    gui_add_view_port(gui, view_port, GuiLayerFullscreen);

    for(uint8_t f = 0; f < SPLASH_FRAMES && !ctx.skip; f++) {
        ctx.frame = f;
        view_port_update(view_port);
        furi_delay_ms(SPLASH_FRAME_MS);
    }

    gui_remove_view_port(gui, view_port);
    view_port_free(view_port);
    furi_record_close(RECORD_GUI);
}
