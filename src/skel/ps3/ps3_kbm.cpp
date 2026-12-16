#include "ps3_kbm.h"
#include <io/kb.h>
#include <io/mouse.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>

// USB HID Keycodes (Standard Boot Protocol)
enum {
    HID_A = 0x04, HID_B = 0x05, HID_C = 0x06, HID_D = 0x07,
    HID_E = 0x08, HID_F = 0x09, HID_G = 0x0A, HID_H = 0x0B,
    HID_I = 0x0C, HID_J = 0x0D, HID_K = 0x0E, HID_L = 0x0F,
    HID_M = 0x10, HID_N = 0x11, HID_O = 0x12, HID_P = 0x13,
    HID_Q = 0x14, HID_R = 0x15, HID_S = 0x16, HID_T = 0x17,
    HID_U = 0x18, HID_V = 0x19, HID_W = 0x1A, HID_X = 0x1B,
    HID_Y = 0x1C, HID_Z = 0x1D,

    // Top-row numbers 1-9, 0
    HID_1 = 0x1E, HID_2 = 0x1F, HID_3 = 0x20, HID_4 = 0x21,
    HID_5 = 0x22, HID_6 = 0x23, HID_7 = 0x24, HID_8 = 0x25,
    HID_9 = 0x26, HID_0 = 0x27,

    HID_ENTER = 0x28, HID_ESC = 0x29, HID_BACKSPACE = 0x2A,
    HID_TAB = 0x2B, HID_SPACE = 0x2C,

    HID_RIGHT = 0x4F, HID_LEFT = 0x50, HID_DOWN = 0x51, HID_UP = 0x52,

    // NumLock & Physical Numpad 0-9
    HID_NUMLOCK = 0x53,
    HID_KP_1 = 0x59, HID_KP_2 = 0x5A, HID_KP_3 = 0x5B,
    HID_KP_4 = 0x5C, HID_KP_5 = 0x5D, HID_KP_6 = 0x5E,
    HID_KP_7 = 0x5F, HID_KP_8 = 0x60, HID_KP_9 = 0x61,
    HID_KP_0 = 0x62
};

static bool s_initialized = false;
static bool s_keys[256];
static bool s_prev_keys[256];
static uint8_t s_mkey = 0; // Bit 0: LCtrl, Bit 1: LShift, Bit 2: LAlt, Bit 6: RAlt

static bool s_hybrid_numpad_toggle = false;

static float s_mouse_sens = 1.0f;
static float s_aim_sens = 0.65f;
static bool s_invert_y = false;

static float s_smooth_dx = 0.0f;
static float s_smooth_dy = 0.0f;

static inline bool key_down(uint8_t code) {
    return s_keys[code];
}

static inline bool key_pressed(uint8_t code) {
    return s_keys[code] && !s_prev_keys[code];
}

static inline int16_t clamp_stick(float v) {
    if (v > 127.0f) return 127;
    if (v < -128.0f) return -128;
    return (int16_t)v;
}

static void load_kbm_ini(const char* usrdir_path) {
    if (!usrdir_path) return;
    char path[256];
    snprintf(path, sizeof(path), "%s/kbm.ini", usrdir_path);

    FILE* f = fopen(path, "r");
    if (!f) return;

    char line[128];
    while (fgets(line, sizeof(line), f)) {
        float val = 0.0f;
        int ival = 0;
        if (sscanf(line, "mouse_sens=%f", &val) == 1 && val > 0.05f && val < 10.0f) {
            s_mouse_sens = val;
        } else if (sscanf(line, "aim_sens=%f", &val) == 1 && val > 0.05f && val < 10.0f) {
            s_aim_sens = val;
        } else if (sscanf(line, "invert_y=%d", &ival) == 1) {
            s_invert_y = (ival != 0);
        } else if (sscanf(line, "hybrid_numpad=%d", &ival) == 1) {
            s_hybrid_numpad_toggle = (ival != 0);
        }
    }
    fclose(f);
}

void ps3_kbm_init(const char* usrdir_path) {
    if (s_initialized) return;

    memset(s_keys, 0, sizeof(s_keys));
    memset(s_prev_keys, 0, sizeof(s_prev_keys));

    ioKbInit(1);
    ioKbSetCodeType(0, KB_CODETYPE_RAW);
    ioKbSetReadMode(0, KB_RMODE_INPUTCHAR);

    ioMouseInit(1);

    load_kbm_ini(usrdir_path);
    s_initialized = true;
}

void ps3_kbm_shutdown(void) {
    if (!s_initialized) return;
    ioKbEnd();
    ioMouseEnd();
    s_initialized = false;
}

void ps3_kbm_set_sensitivity(float sens) {
    if (sens < 0.1f) sens = 0.1f;
    if (sens > 5.0f) sens = 5.0f;
    s_mouse_sens = sens;
}

float ps3_kbm_get_sensitivity(void) {
    return s_mouse_sens;
}

void ps3_kbm_update(bool in_menu, bool in_vehicle, bool in_1st_aim, bool allow_rmb_aim, PS3KBMState* out) {
    if (!out) return;
    memset(out, 0, sizeof(PS3KBMState));
    if (!s_initialized) return;

    memcpy(s_prev_keys, s_keys, sizeof(s_keys));

    // --- 1. Poll USB Keyboard ---
    KbInfo kb_info;
    if (ioKbGetInfo(&kb_info) == 0 && kb_info.status[0] != 0) {
        KbData kb_data;
        if (ioKbRead(0, &kb_data) == 0 && kb_data.nb_keycode > 0) {
            memset(s_keys, 0, sizeof(s_keys));
            s_mkey = kb_data.mkey._KbMkeyU.mkeys;

            for (int i = 0; i < kb_data.nb_keycode; i++) {
                uint16_t code = kb_data.keycode[i] & 0xFF;
                if (code > 0 && code < 256) {
                    s_keys[code] = true;
                }
            }
        }
    } else {
        memset(s_keys, 0, sizeof(s_keys));
        s_mkey = 0;
    }

    // --- 2. Hybrid Numpad 0-9 Resolver ---
    // Toggle hybrid mode with NumLock, or hold Right Alt (0x40) temporarily
    if (key_pressed(HID_NUMLOCK)) {
        s_hybrid_numpad_toggle = !s_hybrid_numpad_toggle;
    }
    bool ralt_held = (s_mkey & 0x40) != 0;
    bool use_top_row_as_numpad = s_hybrid_numpad_toggle || ralt_held;
    out->hybrid_numpad_active = use_top_row_as_numpad;

    // Physical Numpad 0-9 always works
    out->numpad[0] = key_down(HID_KP_0);
    out->numpad[1] = key_down(HID_KP_1);
    out->numpad[2] = key_down(HID_KP_2);
    out->numpad[3] = key_down(HID_KP_3);
    out->numpad[4] = key_down(HID_KP_4);
    out->numpad[5] = key_down(HID_KP_5);
    out->numpad[6] = key_down(HID_KP_6);
    out->numpad[7] = key_down(HID_KP_7);
    out->numpad[8] = key_down(HID_KP_8);
    out->numpad[9] = key_down(HID_KP_9);

    // Hybrid Top-Row 0-9 fallback when active
    if (use_top_row_as_numpad) {
        out->numpad[0] |= key_down(HID_0);
        out->numpad[1] |= key_down(HID_1);
        out->numpad[2] |= key_down(HID_2);
        out->numpad[3] |= key_down(HID_3);
        out->numpad[4] |= key_down(HID_4);
        out->numpad[5] |= key_down(HID_5);
        out->numpad[6] |= key_down(HID_6);
        out->numpad[7] |= key_down(HID_7);
        out->numpad[8] |= key_down(HID_8);
        out->numpad[9] |= key_down(HID_9);
    }

    // --- 3. Poll USB Mouse ---
    mouseInfo m_info;
    float raw_dx = 0.0f, raw_dy = 0.0f;
    if (ioMouseGetInfo(&m_info) == 0 && m_info.status[0] != 0) {
        mouseData m_data;
        if (ioMouseRead(0, &m_data) == 0 && m_data.update != 0) {
            raw_dx = (float)m_data.x_axis;
            raw_dy = (float)m_data.y_axis;
            out->mouse_wheel = m_data.wheel;
            out->mouse_lmb = (m_data.buttons & 0x01) != 0;
            out->mouse_rmb = (m_data.buttons & 0x02) != 0;
            out->mouse_mmb = (m_data.buttons & 0x04) != 0;
        }
    }

    if (raw_dx > 60.0f) raw_dx = 60.0f;
    if (raw_dx < -60.0f) raw_dx = -60.0f;
    if (raw_dy > 60.0f) raw_dy = 60.0f;
    if (raw_dy < -60.0f) raw_dy = -60.0f;

    float active_sens = in_1st_aim ? (s_mouse_sens * s_aim_sens) : s_mouse_sens;
    s_smooth_dx = (s_smooth_dx * 0.25f) + (raw_dx * active_sens * 0.75f);
    s_smooth_dy = (s_smooth_dy * 0.25f) + (raw_dy * active_sens * 0.75f);
    if (fabsf(s_smooth_dx) < 0.05f) s_smooth_dx = 0.0f;
    if (fabsf(s_smooth_dy) < 0.05f) s_smooth_dy = 0.0f;

    out->mouse_dx = s_smooth_dx;
    out->mouse_dy = s_invert_y ? -s_smooth_dy : s_smooth_dy;

    // --- 4. PC Cheats Buffer (A-Z when not in menu) ---
    if (!in_menu) {
        for (uint8_t c = HID_A; c <= HID_Z; c++) {
            if (key_pressed(c) && out->cheat_count < 16) {
                out->cheat_chars[out->cheat_count++] = (char)('A' + (c - HID_A));
            }
        }
    }

    // --- 5. Pause Menu Controls (Edge-triggered Enter/Space lock) ---
    if (key_pressed(HID_ESC)) {
        out->start = true;
        out->active = true;
    }

    if (in_menu) {
        if (key_pressed(HID_UP) || key_pressed(HID_W))    out->dpad_up = true;
        if (key_pressed(HID_DOWN) || key_pressed(HID_S))  out->dpad_down = true;
        if (key_pressed(HID_LEFT) || key_pressed(HID_A))  out->dpad_left = true;
        if (key_pressed(HID_RIGHT) || key_pressed(HID_D)) out->dpad_right = true;
        if (key_pressed(HID_ENTER) || key_pressed(HID_SPACE)) out->cross = true;
        if (key_pressed(HID_BACKSPACE)) out->triangle = true;

        if (out->dpad_up || out->dpad_down || out->dpad_left || out->dpad_right || out->cross || out->triangle) {
            out->active = true;
        }
        return;
    }

    // --- 6. Movement (WASD + Arrows) ---
    int move_x = 0, move_y = 0;
    if (key_down(HID_A) || key_down(HID_LEFT))  move_x -= 127;
    if (key_down(HID_D) || key_down(HID_RIGHT)) move_x += 127;
    if (key_down(HID_W) || key_down(HID_UP))    move_y -= 127;
    if (key_down(HID_S) || key_down(HID_DOWN))  move_y += 127;

    out->lx = (int16_t)move_x;
    out->ly = (int16_t)move_y;

    // --- 7. Vehicle vs On-Foot Bindings (using Hybrid numpad[0..9]) ---
    bool lshift = (s_mkey & 0x02) != 0;
    bool lctrl  = (s_mkey & 0x01) != 0;

    if (in_vehicle) {
        if (key_down(HID_W) || key_down(HID_UP))    out->cross = true;    // Accelerate
        if (key_down(HID_S) || key_down(HID_DOWN))  out->square = true;   // Brake / Reverse
        if (key_down(HID_SPACE))                    out->r1 = true;       // Handbrake
        if (key_down(HID_F) || key_down(HID_ENTER)) out->triangle = true; // Exit vehicle
        if (key_down(HID_H) || lshift)              out->l3 = true;       // Horn / Siren
        if (key_down(HID_Q))                        out->l2 = true;       // Look Left
        if (key_down(HID_E))                        out->r2 = true;       // Look Right
        if (key_down(HID_R) || out->numpad[0])      out->dpad_up = true;  // Radio
        if (key_down(HID_C) || key_down(HID_V))     out->select = true;   // Camera mode
        if (out->mouse_lmb || lctrl || out->numpad[0]) out->circle = true;// Fire / Tank cannon
        if (out->numpad[5] || key_down(HID_TAB))    out->r3 = true;       // Sub-mission

        // Hybrid Numpad 4/6/8/2/9 -> Right Stick (Rhino Turret & Dodo Pitch)
        int16_t r_x = 0, r_y = 0;
        if (out->numpad[4]) r_x -= 127; // Turret Left
        if (out->numpad[6]) r_x += 127; // Turret Right / Dodo Pitch Up
        if (out->numpad[8] || out->numpad[9]) r_y -= 127; // Turret Up / Dodo Pitch Down
        if (out->numpad[2]) r_y += 127; // Turret Down
        if (r_x != 0) out->rx = r_x;
        if (r_y != 0) out->ry = r_y;
    } else {
        // On-Foot
        if (key_down(HID_SPACE) || lshift)          out->cross = true;    // Sprint
        if (key_down(HID_E) || out->numpad[0])      out->square = true;   // Jump
        if (key_down(HID_F) || key_down(HID_ENTER)) out->triangle = true; // Enter vehicle
        if (out->mouse_lmb || lctrl)                out->circle = true;   // Fire / Attack
        if (key_down(HID_C) || key_down(HID_V))     out->select = true;   // Change camera

        if (out->mouse_rmb && allow_rmb_aim) {
            out->r1 = true;
        }

        if (in_1st_aim) {
            if (out->mouse_wheel > 0 || out->numpad[9]) out->square = true; // Zoom In
            if (out->mouse_wheel < 0 || out->numpad[3]) out->cross = true;  // Zoom Out
        } else {
            if (out->mouse_wheel > 0 || key_down(HID_Q) || out->numpad[7]) out->l2 = true; // Prev Weapon
            if (out->mouse_wheel < 0 || key_down(HID_R) || out->numpad[9]) out->r2 = true; // Next Weapon
        }

        if (out->mouse_mmb || out->numpad[5]) out->r3 = true; // Look Behind
    }

    // Mouse delta to Right Stick (only if Numpad isn't actively steering turret/dodo)
    if (out->rx == 0 && out->ry == 0 && (out->mouse_dx != 0.0f || out->mouse_dy != 0.0f)) {
        out->rx = clamp_stick(out->mouse_dx * 6.0f);
        out->ry = clamp_stick(out->mouse_dy * 6.0f);
    }

    bool any_numpad = false;
    for (int i = 0; i < 10; i++) {
        if (out->numpad[i]) { any_numpad = true; break; }
    }

    if (any_numpad || move_x != 0 || move_y != 0 || out->mouse_dx != 0.0f || out->mouse_dy != 0.0f ||
        out->mouse_lmb || out->mouse_rmb || out->mouse_wheel != 0 ||
        out->cross || out->circle || out->square || out->triangle ||
        out->l1 || out->r1 || out->l2 || out->r2 || out->l3 || out->r3 || out->select) {
        out->active = true;
    }
}
