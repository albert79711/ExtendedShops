// ExtendedShops - the part of vise-menu's extension ABI we use.
//
// Mirrors `vise_menu_ext_v1` from VISE 0.3.1 plugins/vise-menu/src/
// plugin_menu_registry.hpp (MIT, github.com/letilav0/VISE). vise-menu.asi
// exports `vise_menu_get_ext_v1()`, which returns this append-only table.
#pragma once

#include <vise.h>

#include <cstdint>

extern "C" {

typedef uint64_t vise_menu_ext_handle_t;
typedef void(VISE_CALL* vise_menu_action_fn)(void* user);
typedef void(VISE_CALL* vise_menu_toggle_fn)(void* user, int32_t enabled);

typedef struct vise_menu_ext_v1 {
    uint32_t size;
    uint16_t abi_major;
    uint16_t abi_minor;
    vise_status_t(VISE_CALL* register_submenu)(const char* page_id, const char* title,
                                               const char* description, vise_menu_ext_handle_t* out);
    vise_status_t(VISE_CALL* unregister_submenu)(vise_menu_ext_handle_t handle);
    vise_status_t(VISE_CALL* register_action)(const char* page_id, const char* label, const char* description,
                                              vise_menu_action_fn fn, void* user, vise_menu_ext_handle_t* out);
    vise_status_t(VISE_CALL* register_toggle)(const char* page_id, const char* label, const char* description,
                                              int32_t initial_value, vise_menu_toggle_fn fn, void* user,
                                              vise_menu_ext_handle_t* out);
    vise_status_t(VISE_CALL* unregister_item)(vise_menu_ext_handle_t handle);
    vise_status_t(VISE_CALL* set_toggle_state)(vise_menu_ext_handle_t handle, int32_t enabled);
    // ABI 1.1 (VISE 0.4.0): 1 while the vise-menu overlay is open. Check `size` covers it before calling.
    int32_t(VISE_CALL* is_menu_open)(void);
} vise_menu_ext_v1;

typedef const vise_menu_ext_v1*(VISE_CALL* vise_menu_get_ext_v1_fn)(void);

} // extern "C"
