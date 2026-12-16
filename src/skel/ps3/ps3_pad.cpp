#include "common.h"
#include "Pad.h"
#include "Frontend.h"
#include "World.h"
#include "PlayerPed.h"
#include "Camera.h"
#include "WeaponType.h"
#include "ps3_kbm.h"

#include <io/pad.h>
#include <string.h>

static bool g_pad_inited = false;
static bool g_kbm_inited = false;
static PS3KBMState g_kbm_state;

static double g_virtual_cursor_x = 640.0;
static double g_virtual_cursor_y = 360.0;

static inline int16_t ps3_axis_to_re3(uint16_t raw) {
    // PSL1GHT analog range: 0..255 (128 = center) -> re3 range: -128..127
    int val = (int)raw - 128;
    if (val > -16 && val < 16) return 0; // Deadzone
    if (val > 127) val = 127;
    if (val < -128) val = -128;
    return (int16_t)val;
}

void ps3_pad_init(void) {
    if (!g_pad_inited) {
        ioPadInit(7);
        g_pad_inited = true;
    }
    if (!g_kbm_inited) {
        ps3_kbm_init("/dev_hdd0/game/RE3PS3000/USRDIR");
        g_kbm_inited = true;
    }
}

void ps3_pad_shutdown(void) {
    if (g_kbm_inited) {
        ps3_kbm_shutdown();
        g_kbm_inited = false;
    }
    if (g_pad_inited) {
        ioPadEnd();
        g_pad_inited = false;
    }
}

void ps3_pad_update(CPad* pad) {
    if (!pad) return;
    if (!g_pad_inited || !g_kbm_inited) {
        ps3_pad_init();
    }

    pad->OldState = pad->NewState;
    memset(&pad->NewState, 0, sizeof(CControllerState));

    // --- 1. Poll DualShock 3 (Port 0) ---
    padInfo2 pad_info;
    if (ioPadGetInfo2(&pad_info) == 0 && pad_info.port_status[0] != 0) {
        padData pdata;
        if (ioPadGetData(0, &pdata) == 0 && pdata.len > 0) {
            pad->NewState.LeftStickX  = ps3_axis_to_re3(pdata.ANA_L_H);
            pad->NewState.LeftStickY  = ps3_axis_to_re3(pdata.ANA_L_V);
            pad->NewState.RightStickX = ps3_axis_to_re3(pdata.ANA_R_H);
            pad->NewState.RightStickY = ps3_axis_to_re3(pdata.ANA_R_V);

            if (pdata.BTN_CROSS)    pad->NewState.Cross = 255;
            if (pdata.BTN_CIRCLE)   pad->NewState.Circle = 255;
            if (pdata.BTN_SQUARE)   pad->NewState.Square = 255;
            if (pdata.BTN_TRIANGLE) pad->NewState.Triangle = 255;

            if (pdata.BTN_L1)       pad->NewState.LeftShoulder1 = 255;
            if (pdata.BTN_R1)       pad->NewState.RightShoulder1 = 255;
            if (pdata.BTN_L2)       pad->NewState.LeftShoulder2 = 255;
            if (pdata.BTN_R2)       pad->NewState.RightShoulder2 = 255;

            if (pdata.BTN_L3)       pad->NewState.LeftShock = 255;
            if (pdata.BTN_R3)       pad->NewState.RightShock = 255;

            if (pdata.BTN_START)    pad->NewState.Start = 255;
            if (pdata.BTN_SELECT)   pad->NewState.Select = 255;

            if (pdata.BTN_UP)       pad->NewState.DPadUp = 255;
            if (pdata.BTN_DOWN)     pad->NewState.DPadDown = 255;
            if (pdata.BTN_LEFT)     pad->NewState.DPadLeft = 255;
            if (pdata.BTN_RIGHT)    pad->NewState.DPadRight = 255;
        }
    }

    // --- 2. Context checks for re3 (GTA III) ---
    bool in_menu = FrontEndMenuManager.m_bMenuActive;
    CPlayerPed* player = FindPlayerPed();
    bool in_vehicle = (player && player->InVehicle());

    int cam_mode = TheCamera.Cams[TheCamera.ActiveCam].Mode;
    bool in_1st_aim = (cam_mode == CCam::MODE_SNIPER ||
                       cam_mode == CCam::MODE_M16_1STPERSON ||
                       cam_mode == CCam::MODE_ROCKETLAUNCHER);

    bool allow_rmb_aim = true;
    if (player && !in_vehicle) {
        eWeaponType wtype = player->GetWeapon()->m_eWeaponType;
        if (wtype == WEAPONTYPE_SNIPERRIFLE ||
            wtype == WEAPONTYPE_M16 ||
            wtype == WEAPONTYPE_ROCKETLAUNCHER) {
            allow_rmb_aim = true;
        }
    }

    // --- 3. Poll USB Keyboard + Mouse ---
    ps3_kbm_update(in_menu, in_vehicle, in_1st_aim, allow_rmb_aim, &g_kbm_state);

    // Feed PC Cheat characters directly into re3
    if (g_kbm_state.cheat_count > 0) {
        for (int i = 0; i < g_kbm_state.cheat_count; i++) {
            pad->AddToPCCheatString(g_kbm_state.cheat_chars[i]);
        }
    }

    // Update virtual cursor (clamped to 1280x720 in menu)
    g_virtual_cursor_x += (double)g_kbm_state.mouse_dx;
    g_virtual_cursor_y += (double)g_kbm_state.mouse_dy;

    if (in_menu) {
        if (g_virtual_cursor_x < 0.0)    g_virtual_cursor_x = 0.0;
        if (g_virtual_cursor_y < 0.0)    g_virtual_cursor_y = 0.0;
        if (g_virtual_cursor_x > 1280.0) g_virtual_cursor_x = 1280.0;
        if (g_virtual_cursor_y > 720.0)  g_virtual_cursor_y = 720.0;
    }

    // --- 4. Merge KBM into DS3 State (only when KBM is active) ---
    if (!g_kbm_state.active) return;

    if (g_kbm_state.lx != 0) pad->NewState.LeftStickX = g_kbm_state.lx;
    if (g_kbm_state.ly != 0) pad->NewState.LeftStickY = g_kbm_state.ly;
    if (g_kbm_state.rx != 0) pad->NewState.RightStickX = g_kbm_state.rx;
    if (g_kbm_state.ry != 0) pad->NewState.RightStickY = g_kbm_state.ry;

    if (g_kbm_state.cross)      pad->NewState.Cross = 255;
    if (g_kbm_state.circle)     pad->NewState.Circle = 255;
    if (g_kbm_state.square)     pad->NewState.Square = 255;
    if (g_kbm_state.triangle)   pad->NewState.Triangle = 255;

    if (g_kbm_state.l1)         pad->NewState.LeftShoulder1 = 255;
    if (g_kbm_state.r1)         pad->NewState.RightShoulder1 = 255;
    if (g_kbm_state.l2)         pad->NewState.LeftShoulder2 = 255;
    if (g_kbm_state.r2)         pad->NewState.RightShoulder2 = 255;
    if (g_kbm_state.l3)         pad->NewState.LeftShock = 255;
    if (g_kbm_state.r3)         pad->NewState.RightShock = 255;

    if (g_kbm_state.start)      pad->NewState.Start = 255;
    if (g_kbm_state.select)     pad->NewState.Select = 255;

    if (g_kbm_state.dpad_up)    pad->NewState.DPadUp = 255;
    if (g_kbm_state.dpad_down)  pad->NewState.DPadDown = 255;
    if (g_kbm_state.dpad_left)  pad->NewState.DPadLeft = 255;
    if (g_kbm_state.dpad_right) pad->NewState.DPadRight = 255;
}

// --- 5. GLFW Mouse Hooks for re3's PC camera & 1st-person aim ---
extern "C" void glfwGetCursorPos(void* window, double* xpos, double* ypos) {
    (void)window;
    if (xpos) *xpos = g_virtual_cursor_x;
    if (ypos) *ypos = g_virtual_cursor_y;
}

extern "C" int glfwGetMouseButton(void* window, int button) {
    (void)window;
    if (button == 0) return g_kbm_state.mouse_lmb ? 1 : 0;
    if (button == 1) return g_kbm_state.mouse_rmb ? 1 : 0;
    if (button == 2) return g_kbm_state.mouse_mmb ? 1 : 0;
    return 0;
}
