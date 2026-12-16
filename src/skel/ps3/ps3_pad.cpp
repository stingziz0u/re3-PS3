#include "ps3_kbm.h"
#include "Frontend.h"
#include "World.h"
#include "PlayerPed.h"
#include "Camera.h"
#include "Pad.h"
#include "WeaponType.h"

static PS3KBMState g_kbm_state;
static bool g_kbm_booted = false;
static double g_virtual_cursor_x = 0.0;
static double g_virtual_cursor_y = 0.0;

// Call inside your PS3 pad init or first poll:
static void ps3_pad_ensure_kbm_init(void) {
    if (!g_kbm_booted) {
        ps3_kbm_init("/dev_hdd0/game/RE3PS3000/USRDIR");
        g_kbm_booted = true;
    }
}

// Call inside your main pad update function (after reading DS3 padData):
static void ps3_pad_apply_kbm(CPad* pad) {
    ps3_pad_ensure_kbm_init();

    bool in_menu = FrontEndMenuManager.m_bMenuActive;
    CPlayerPed* player = FindPlayerPed();
    bool in_vehicle = (player && player->InVehicle());

    // re3-specific 1st-person aim & RMB weapon checks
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

    ps3_kbm_update(in_menu, in_vehicle, in_1st_aim, allow_rmb_aim, &g_kbm_state);

    // Feed PC Cheats directly to re3 Pad buffer
    if (pad && g_kbm_state.cheat_count > 0) {
        for (int i = 0; i < g_kbm_state.cheat_count; i++) {
            pad->AddToPCCheatString(g_kbm_state.cheat_chars[i]);
        }
    }

    // Accumulate virtual cursor for glfwGetCursorPos hook
    g_virtual_cursor_x += (double)g_kbm_state.mouse_dx;
    g_virtual_cursor_y += (double)g_kbm_state.mouse_dy;

    if (!g_kbm_state.active || !pad) return;

    // Merge Left Stick only if KBM movement keys are pressed
    if (g_kbm_state.lx != 0) pad->NewState.LeftStickX = g_kbm_state.lx;
    if (g_kbm_state.ly != 0) pad->NewState.LeftStickY = g_kbm_state.ly;

    // Merge Right Stick only if mouse moved
    if (g_kbm_state.rx != 0) pad->NewState.RightStickX = g_kbm_state.rx;
    if (g_kbm_state.ry != 0) pad->NewState.RightStickY = g_kbm_state.ry;

    // Merge Buttons (OR with DS3 so DS3 keeps working simultaneously)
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

// GLFW Mouse Hooks for re3's native PC mouse camera / 1st-person aim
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
