/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#include <stdlib.h>
#include <stdio.h>
#include "vbluez.h"
#include "vbluez-advertisement.h"
#include "vbluez-gatt.register.h"
#include "vbluez-gatt.events.h"
#include "service/vbluez-dbus-client.h"

int vbluez_new(vbluez_t **ret)
{
    vbluez_t *ptr = calloc(1, sizeof(vbluez_t));
    if (!ptr)
        return -ENOMEM;
    ptr->active_profile = -1;
    ptr->profiles_count = 0;
    *ret = ptr;
    return 0; 
}

void vbluez_deactivate_profile(vbluez_t *vbluez){
    if(!vbluez || vbluez->active_profile < 0) return;
    vbluez_profile* profile = vbluez->profiles[vbluez->active_profile];
    vbluez_profile_unregister(profile);
    vbluez->active_profile = -1;
    if(profile->use_local_macaddress){
        vbluez_dbus_reset_macaddress(profile->internal.bus, profile->advertisement->adapter);
    }
}

int8_t vbluez_activate_profile(vbluez_t *vbluez, int8_t index)
{
    if (!vbluez || index < 0 || index >= vbluez->profiles_count)
    {
        return -EINVAL;
    }
    /* If called before vbluez_init(), just record which profile should start active */
    if (!vbluez->internal.bus)
    {
        vbluez->active_profile = index;
        return 0;
    }
    if (vbluez->active_profile == index &&
        vbluez->profiles[index]->internal.is_registered)
    {
        return 0;
    }
    vbluez_deactivate_profile(vbluez);
    vbluez_profile* profile = vbluez->profiles[index];
    if(profile->use_local_macaddress){
        vbluez_dbus_set_macaddress(profile->internal.bus, profile->advertisement->adapter, profile->macaddress);
        int wait_r = vbluez_wait_adapter_ready(profile->internal.bus, profile->advertisement->adapter, 3000);
        if (wait_r < 0) {
            log_info("Adapter %s not ready after MAC change: %s",
                     profile->advertisement->adapter, strerror(-wait_r));
        }
    }
    int r = vbluez_profile_register(profile);
    if (r < 0)
    {
        return r;
    }
    vbluez->active_profile = index;
    return 0;
}

int vbluez_init(vbluez_t *vbluez)
{
    int r;
    if (!vbluez)
        return -EINVAL;
    if (vbluez->profiles_count == 0)
    {
        log_error("🚨 Cannot initialize vbluez: no profiles added\n");
        return -EINVAL;
    }

    if (!vbluez->internal.bus)
    {
        r = sd_bus_default_system(&vbluez->internal.bus);
        if (r < 0)
        {
            log_error("🚨 Failed to connect to System D-Bus: %s\n", strerror(-r));
            return r;
        }
    }
    /* Default to profile 0 if the caller hasn't selected an initial index */
    int target = (vbluez->active_profile >= 0) ? vbluez->active_profile : 0;
  

    for(int i=0; i < vbluez->profiles_count; i++){
        vbluez_profile * profile = vbluez->profiles[i];
        profile->internal.bus = vbluez->internal.bus;
        profile->advertisement->internal.bus = vbluez->internal.bus;
    }

    vbluez->active_profile = -1;
    r = vbluez_activate_profile(vbluez, target);
    if (r < 0)
    {
        vbluez_destroy(vbluez);
        return r;
    }
    return 0;
    
//     vbluez_register_services(&vbluez->config);
//     r = vbluez_register_advertisement_object(&vbluez->advertisement);
//     if (r < 0)
//     {
//         goto fail_vbluez_start;
//     }

//     // r = vbluez_register_gatt_application(&vbluez->config);
//     // if (r < 0) {  goto fail_vbluez_start; }
//     // r = vbluez_register_advertisement(&vbluez->advertisement);
//     // if (r < 0) {  goto fail_vbluez_start; }

//     r = vbluez_register_gatt_application_async(&vbluez->config, &vbluez->advertisement);
//     if (r <= 0)
//     {
//         goto fail_vbluez_start;
//     }

//     return 0;

// fail_vbluez_start:
//     vbluez_unregister_gatt_application(&vbluez->config);
//     vbluez_unregister(&vbluez->config);
//     vbluez_unregister_advertisement_object(&vbluez->advertisement);
//     return r;
}

int8_t vbluez_add_profile(vbluez_t *vbluez, vbluez_profile *profile)
{
    if (!vbluez || !profile)
        return -EINVAL;

    int r = vbluez_profile_validate(profile);
    if (r < 0)
        return r;

    vbluez_profile **grown = realloc(
        vbluez->profiles,
        (vbluez->profiles_count + 1) * sizeof(vbluez_profile *));
    if (!grown)
        return -ENOMEM;

    vbluez->profiles = grown;
    vbluez->profiles[vbluez->profiles_count] = profile;
    int8_t new_index = (int8_t)vbluez->profiles_count;
    vbluez->profiles_count++;
    log_debug("🟢 Added Profile[%d]: %s %s\n", new_index, profile->name, profile->macaddress);
    return new_index;
}

int8_t vbluez_activate_profile_by_name(vbluez_t *vbluez, const char *name)
{
    if (!vbluez || !name)
        return -EINVAL;
    for (int8_t i = 0; i < vbluez->profiles_count; i++)
    {
        if (vbluez->profiles[i]->name &&
            strcmp(vbluez->profiles[i]->name, name) == 0)
        {
            return vbluez_activate_profile(vbluez, i);
        }
    }
    log_error("🚨 Profile not found: %s\n", name);
    return -ENOENT;
}

vbluez_profile *vbluez_get_active_profile(const vbluez_t *vbluez)
{
    if (!vbluez || vbluez->active_profile < 0 ||
        vbluez->active_profile >= vbluez->profiles_count)
    {
        return nullptr;
    }
    return vbluez->profiles[vbluez->active_profile];
}

int vbluez_get_active_notify_fd(const vbluez_t *vbluez)
{
    vbluez_profile *profile = vbluez_get_active_profile(vbluez);
    if (!profile || !profile->application)
        return -ENOTCONN;

    vbluez_gatt_application *app = profile->application;
    for (size_t s = 0; s < app->services_size; s++)
    {
        vbluez_gatt_service *svc = app->services[s];
        if (!svc) continue;

        for (size_t c = 0; c < svc->characteristics_size; c++)
        {
            vbluez_gatt_characteristic *chr = svc->characteristics[c];
            int fd = vbluez_get_notify_fd(chr ? chr->info : NULL);
            if (fd >= 0)
                return fd;
        }
    }

    return -ENOTCONN;
}

int vbluez_get_active_write_fd(const vbluez_t *vbluez)
{
    vbluez_profile *profile = vbluez_get_active_profile(vbluez);
    if (!profile || !profile->application)
        return -ENOTCONN;

    vbluez_gatt_application *app = profile->application;
    for (size_t s = 0; s < app->services_size; s++)
    {
        vbluez_gatt_service *svc = app->services[s];
        if (!svc) continue;

        for (size_t c = 0; c < svc->characteristics_size; c++)
        {
            vbluez_gatt_characteristic *chr = svc->characteristics[c];
            int fd = vbluez_get_write_fd(chr ? chr->info : NULL);
            if (fd >= 0)
                return fd;
        }
    }

    return -ENOTCONN;
}

void vbluez_destroy(vbluez_t *vbluez)
{
    if(!vbluez) return;
    vbluez_deactivate_profile(vbluez);
    if (!vbluez->internal.bus)
        return;
    sd_bus_close(vbluez->internal.bus);
    vbluez->internal.bus = sd_bus_unref(vbluez->internal.bus);
}

void vbluez_free(vbluez_t *vbluez)
{
    if (!vbluez)
        return;
    vbluez_destroy(vbluez);
    for (int8_t i =0; i < vbluez->profiles_count; i++)
    {
        vbluez_profile_free(vbluez->profiles[i]);
    }
    free(vbluez->profiles);
    free(vbluez);
}
