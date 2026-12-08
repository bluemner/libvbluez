/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */

#include <dlfcn.h>
#include <errno.h>
#include <stdio.h>
#include "vbluez-plugin.h"

int vbluez_plugin_load(
    const char *so_path,
    const char *adapter_path,
    vbluez_loaded_plugin_t *out_plugin)
{
    if (!so_path || !out_plugin)
        return -EINVAL;

    dlerror(); /* Clear previous errors */
    void *handle = dlopen(so_path, RTLD_NOW | RTLD_LOCAL);
    if (!handle)
    {
        fprintf(stderr, "dlopen(%s) failed: %s\n", so_path, dlerror());
        return -ELIBACC;
    }

    vbluez_plugin_create_fn create_fn =
        (vbluez_plugin_create_fn)dlsym(handle, VBLUEZ_PLUGIN_INIT_SYMBOL);
    const char *err = dlerror();
    if (err || !create_fn)
    {
        fprintf(stderr, "dlsym(%s) failed: %s\n", VBLUEZ_PLUGIN_INIT_SYMBOL, err ? err : "NULL");
        dlclose(handle);
        return -ENOSYS;
    }

    vbluez_profile *profile = create_fn(adapter_path);
    if (!profile)
    {
        dlclose(handle);
        return -ENOMEM;
    }

    out_plugin->dl_handle = handle;
    out_plugin->profile = profile;
    return 0;
}

void vbluez_plugin_unload(vbluez_loaded_plugin_t *plugin)
{
    if (!plugin)
        return;

    /* Always free the profile BEFORE dlclose() so vtables/strings remain valid during cleanup */
    if (plugin->profile)
    {
        vbluez_profile_free(plugin->profile);
        plugin->profile = NULL;
    }

    if (plugin->dl_handle)
    {
        dlclose(plugin->dl_handle);
        plugin->dl_handle = NULL;
    }
}
