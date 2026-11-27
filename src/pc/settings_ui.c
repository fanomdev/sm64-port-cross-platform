// Native Win32 settings window for the SM64 PC port.
// Provides ROM selection, resolution/fullscreen, rumble and keyboard remapping.
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>
#include <commdlg.h>

#include "configfile.h"
#include "settings_ui.h"

extern void sm64_apply_window_settings(unsigned int w, unsigned int h, bool fullscreen);

#define CONFIG_FILE "sm64config.txt"

enum {
    ID_ROM_EDIT = 100,
    ID_ROM_BROWSE,
    ID_RES_COMBO,
    ID_WIDTH_EDIT,
    ID_HEIGHT_EDIT,
    ID_FULLSCREEN,
    ID_VIBRATION,
    ID_KEY_BASE = 200,
    ID_SAVE = 300,
    ID_CANCEL,
    ID_RESET,
    ID_PROMPT_EDIT = 400,
    ID_PROMPT_BROWSE,
    ID_PROMPT_START,
    ID_PROMPT_QUIT
};

#define KEY_COUNT 13

static const char *const g_key_labels[KEY_COUNT] = {
    "A / Jump", "B / Crouch", "START / Pause", "R", "Z",
    "C Up", "C Down", "C Left", "C Right",
    "Stick Up", "Stick Down", "Stick Left", "Stick Right"
};

static unsigned int *const g_key_vars[KEY_COUNT] = {
    &configKeyA, &configKeyB, &configKeyStart, &configKeyR, &configKeyZ,
    &configKeyCUp, &configKeyCDown, &configKeyCLeft, &configKeyCRight,
    &configKeyStickUp, &configKeyStickDown, &configKeyStickLeft, &configKeyStickRight
};

static const char *const g_presets[] = { "640x480", "960x720", "1280x960", "1920x1080", "Custom" };

static HBRUSH g_dark_brush;
static HBRUSH g_edit_brush;
static HWND g_key_buttons[KEY_COUNT];
static HWND g_rom_edit, g_width_edit, g_height_edit, g_res_combo;
static HWND g_fullscreen, g_vibration;
static int g_capture = -1;
static bool g_done;
static bool g_prompt_mode;
static bool g_prompt_result;
static bool g_active;

static void set_text(HWND h, const char *text) {
    SetWindowTextA(h, text);
}

static void get_text(HWND h, char *buf, int len) {
    GetWindowTextA(h, buf, len);
}

static void key_name(unsigned int scancode, char *out, size_t len) {
    char raw[64];
    if (GetKeyNameTextA((LONG)(scancode << 16), raw, sizeof(raw)) > 0) {
        snprintf(out, len, "%s", raw);
    } else {
        snprintf(out, len, "0x%X", scancode);
    }
}

static void refresh_key_buttons(void) {
    char label[96], name[64];
    for (int i = 0; i < KEY_COUNT; i++) {
        key_name(*g_key_vars[i], name, sizeof(name));
        snprintf(label, sizeof(label), "%s: %s", g_key_labels[i], name);
        set_text(g_key_buttons[i], label);
    }
}

bool settings_ui_validate_rom(const char *path) {
    FILE *f = fopen(path, "rb");
    if (f == NULL) return false;
    char header[16];
    bool valid = false;
    if (fseek(f, 0, SEEK_END) == 0 && ftell(f) == 8388608 &&
        fseek(f, 0x20, SEEK_SET) == 0 && fread(header, 1, 16, f) == 16) {
        valid = (memcmp(header, "SUPER MARIO 64  ", 16) == 0);
    }
    fclose(f);
    return valid;
}

static void browse_for_rom(HWND hwnd, HWND edit) {
    wchar_t wide[MAX_PATH] = L"";
    OPENFILENAMEW ofn;
    memset(&ofn, 0, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hwnd;
    ofn.lpstrFilter = L"N64 ROM (*.z64)\0*.z64\0All files (*.*)\0*.*\0";
    ofn.lpstrFile = wide;
    ofn.nMaxFile = MAX_PATH;
    ofn.Flags = OFN_FILEMUSTEXIST | OFN_PATHMUSTEXIST;
    ofn.lpstrTitle = L"Select your Super Mario 64 (USA) ROM";
    if (GetOpenFileNameW(&ofn)) {
        char path[MAX_PATH];
        WideCharToMultiByte(CP_ACP, 0, wide, -1, path, sizeof(path), NULL, NULL);
        set_text(edit, path);
        if (!g_prompt_mode) {
            strncpy(configRomPath, path, sizeof(configRomPath) - 1);
            configRomPath[sizeof(configRomPath) - 1] = '\0';
        }
    }
}

static void apply_resolution_preset(int index) {
    char w[16], h[16];
    if (index < 0 || index >= 4) return;
    const char *p = g_presets[index];
    const char *x = strchr(p, 'x');
    if (x == NULL) return;
    snprintf(w, sizeof(w), "%.*s", (int)(x - p), p);
    snprintf(h, sizeof(h), "%s", x + 1);
    set_text(g_width_edit, w);
    set_text(g_height_edit, h);
}

static void update_preset_from_edits(void) {
    char w[16], h[16];
    get_text(g_width_edit, w, sizeof(w));
    get_text(g_height_edit, h, sizeof(h));
    char buf[32];
    snprintf(buf, sizeof(buf), "%sx%s", w, h);
    for (int i = 0; i < 4; i++) {
        if (strcmp(buf, g_presets[i]) == 0) {
            SendMessageA(g_res_combo, CB_SETCURSEL, i, 0);
            return;
        }
    }
    SendMessageA(g_res_combo, CB_SETCURSEL, 4, 0);
}

static void save_from_controls(void) {
    char buf[260], w[16], h[16];
    if (!g_prompt_mode) {
        get_text(g_rom_edit, buf, sizeof(buf));
        strncpy(configRomPath, buf, sizeof(configRomPath) - 1);
        configRomPath[sizeof(configRomPath) - 1] = '\0';

        get_text(g_width_edit, w, sizeof(w));
        get_text(g_height_edit, h, sizeof(h));
        configWindowWidth = (unsigned int)strtoul(w, NULL, 10);
        configWindowHeight = (unsigned int)strtoul(h, NULL, 10);
        if (configWindowWidth < 320) configWindowWidth = 320;
        if (configWindowHeight < 240) configWindowHeight = 240;
        if (configWindowWidth > 3840) configWindowWidth = 3840;
        if (configWindowHeight > 2160) configWindowHeight = 2160;
        configFullscreen = (SendMessageW(g_fullscreen, BM_GETCHECK, 0, 0) == BST_CHECKED);
        configVibration = (SendMessageW(g_vibration, BM_GETCHECK, 0, 0) == BST_CHECKED);
    } else {
        HWND prompt_edit = GetDlgItem(GetParent(g_rom_edit), ID_PROMPT_EDIT);
        if (prompt_edit != NULL) {
            get_text(prompt_edit, buf, sizeof(buf));
            strncpy(configRomPath, buf, sizeof(configRomPath) - 1);
            configRomPath[sizeof(configRomPath) - 1] = '\0';
        }
    }
    configfile_save(CONFIG_FILE);
}

static HWND add_control(HWND parent, const char *class, const char *text,
                        int x, int y, int w, int h, int id, DWORD style) {
    return CreateWindowExA(0, class, text, WS_CHILD | WS_VISIBLE | style,
                           x, y, w, h, parent, (HMENU)(intptr_t)id, NULL, NULL);
}

static LRESULT CALLBACK settings_wnd_proc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam) {
    switch (msg) {
        case WM_CREATE: {
            if (g_prompt_mode) {
                add_control(hwnd, "Static", "SUPER MARIO 64 - PC PORT", 20, 20, 480, 30, 0, 0);
                add_control(hwnd, "Static", "Select your own Super Mario 64 (USA) ROM to start the game:",
                            20, 62, 480, 22, 0, 0);
                g_rom_edit = add_control(hwnd, "Edit", configRomPath, 20, 95, 430, 24, ID_PROMPT_EDIT, WS_BORDER | ES_AUTOHSCROLL);
                add_control(hwnd, "Button", "Browse...", 460, 95, 100, 24, ID_PROMPT_BROWSE, 0);
                add_control(hwnd, "Static", "ROM: Super Mario 64 (USA), 8,388,608 bytes",
                            20, 130, 540, 20, 0, 0);
                add_control(hwnd, "Button", "Start Game", 20, 175, 130, 32, ID_PROMPT_START, BS_DEFPUSHBUTTON);
                add_control(hwnd, "Button", "Quit", 165, 175, 100, 32, ID_PROMPT_QUIT, 0);
            } else {
                char buf[32];
                add_control(hwnd, "Static", "SUPER MARIO 64 - SETTINGS", 20, 18, 560, 30, 0, 0);
                add_control(hwnd, "Static", "Game ROM (your own copy is required)", 20, 58, 560, 20, 0, 0);
                g_rom_edit = add_control(hwnd, "Edit", configRomPath, 20, 82, 440, 24, ID_ROM_EDIT, WS_BORDER | ES_AUTOHSCROLL);
                add_control(hwnd, "Button", "Browse...", 470, 82, 100, 24, ID_ROM_BROWSE, 0);

                add_control(hwnd, "Static", "Display", 20, 125, 260, 20, 0, 0);
                g_res_combo = add_control(hwnd, "ComboBox", "", 20, 150, 200, 180, ID_RES_COMBO, CBS_DROPDOWNLIST | WS_VSCROLL);
                for (int i = 0; i < 5; i++)
                    SendMessageA(g_res_combo, CB_ADDSTRING, 0, (LPARAM)g_presets[i]);
                SendMessageA(g_res_combo, CB_SETCURSEL, 0, 0);
                snprintf(buf, sizeof(buf), "%u", configWindowWidth);
                g_width_edit = add_control(hwnd, "Edit", buf, 240, 150, 70, 22, ID_WIDTH_EDIT, WS_BORDER | ES_AUTOHSCROLL);
                snprintf(buf, sizeof(buf), "%u", configWindowHeight);
                g_height_edit = add_control(hwnd, "Edit", buf, 320, 150, 70, 22, ID_HEIGHT_EDIT, WS_BORDER | ES_AUTOHSCROLL);
                add_control(hwnd, "Static", "W", 315, 152, 16, 20, 0, 0);

                g_fullscreen = add_control(hwnd, "Button", "Fullscreen", 400, 150, 170, 24, ID_FULLSCREEN, BS_AUTOCHECKBOX);
                SendMessageW(g_fullscreen, BM_SETCHECK, configFullscreen ? BST_CHECKED : BST_UNCHECKED, 0);
                g_vibration = add_control(hwnd, "Button", "Controller vibration", 400, 180, 170, 24, ID_VIBRATION, BS_AUTOCHECKBOX);
                SendMessageW(g_vibration, BM_SETCHECK, configVibration ? BST_CHECKED : BST_UNCHECKED, 0);

                add_control(hwnd, "Static", "Keyboard - click a button, then press a key (Tab opens settings)",
                            20, 195, 560, 20, 0, 0);
                for (int i = 0; i < KEY_COUNT; i++) {
                    int col = i / 7, row = i % 7;
                    g_key_buttons[i] = add_control(hwnd, "Button", "",
                        20 + col * 280, 220 + row * 30, 260, 26, ID_KEY_BASE + i, 0);
                }
                refresh_key_buttons();
                update_preset_from_edits();

                add_control(hwnd, "Button", "Save & Close", 20, 450, 140, 32, ID_SAVE, BS_DEFPUSHBUTTON);
                add_control(hwnd, "Button", "Cancel", 175, 450, 110, 32, ID_CANCEL, 0);
                add_control(hwnd, "Button", "Reset defaults", 300, 450, 150, 32, ID_RESET, 0);
            }
            return 0;
        }
        case WM_CTLCOLORSTATIC:
            SetTextColor((HDC)wParam, RGB(215, 225, 245));
            SetBkMode((HDC)wParam, TRANSPARENT);
            return (LRESULT)g_dark_brush;
        case WM_CTLCOLOREDIT:
            if (g_edit_brush == NULL) g_edit_brush = CreateSolidBrush(RGB(25, 28, 40));
            SetTextColor((HDC)wParam, RGB(255, 255, 255));
            SetBkColor((HDC)wParam, RGB(25, 28, 40));
            return (LRESULT)g_edit_brush;
        case WM_KEYDOWN: {
            if (g_capture >= 0 && wParam != VK_ESCAPE) {
                unsigned int sc = MapVirtualKeyW((UINT)wParam, MAPVK_VK_TO_VSC);
                if (sc != 0) {
                    *g_key_vars[g_capture] = sc;
                    refresh_key_buttons();
                }
                g_capture = -1;
                return 0;
            }
            if (wParam == VK_ESCAPE) {
                g_capture = -1;
                if (!g_prompt_mode) {
                    configfile_load(CONFIG_FILE);
                    g_done = true;
                    DestroyWindow(hwnd);
                }
                return 0;
            }
            break;
        }
        case WM_COMMAND: {
            int id = LOWORD(wParam);
            if (id >= ID_KEY_BASE && id < ID_KEY_BASE + KEY_COUNT) {
                g_capture = id - ID_KEY_BASE;
                SetFocus(hwnd); // send the next key to this window, not the button
                set_text(g_key_buttons[g_capture], "Press a key...");
            } else if (id == ID_ROM_BROWSE) {
                browse_for_rom(hwnd, g_rom_edit);
            } else if (id == ID_RES_COMBO && HIWORD(wParam) == CBN_SELCHANGE) {
                apply_resolution_preset((int)SendMessageA(g_res_combo, CB_GETCURSEL, 0, 0));
            } else if (id == ID_SAVE) {
                save_from_controls();
                sm64_apply_window_settings(configWindowWidth, configWindowHeight, configFullscreen);
                g_done = true;
                DestroyWindow(hwnd);
            } else if (id == ID_CANCEL) {
                configfile_load(CONFIG_FILE);
                g_done = true;
                DestroyWindow(hwnd);
            } else if (id == ID_RESET) {
                configKeyA = 0x39; configKeyB = 0x2A; configKeyStart = 0x1C;
                configKeyR = 0x13; configKeyZ = 0x1D;
                configKeyCUp = 0x148; configKeyCDown = 0x150;
                configKeyCLeft = 0x14B; configKeyCRight = 0x14D;
                configKeyStickUp = 0x11; configKeyStickDown = 0x1F;
                configKeyStickLeft = 0x1E; configKeyStickRight = 0x20;
                configWindowWidth = 960; configWindowHeight = 720;
                configFullscreen = false; configVibration = true;
                char buf[16];
                snprintf(buf, sizeof(buf), "%u", configWindowWidth); set_text(g_width_edit, buf);
                snprintf(buf, sizeof(buf), "%u", configWindowHeight); set_text(g_height_edit, buf);
                SendMessageW(g_fullscreen, BM_SETCHECK, BST_UNCHECKED, 0);
                SendMessageW(g_vibration, BM_SETCHECK, BST_CHECKED, 0);
                update_preset_from_edits();
                refresh_key_buttons();
            } else if (id == ID_PROMPT_BROWSE) {
                browse_for_rom(hwnd, GetDlgItem(hwnd, ID_PROMPT_EDIT));
            } else if (id == ID_PROMPT_START) {
                char path[260];
                get_text(GetDlgItem(hwnd, ID_PROMPT_EDIT), path, sizeof(path));
                if (!settings_ui_validate_rom(path)) {
                    MessageBoxA(hwnd, "That file is not a Super Mario 64 (USA) ROM.\n"
                        "Expected 8,388,608 bytes with internal name SUPER MARIO 64.",
                        "Invalid ROM", MB_OK | MB_ICONERROR);
                } else {
                    strncpy(configRomPath, path, sizeof(configRomPath) - 1);
                    configRomPath[sizeof(configRomPath) - 1] = '\0';
                    configfile_save(CONFIG_FILE);
                    g_prompt_result = true;
                    g_done = true;
                    DestroyWindow(hwnd);
                }
            } else if (id == ID_PROMPT_QUIT) {
                g_prompt_result = false;
                g_done = true;
                DestroyWindow(hwnd);
            }
            return 0;
        }
        case WM_CLOSE:
            if (g_prompt_mode) {
                g_prompt_result = false;
            } else {
                configfile_load(CONFIG_FILE);
            }
            g_done = true;
            DestroyWindow(hwnd);
            return 0;
        case WM_DESTROY:
            PostQuitMessage(0);
            return 0;
        default:
            return DefWindowProcA(hwnd, msg, wParam, lParam);
    }
    return 0;
}

static bool run_window(bool prompt_mode, HWND parent) {
    if (g_active) return true;
    g_active = true;
    g_done = false;
    g_prompt_mode = prompt_mode;
    g_capture = -1;
    if (prompt_mode) g_prompt_result = false;

    HINSTANCE inst = GetModuleHandle(NULL);
    if (g_dark_brush == NULL) g_dark_brush = CreateSolidBrush(RGB(18, 20, 30));
    WNDCLASSEXA wc;
    memset(&wc, 0, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.lpfnWndProc = settings_wnd_proc;
    wc.hInstance = inst;
    wc.hbrBackground = g_dark_brush;
    wc.lpszClassName = "SM64SettingsWindow";
    RegisterClassExA(&wc);

    int width = prompt_mode ? 590 : 610;
    int height = prompt_mode ? 250 : 500;
    HWND hwnd = CreateWindowExA(WS_EX_DLGMODALFRAME, "SM64SettingsWindow",
        prompt_mode ? "Super Mario 64 - Game ROM Required" : "Super Mario 64 - Settings",
        WS_OVERLAPPED | WS_CAPTION | WS_SYSMENU | WS_VISIBLE,
        CW_USEDEFAULT, CW_USEDEFAULT, width, height, parent, NULL, inst, NULL);

    if (parent != NULL) EnableWindow(parent, FALSE);
    MSG msg;
    while (!g_done && GetMessageA(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessageA(&msg);
    }
    if (parent != NULL) {
        EnableWindow(parent, TRUE);
        SetForegroundWindow(parent);
    }
    g_active = false;
    return prompt_mode ? g_prompt_result : true;
}

bool settings_ui_require_rom(void) {
    if (settings_ui_validate_rom(configRomPath)) return true;
    return run_window(true, NULL);
}

void settings_ui_show(void *parent_hwnd) {
    run_window(false, (HWND)parent_hwnd);
}
