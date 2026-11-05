/* SPDX-License-Identifier: MIT */
#include "velvet_display.h"
#include "dragon_assets.h"

#include <stddef.h>
#include <stdio.h>
#include <string.h>

/* --------------------------------------------------------------------- */
/*  Tiny 5×7 bitmap alphabet – unchanged (kept for text drawing)      */
static const uint8_t letters[26][7] = {
    {14, 17, 17, 31, 17, 17, 17}, /* A */
    {30, 17, 17, 30, 17, 17, 30}, {14, 17, 16, 16, 16, 17, 14},
    {30, 17, 17, 17, 17, 17, 30}, {31, 16, 16, 30, 16, 16, 31},
    {31, 16, 16, 30, 16, 16, 16}, {14, 17, 16, 23, 17, 17, 15},
    {17, 17, 17, 31, 17, 17, 17}, {14, 4, 4, 4, 4, 4, 14},
    {7, 2, 2, 2, 18, 18, 12}, {17, 18, 20, 24, 20, 18, 17},
    {16, 16, 16, 16, 16, 16, 31}, {17, 27, 21, 21, 17, 17, 17},
    {17, 25, 21, 19, 17, 17, 17}, {14, 17, 17, 17, 17, 17, 14},
    {30, 17, 17, 30, 16, 16, 16}, {14, 17, 17, 17, 21, 18, 13},
    {30, 17, 17, 30, 20, 18, 17}, {15, 16, 16, 14, 1, 1, 30},
    {31, 4, 4, 4, 4, 4, 4}, {17, 17, 17, 17, 17, 17, 14},
    {17, 17, 17, 17, 17, 10, 4}, {17, 17, 17, 21, 21, 21, 10},
    {17, 17, 10, 4, 10, 17, 17}, {17, 17, 10, 4, 4, 4, 4},
    {31, 1, 2, 4, 8, 16, 31},
};
static const uint8_t numbers[10][7] = {
    {14, 17, 19, 21, 25, 17, 14}, {4, 12, 4, 4, 4, 4, 14},
    {14, 17, 1, 2, 4, 8, 31}, {30, 1, 1, 14, 1, 1, 30},
    {2, 6, 10, 18, 31, 2, 2}, {31, 16, 16, 30, 1, 1, 30},
    {14, 16, 16, 30, 17, 17, 14}, {31, 1, 2, 4, 8, 8, 8},
    {14, 17, 17, 14, 17, 17, 14}, {14, 17, 17, 15, 1, 1, 14},
};

/* --------------------------------------------------------------------- */
/*  Helper to fetch a bitmap for a character – unchanged          */
static const uint8_t *glyph(char c) {
    static const uint8_t blank[]   = {0, 0, 0, 0, 0, 0, 0};
    static const uint8_t percent[] = {25, 25, 2, 4, 8, 19, 19};
    static const uint8_t colon[]   = {0, 4, 4, 0, 4, 4, 0};
    static const uint8_t question[]= {14, 17, 1, 2, 4, 0, 4};
    static const uint8_t dash[]    = {0, 0, 0, 31, 0, 0, 0};
    static const uint8_t plus[]    = {0, 4, 4, 31, 4, 4, 0};
    static const uint8_t slash[]   = {1, 1, 2, 4, 8, 16, 16};
    static const uint8_t dot[]     = {0, 0, 0, 0, 0, 0, 4};
    static const uint8_t lower_h[] = {16, 16, 22, 25, 17, 17, 17};
    static const uint8_t lower_i[] = {4, 0, 12, 4, 4, 4, 14};

    if (c >= 'A' && c <= 'Z') return letters[c - 'A'];
    if (c >= '0' && c <= '9') return numbers[c - '0'];
    switch (c) {
    case ' ': return blank;
    case '%': return percent;
    case ':': return colon;
    case '-': case '_': return dash;
    case '+': return plus;
    case '/': return slash;
    case '.': return dot;
    case 'h': return lower_h;
    case 'i': return lower_i;
    default: return question;
    }
}

/* --------------------------------------------------------------------- */
/*  Pixel‑writing helpers – unchanged                                 */
static void pixel(uint8_t *pixels, int x, int y) {
    if (x >= 0 && x < VELVET_DISPLAY_WIDTH &&
        y >= 0 && y < VELVET_DISPLAY_HEIGHT) {
        pixels[y * VELVET_DISPLAY_STRIDE + x / 8] |= (uint8_t)(0x80u >> (x % 8));
    }
}

static void box(uint8_t *pixels, int x, int y, int width, int height) {
    for (int row = 0; row < height; row++)
        for (int col = 0; col < width; col++)
            pixel(pixels, x + col, y + row);
}

static void text(uint8_t *pixels, int x, int y, const char *value, int scale) {
    for (; *value && x + 5 * scale <= VELVET_DISPLAY_WIDTH;
         value++, x += 6 * scale) {
        const uint8_t *shape = glyph(*value);
        for (int row = 0; row < 7; row++)
            for (int col = 0; col < 5; col++)
                if (shape[row] & (1u << (4 - col)))
                    box(pixels, x + col * scale, y + row * scale,
                        scale, scale);
    }
}

static void text_right(uint8_t *pixels, int y, const char *value) {
    text(pixels, VELVET_DISPLAY_WIDTH - 2 -
         (int)strlen(value) * 6 + 1, y, value, 1);
}

static void heart(uint8_t *pixels, int x, int y, int scale) {
    static const uint8_t shape[] = {0x36, 0x7f, 0x7f, 0x3e, 0x1c, 0x08};
    for (int row = 0; row < 6; row++)
        for (int col = 0; col < 7; col++)
            if (shape[row] & (1u << (6 - col)))
                box(pixels, x + col * scale, y + row * scale,
                    scale, scale);
}

/* --------------------------------------------------------------------- */
/*  Dragon drawing – unchanged                                           */
static void dragon(uint8_t *pixels, uint8_t frame) {
    const uint8_t *art = velvet_dragon_frames[frame % VELVET_DRAGON_FRAME_COUNT];
    for (int y = 0; y < VELVET_DRAGON_HEIGHT; y++)
        for (int x = 0; x < VELVET_DRAGON_WIDTH; x++)
            if (art[y * (VELVET_DRAGON_WIDTH / 8) + x / 8] &
                (0x80u >> (x % 8)))
                pixel(pixels, x + 2, y + 15);
}

static void dragon_right(uint8_t *pixels, uint8_t frame) {
    const uint8_t *art = velvet_dragon_frames[frame % VELVET_DRAGON_FRAME_COUNT];
    for (int y = 0; y < VELVET_DRAGON_HEIGHT; y++)
        for (int x = 0; x < VELVET_DRAGON_WIDTH; x++)
            if (art[y * (VELVET_DRAGON_WIDTH / 8) + x / 8] &
                (0x80u >> (x % 8))) {
                int mirrored_x = VELVET_DRAGON_WIDTH - 1 - x;
                pixel(pixels, 90 + mirrored_x, y + 15);
            }
}

/* --------------------------------------------------------------------- */
/*  New: 8×8 modifier icons (1‑bit)                                       */
static const uint8_t ctrl_on_data[8]   = {0x18,0x3C,0x66,0x66,0x66,0x3C,0x18,0x00};
static const uint8_t ctrl_off_data[8]  = {0x18,0x3C,0x66,0x6E,0x66,0x3C,0x18,0x00};

static const uint8_t shift_on_data[8]  = {0x3C,0x66,0x66,0x3C,0x66,0x66,0x3C,0x00};
static const uint8_t shift_off_data[8] = {0x3C,0x66,0x66,0x3C,0x66,0x6E,0x3C,0x00};

static const uint8_t alt_on_data[8]    = {0x18,0x3C,0x66,0x3C,0x3C,0x66,0x3C,0x00};
static const uint8_t alt_off_data[8]   = {0x18,0x3C,0x66,0x3C,0x3C,0x6E,0x3C,0x00};

static const uint8_t gui_on_data[8]    = {0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00};
static const uint8_t gui_off_data[8]   = {0x18,0x18,0x18,0x18,0x18,0x18,0x18,0x00};

/*  Helper to blit a 1‑bit 8×8 icon into the pixel buffer */
static void draw_icon(uint8_t *pixels, int x, int y, const uint8_t *bitmap) {
    for (int row = 0; row < 8; row++) {
        uint8_t row_bits = bitmap[row];
        for (int col = 0; col < 8; col++)
            if (row_bits & (1u << (7 - col)))
                pixel(pixels, x + col, y + row);
    }
}

/*  Position constants for the 2×2 grid (same as original dragon offset) */
#define MOD_X      90
#define MOD_Y      15
#define MOD_SPACING 10   /* 8 (icon width) + 2 pixel padding */

/* --------------------------------------------------------------------- */
/*  Pointer‑mode helper – unchanged                                       */
enum velvet_pointer_mode velvet_display_pointer_mode(bool scroll, bool precision) {
    return scroll ? VELVET_POINTER_SCROLL
                  : precision ? VELVET_POINTER_PRECISE
                              : VELVET_POINTER_NORMAL;
}

/* --------------------------------------------------------------------- */
/*  Animation frame helper – unchanged                                   */
uint8_t velvet_display_animation_frame(uint32_t active_ms) {
    const uint32_t phase = active_ms % 4800u;
    if (phase < 2800u) return 0;
    if (phase < 3000u) return 1;
    if (phase < 3600u) return 0;
    if (phase < 4200u) return 2;
    return 3;
}

/* --------------------------------------------------------------------- */
/*  Main render function – modified central side to draw modifiers        */
void velvet_display_render(uint8_t pixels[VELVET_DISPLAY_BUFFER_SIZE],
                           const struct velvet_display_state *state, uint8_t frame) {
    char value[20];
    memset(pixels, 0, VELVET_DISPLAY_BUFFER_SIZE);

    /* ------------------------------------------------------------------ */
    /*  Battery / status text – unchanged                                 */
    const unsigned battery = state->battery_percent > 100 ? 100 : state->battery_percent;
    if (state->battery_available) {
        snprintf(value, sizeof(value), "%c%u%%", state->central ? 'R' : 'L', battery);
    } else {
        snprintf(value, sizeof(value), "%c--%%", state->central ? 'R' : 'L');
    }
    text(pixels, 2, 3, value, 1);

    box(pixels, 38, 3, 14, 1);
    box(pixels, 38, 9, 14, 1);
    box(pixels, 38, 3, 1, 7);
    box(pixels, 51, 3, 1, 7);
    box(pixels, 52, 5, 2, 3);
    if (state->battery_available) {
        box(pixels, 40, 5,
            (int)((battery * 10u + 50u) / 100u), 3);
    }
    if (state->usb_powered) {
        text(pixels, 58, 3, "+", 1);
    }
    box(pixels, 2, 12, 156, 1);

    /* ------------------------------------------------------------------ */
    /*  Central side – replace dragon with modifier icons                 */
    if (state->central) {
        /*  Text / status for the central side – unchanged           */
        switch (state->transport) {
        case VELVET_TRANSPORT_USB:
            snprintf(value, sizeof(value), "USB%s",
                     state->connected ? "" : " ?");
            break;
        case VELVET_TRANSPORT_BLE:
            snprintf(value, sizeof(value), "BT PROFILE %u%s",
                     (unsigned)state->ble_profile + 1,
                     state->connected ? "" : " ?");
            break;
        default:
            snprintf(value, sizeof(value), "OFFLINE");
            break;
        }
        text_right(pixels, 3, value);

        text(pixels, 2, 19, "LAYER", 1);
        size_t length = 0;
        while (length < sizeof(state->layer_name) && state->layer_name[length]) {
            char c = state->layer_name[length];
            value[length++] = (c >= 'a' && c <= 'z')
                              ? (char)(c - 'a' + 'A')
                              : c;
        }
        value[length] = '\0';
        if (!length) {
            strcpy(value, "BASE");
            length = 4;
        }
        text(pixels, 2, 31, value, length <= 6 ? 2 : 1);
        box(pixels, 2, 49, 80, 1);

        text(pixels, 2, 55,
             state->pointer_mode == VELVET_POINTER_SCROLL ? "SCROLL"
             : state->pointer_mode == VELVET_POINTER_PRECISE ? "PRECISE"
             : "POINTER", 1);

        /*  -------- NEW: draw 2×2 modifier icons ------------------- */
        uint8_t mod_mask = state->modifiers & 0x0F;   /* Ctrl=0, Shift=1, Alt=2, GUI=3 */

        draw_icon(pixels, MOD_X, MOD_Y,
                  (mod_mask & 0x01) ? ctrl_on_data  : ctrl_off_data);
        draw_icon(pixels, MOD_X + MOD_SPACING, MOD_Y,
                  (mod_mask & 0x02) ? shift_on_data : shift_off_data);
        draw_icon(pixels, MOD_X, MOD_Y + MOD_SPACING,
                  (mod_mask & 0x04) ? alt_on_data   : alt_off_data);
        draw_icon(pixels, MOD_X + MOD_SPACING, MOD_Y + MOD_SPACING,
                  (mod_mask & 0x08) ? gui_on_data   : gui_off_data);
        /*  -------------------------------------------------------- */
    } else {
        /*  Peripheral side – unchanged dragon animation            */
        dragon(pixels, frame);
        text_right(pixels, 3,
                   state->connected ? "LINK OK" : "NO LINK");
        /*  (Optional decorative text – kept from original code)   */
        text(pixels, 76, 19, "KEEP ON", 1);
        text(pixels, 76, 31, "LUCKIN", 2);
        box(pixels, 76, 49, 80, 1);
        text(pixels, 76, 55, "VELET KEYBOARD", 1);
    }
}
