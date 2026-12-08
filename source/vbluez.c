#include "vbluez.h"

static bool is_valid_dbus_path(const char *path)
{
    return path != NULL && path[0] == '/' && path[1] != '\0';
}

/* Verifies that child_path strictly lives under parent_path (e.g. "/app/svc0" under "/app") */
static bool is_direct_child_path(const char *parent_path, const char *child_path)
{
    if (!is_valid_dbus_path(parent_path) || !is_valid_dbus_path(child_path)) {
        return false;
    }
    size_t parent_len = strlen(parent_path);
    if (strncmp(parent_path, child_path, parent_len) != 0) {
        return false;
    }
    if (child_path[parent_len] != '/' || child_path[parent_len + 1] == '\0') {
        return false;
    }
    /* Ensure there are no extra nested slashes (matches split_bluez_path expectations) */
    return strchr(child_path + parent_len + 1, '/') == NULL;
}

int vbluez_validate(const vbluez_t *vbluez)
{
    if (!vbluez) {
        log_error("🚨 Validation failed: vbluez context is NULL\n");
        return -EINVAL;
    }

    /* 1. Validate BLE Advertisement fields */
    if (!is_valid_dbus_path(vbluez->advertisement.adapter)) {
        log_error("🚨 Validation failed: invalid advertisement.adapter path\n");
        return -EINVAL;
    }
    if (!is_valid_dbus_path(vbluez->advertisement.path)) {
        log_error("🚨 Validation failed: invalid advertisement.path\n");
        return -EINVAL;
    }
    if (!vbluez->advertisement.type || vbluez->advertisement.type[0] == '\0') {
        log_error("🚨 Validation failed: advertisement.type is required (e.g. \"peripheral\")\n");
        return -EINVAL;
    }

    /* 2. Validate GATT Application root */
    const vbluez_gatt_application *app = vbluez->config.application;
    if (!app || !app->info) {
        log_error("🚨 Validation failed: config.application or application->info is NULL\n");
        return -EINVAL;
    }
    if (!is_valid_dbus_path(app->info->path)) {
        log_error("🚨 Validation failed: invalid GATT application path\n");
        return -EINVAL;
    }
    if (vbluez->advertisement.application_path &&
        strcmp(vbluez->advertisement.application_path, app->info->path) != 0) {
        log_error("🚨 Validation failed: advertisement.application_path (%s) != application->info->path (%s)\n",
                  vbluez->advertisement.application_path, app->info->path);
        return -EINVAL;
    }
    if (!app->info->bluez_interface) {
        log_error("🚨 Validation failed: application->info->bluez_interface is NULL\n");
        return -EINVAL;
    }
    if (app->services_size > 0 && !app->services) {
        log_error("🚨 Validation failed: application->services is NULL with services_size > 0\n");
        return -EINVAL;
    }

    /* 3. Validate Services -> Characteristics -> Descriptors hierarchy */
    for (size_t i = 0; i < app->services_size; i++) {
        const vbluez_gatt_service *svc = app->services[i];
        if (!svc || !svc->info) {
            log_error("🚨 Validation failed: service[%zu] or its info is NULL\n", i);
            return -EINVAL;
        }
        if (!is_direct_child_path(app->info->path, svc->info->path)) {
            log_error("🚨 Validation failed: service[%zu] path (%s) must be a direct child of %s\n",
                      i, svc->info->path ? svc->info->path : "NULL", app->info->path);
            return -EINVAL;
        }
        if (!svc->info->uuid || !svc->info->bluez_interface || !svc->info->vtable) {
            log_error("🚨 Validation failed: service[%zu] (%s) missing uuid, bluez_interface, or vtable\n",
                      i, svc->info->path);
            return -EINVAL;
        }
        if (svc->characteristics_size > 0 && !svc->characteristics) {
            log_error("🚨 Validation failed: service[%zu]->characteristics is NULL\n", i);
            return -EINVAL;
        }

        for (size_t j = 0; j < svc->characteristics_size; j++) {
            const vbluez_gatt_characteristic *ch = svc->characteristics[j];
            if (!ch || !ch->info) {
                log_error("🚨 Validation failed: service[%zu].char[%zu] or its info is NULL\n", i, j);
                return -EINVAL;
            }
            if (!is_direct_child_path(svc->info->path, ch->info->path)) {
                log_error("🚨 Validation failed: char[%zu] path (%s) must be a direct child of %s\n",
                          j, ch->info->path ? ch->info->path : "NULL", svc->info->path);
                return -EINVAL;
            }
            if (!ch->info->uuid || !ch->info->bluez_interface || !ch->info->vtable) {
                log_error("🚨 Validation failed: char[%zu] (%s) missing uuid, bluez_interface, or vtable\n",
                          j, ch->info->path);
                return -EINVAL;
            }
            if (!ch->info->flags || !ch->info->flags[0]) {
                log_error("🚨 Validation failed: char[%zu] (%s) must define at least one flag\n",
                          j, ch->info->path);
                return -EINVAL;
            }
            if (ch->info->data_size > 0 && !ch->info->data) {
                log_error("🚨 Validation failed: char[%zu] (%s) has data_size > 0 but data is NULL\n",
                          j, ch->info->path);
                return -EINVAL;
            }
            if (ch->descriptors_size > 0 && !ch->descriptors) {
                log_error("🚨 Validation failed: char[%zu]->descriptors is NULL\n", j);
                return -EINVAL;
            }

            for (size_t k = 0; k < ch->descriptors_size; k++) {
                const vbluez_gatt_descriptor *desc = ch->descriptors[k];
                if (!desc || !desc->info) {
                    log_error("🚨 Validation failed: char[%zu].desc[%zu] or its info is NULL\n", j, k);
                    return -EINVAL;
                }
                if (!is_direct_child_path(ch->info->path, desc->info->path)) {
                    log_error("🚨 Validation failed: desc[%zu] path (%s) must be a direct child of %s\n",
                              k, desc->info->path ? desc->info->path : "NULL", ch->info->path);
                    return -EINVAL;
                }
                if (!desc->info->uuid || !desc->info->bluez_interface || !desc->info->vtable) {
                    log_error("🚨 Validation failed: desc[%zu] (%s) missing uuid, bluez_interface, or vtable\n",
                              k, desc->info->path);
                    return -EINVAL;
                }
            }
        }
    }

    return 0;
}


vbluez_t* vbluez_new(){
    _cleanup_vbluez_ vbluez_t* ptr = calloc(1, sizeof(vbluez_t));
    return TAKE_PTR(ptr);
}


int vbluez_init(vbluez_t *vbluez)
{
    int r;
    r = vbluez_validate(vbluez);
    if (r < 0) {
        return r;
    }

    r = sd_bus_default_system(&vbluez->internal.bus);
    if (r < 0)
    {
        fprintf(stderr, "🚨 Failed to connect to System D-Bus: %s\n", strerror(-r));
        return r;
    }

    vbluez->config.internal.bus = vbluez->internal.bus;
    vbluez->advertisement.internal.bus = vbluez->internal.bus;    
    vbluez->config.adapter_path = vbluez->advertisement.adapter;

    vbluez_register_services(&vbluez->config);
    r = vbluez_register_advertisement_object(&vbluez->advertisement);
    if (r < 0) {  goto fail_vbluez_start; }

    // r = vbluez_register_gatt_application(&vbluez->config);
    // if (r < 0) {  goto fail_vbluez_start; }
    // r = vbluez_register_advertisement(&vbluez->advertisement);
    // if (r < 0) {  goto fail_vbluez_start; }

    r = vbluez_register_gatt_application_async(&vbluez->config, &vbluez->advertisement);
    if (r <= 0) { goto fail_vbluez_start; }


    return 0; 

fail_vbluez_start:
    vbluez_unregister_gatt_application(&vbluez->config);
    vbluez_unregister(&vbluez->config);
    vbluez_unregister_advertisement_object(&vbluez->advertisement);
    return r;
}

void vbluez_destroy(vbluez_t *vbluez)
{
    vbluez_unregister_advertisement(&vbluez->advertisement);
    vbluez_unregister_advertisement_object(&vbluez->advertisement);
    vbluez_unregister_gatt_application(&vbluez->config);
    vbluez_unregister_services(&vbluez->config);
    
    if (!vbluez->internal.bus) return;
    sd_bus_close(vbluez->internal.bus);
    vbluez->internal.bus = sd_bus_unref(vbluez->internal.bus);
}

void vbluez_free(vbluez_t *vbluez)
{
    if(!vbluez) return;
    vbluez_destroy(vbluez);
    //vbluez_gatt_free(&vbluez->config);
    vbluez_gatt_application_free(vbluez->config.application);
    if(vbluez) free(vbluez);
}
