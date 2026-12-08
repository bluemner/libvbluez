/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#ifndef __LIB_V_BLUEZ_PLUGIN_H__
#define __LIB_V_BLUEZ_PLUGIN_H__

#include "vbluez-gatt.h"

#define VBLUEZ_PLUGIN_INIT_SYMBOL "vbluez_plugin_create_profile"

/**
 * Every profile .so exports this single function using only core vbluez types.
 * No vbluez-hid.h dependency required.
 */
typedef vbluez_profile *(*vbluez_plugin_create_fn)(const char *adapter_path);

typedef struct vbluez_loaded_plugin {
    void *dl_handle;
    vbluez_profile *profile;
} vbluez_loaded_plugin_t;

int vbluez_plugin_load(
    const char *so_path,
    const char *adapter_path,
    vbluez_loaded_plugin_t *out_plugin
);

void vbluez_plugin_unload(vbluez_loaded_plugin_t *plugin);

#endif
