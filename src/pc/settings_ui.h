#ifndef SETTINGS_UI_H
#define SETTINGS_UI_H

#include <stdbool.h>

#ifdef __cplusplus
extern "C" {
#endif

bool settings_ui_validate_rom(const char *path);
bool settings_ui_require_rom(void);
void settings_ui_show(void *parent_hwnd);

#ifdef __cplusplus
}
#endif

#endif
