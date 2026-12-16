#pragma once
#include <stdint.h>
#include <stdbool.h>

struct PS3KBMState {
    bool active;

    // Normalized sticks (-128 to +127, 0 = center)
    int16_t lx, ly;
    int16_t rx, ry;

    // Digital buttons (PS3 pad bitmask style)
    bool cross, circle, square, triangle;
    bool l1, r1, l2, r2, l3, r3;
    bool start, select;
    bool dpad_up, dpad_down, dpad_left, dpad_right;

    // Hybrid Numpad 0-9 state (Physical KP 0-9 + Hybrid Top-Row 0-9)
    bool numpad[10];
    bool hybrid_numpad_active;

    // Raw mouse deltas for PC-style camera / 1st-person aim
    float mouse_dx;
    float mouse_dy;
    int8_t mouse_wheel;
    bool mouse_lmb;
    bool mouse_rmb;
    bool mouse_mmb;

    // PC Cheat character ring buffer
    char cheat_chars[16];
    int cheat_count;
};

void ps3_kbm_init(const char* usrdir_path);
void ps3_kbm_shutdown(void);
void ps3_kbm_update(bool in_menu, bool in_vehicle, bool in_1st_aim, bool allow_rmb_aim, PS3KBMState* out);

void ps3_kbm_set_sensitivity(float sens);
float ps3_kbm_get_sensitivity(void);
