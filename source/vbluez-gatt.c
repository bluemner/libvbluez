/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */

#include "macros.h"
#include "vbluez-gatt.h"
#include "vbluez-core.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

int vbluez_plug_and_play_new(vbluez_plug_and_play_t **ret)
{

    assert(ret);
    _cleanup_vbluez_plug_and_play_ vbluez_plug_and_play_t *pnp = calloc(1, sizeof(vbluez_plug_and_play_t));
    if (!pnp)
        return -ENOMEM;
    *ret = TAKE_PTR(pnp);
    return 0;
}

int vbluez_plug_and_play_set(
    vbluez_plug_and_play_t *pnp,
    const uint16_t source, const uint16_t vendor,
    const uint16_t product, const uint16_t version)
{
    pnp->source = source;
    pnp->vendor = vendor;
    pnp->product = product;
    pnp->version = version;

    return 0;
}
vbluez_plug_and_play_t *vbluez_plug_and_play_make(
    const uint16_t source, const uint16_t vendor,
    const uint16_t product, const uint16_t version)
{
    _cleanup_vbluez_plug_and_play_ vbluez_plug_and_play_t *pnp = nullptr;
    if (vbluez_plug_and_play_new(&pnp) < 0)
        return nullptr;
    if (vbluez_plug_and_play_set(pnp, source, vendor, product, version) < 0)
        return nullptr;
    return TAKE_PTR(pnp);
}

vbluez_plug_and_play_t *vbluez_plug_and_play_free(vbluez_plug_and_play_t *pnp)
{
    return free_nullptr(pnp);
}

int vbluez_service_info_new(vbluez_service_info_t **ret)
{
    _cleanup_vbluez_service_info_ vbluez_service_info_t *service;
    assert(ret);
    service = calloc(1, sizeof(vbluez_service_info_t));
    if (!service)
        return -ENOMEM;
    vbluez_plug_and_play_new(&service->pnp);
    *ret = TAKE_PTR(service);
    return 0;
}

int vbluez_service_info_set(
    vbluez_service_info_t *service,
    char *manufacture_name, char *model_number, char *serial_number,
    char *hardware_revision, char *firmware_revision, char *software_revision)
{
    CHECK_CALL(fstrdup(&service->manufacture_name, manufacture_name));
    CHECK_CALL(fstrdup(&service->model_number, model_number));
    CHECK_CALL(fstrdup(&service->serial_number, serial_number));
    CHECK_CALL(fstrdup(&service->hardware_revision, hardware_revision));
    CHECK_CALL(fstrdup(&service->firmware_revision, firmware_revision));
    CHECK_CALL(fstrdup(&service->software_revision, software_revision));

    return 0;
}

vbluez_service_info_t *vbluez_service_info_make(
    char *manufacture_name, char *model_number, char *serial_number,
    char *hardware_revision, char *firmware_revision, char *software_revision)
{

    _cleanup_vbluez_service_info_ vbluez_service_info_t *service = nullptr;
    if (vbluez_service_info_new(&service) < 0)
        return nullptr;

    if (vbluez_service_info_set(
            service,
            manufacture_name, model_number, serial_number,
            hardware_revision, firmware_revision, software_revision) < 0)
        return nullptr;

    return TAKE_PTR(service);
}
void vbluez_service_info_clear(vbluez_service_info_t *service)
{
    if (!service)
        return;
    service->model_number = free_nullptr(service->model_number);
    service->serial_number = free_nullptr(service->serial_number);
    service->manufacture_name = free_nullptr(service->manufacture_name);
    service->hardware_revision = free_nullptr(service->hardware_revision);
    service->firmware_revision = free_nullptr(service->firmware_revision);
    service->software_revision = free_nullptr(service->software_revision);
}
vbluez_service_info_t *vbluez_service_info_free(vbluez_service_info_t *service)
{
    if (!service)
        return nullptr;
    vbluez_service_info_clear(service);
    vbluez_plug_and_play_free(service->pnp);
    return free_nullptr(service);
}

int vbluez_get_notify_fd(const vbluez_gatt_dbus_info_t *info)
{
    if (!info)
        return -EINVAL;
    if (!info->internal.notify_acquired || info->internal.notify_fd < 0)
        return -ENOTCONN;

    return info->internal.notify_fd;
}

int vbluez_get_write_fd(const vbluez_gatt_dbus_info_t *info)
{
    if (!info)
        return -EINVAL;
    if (!info->internal.write_acquired || info->internal.write_fd < 0)
        return -ENOTCONN;

    return info->internal.write_fd;
}

uint16_t vbluez_get_mtu(const vbluez_gatt_dbus_info_t *info)
{
    if (!info)
        return 0;
    return info->internal.mtu;
}

int vbluez_gatt_dbus_info_new(vbluez_gatt_dbus_info_t **ret)
{
    _cleanup_vbluez_gatt_dbus_info_ vbluez_gatt_dbus_info_t *info;
    assert(ret);
    info = calloc(1, sizeof(vbluez_gatt_dbus_info_t));
    if (!info)
        return -ENOMEM;
    info->internal.notify_fd = -1;
    info->internal.write_fd = -1;
    *ret = TAKE_PTR(info);
    return 0;
}

int vbluez_gatt_dbus_info_set(
    vbluez_gatt_dbus_info_t *info,
    const char *uuid, const char *path, const char *bluez_interface,
    const char **flags, const void *data, size_t data_size, const sd_bus_vtable *vtable)
{

    CHECK_CALL(fstrdup(&info->uuid, uuid));
    CHECK_CALL(fstrdup(&info->path, path));
    CHECK_CALL(fstrdup(&info->bluez_interface, bluez_interface));

    info->flags = flags;
    info->data = data;
    *(size_t *)&info->data_size = data_size;
    info->vtable = vtable;
    return 0;
}

vbluez_gatt_dbus_info_t *vbluez_gatt_dbus_info_make(
    const char *uuid, const char *path, const char *bluez_interface,
    const char **flags, const void *data, size_t data_size,
    const sd_bus_vtable *vtable)
{
    _cleanup_vbluez_gatt_dbus_info_ vbluez_gatt_dbus_info_t *info = nullptr;
    if (vbluez_gatt_dbus_info_new(&info) < 0)
        return nullptr;
    if (vbluez_gatt_dbus_info_set(info, uuid, path, bluez_interface, flags, data, data_size, vtable) < 0)
    {
        return nullptr;
    }
    return TAKE_PTR(info);
}

void vbluez_gatt_dbus_info_clone(vbluez_gatt_dbus_info_t *dest, vbluez_gatt_dbus_info_t *src)
{
    assert(dest);
    assert(src);

    dest->uuid = strdup(src->uuid);
    dest->path = strdup(src->path);
    dest->bluez_interface = strdup(src->bluez_interface);

    dest->vtable = src->vtable;
    dest->flags = src->flags;

    dest->data = src->data;
    *(size_t *)&dest->data_size = src->data_size;

    dest->internal.notify_fd = -1;
    dest->internal.write_fd = -1;
}

int vbluez_gatt_dbus_info_dup(vbluez_gatt_dbus_info_t *src, vbluez_gatt_dbus_info_t **ret)
{
    _cleanup_vbluez_gatt_dbus_info_ vbluez_gatt_dbus_info_t *copy = nullptr;
    int r;
    assert(ret);

    if (!src)
    {
        *ret = nullptr;
        return 0;
    }
    r = vbluez_gatt_dbus_info_new(&copy);
    if (r < 0)
        return r;
    vbluez_gatt_dbus_info_clone(copy, src);
    *ret = TAKE_PTR(copy);
    return 0;
}

void vbluez_gatt_dbus_info_clear(vbluez_gatt_dbus_info_t *info)
{
    if (!info)
        return;
    free(info->uuid);
    free(info->path);
    free(info->bluez_interface);
    free(info->internal.last_sent_data);
}

vbluez_gatt_dbus_info_t *vbluez_gatt_dbus_info_free(vbluez_gatt_dbus_info_t *info)
{
    vbluez_gatt_dbus_info_clear(info);
    return free_nullptr(info);
}

vbluez_gatt_descriptor *vbluez_gatt_descriptor_make(
    const char *uuid, const char *path, const char **flags,
    const void *data, size_t data_size, const sd_bus_vtable *vtable)
{
    _cleanup_vbluez_gatt_descriptor_ vbluez_gatt_descriptor *desc = calloc(1, sizeof(vbluez_gatt_descriptor));
    if (!desc)
        return nullptr;
    desc->info = vbluez_gatt_dbus_info_make(uuid, path, ORG_BLUEZ_GATT_DESCRIPTOR_1,
                                            flags, data, data_size, vtable);
    return TAKE_PTR(desc);
}

vbluez_gatt_descriptor *vbluez_gatt_descriptor_free(vbluez_gatt_descriptor *descriptor)
{
    if (!descriptor)
        return nullptr;
    log_debug("\t%s\n", descriptor->info->path);
    vbluez_gatt_dbus_info_free(descriptor->info);
    free(descriptor);
    return nullptr;
}

int vbluez_gatt_characteristic_new(vbluez_gatt_characteristic **ret, const size_t descriptors_size)
{

    assert(ret);
    _cleanup_vbluez_gatt_characteristic_ vbluez_gatt_characteristic *characteristic = calloc(1, sizeof(vbluez_gatt_characteristic));
    if (!characteristic)
        return -ENOMEM;
    characteristic->descriptors_size = descriptors_size;
    if (descriptors_size > 0)
    {
        characteristic->descriptors = calloc(descriptors_size, sizeof(vbluez_gatt_descriptor *));
    }
    *ret = TAKE_PTR(characteristic);
    return 0;
}

vbluez_gatt_characteristic *vbluez_gatt_characteristic_make(
    const size_t descriptors_size,
    const char *uuid, const char *path, const char **flags,
    const void *data, size_t data_size, const sd_bus_vtable *vtable)
{
    _cleanup_vbluez_gatt_characteristic_ vbluez_gatt_characteristic *characteristic = nullptr;
    if (vbluez_gatt_characteristic_new(&characteristic, descriptors_size) < 0)
        return nullptr;
    characteristic->info = vbluez_gatt_dbus_info_make(uuid, path, ORG_BLUEZ_GATT_CHARACTERISTIC_1, flags, data, data_size, vtable);
    if (!characteristic->info)
        return nullptr;
    return TAKE_PTR(characteristic);
}

vbluez_gatt_characteristic *vbluez_gatt_characteristic_free(vbluez_gatt_characteristic *characteristic)
{
    if (!characteristic)
        return nullptr;
    for (size_t k = 0; k < characteristic->descriptors_size; k++)
    {
        vbluez_gatt_descriptor *descriptor = characteristic->descriptors[k];
        vbluez_gatt_descriptor_free(descriptor);
    }
    log_debug("\t%s\n", characteristic->info->path);
    vbluez_gatt_dbus_info_free(characteristic->info);
    free(characteristic->descriptors);
    free(characteristic);
    return nullptr;
}

int vbluez_gatt_service_new(vbluez_gatt_service **ret, const size_t characteristics_size)
{
    assert(ret);
    _cleanup_vbluez_gatt_service_ vbluez_gatt_service *service = calloc(1, sizeof(vbluez_gatt_service));
    if (!service)
        return -ENOMEM;
    service->characteristics_size = characteristics_size;
    if (characteristics_size > 0)
    {
        service->characteristics = calloc(characteristics_size, sizeof(vbluez_gatt_characteristic *));
    }
    *ret = TAKE_PTR(service);
    return 0;
}

vbluez_gatt_service *vbluez_gatt_service_make(
    const size_t characteristics_size,
    const char *uuid, const char *path, const char **flags,
    const void *data, size_t data_size, const sd_bus_vtable *vtable)
{
    _cleanup_vbluez_gatt_service_ vbluez_gatt_service *node = nullptr;
    if (vbluez_gatt_service_new(&node, characteristics_size) < 0)
    {
        return nullptr;
    }
    node->info = vbluez_gatt_dbus_info_make(uuid, path, ORG_BLUEZ_GATT_SERVICE_1, flags, data, data_size, vtable);
    if (!node->info)
        return nullptr;
    return TAKE_PTR(node);
}

vbluez_gatt_service *vbluez_gatt_service_free(vbluez_gatt_service *service)
{
    for (size_t j = 0; j < service->characteristics_size; j++)
    {
        vbluez_gatt_characteristic *characteristic = service->characteristics[j];
        vbluez_gatt_characteristic_free(characteristic);
    }
    log_debug("\t%s\n", service->info->path);
    vbluez_gatt_dbus_info_free(service->info);
    free(service->characteristics);
    free(service);
    return nullptr;
}

int vbluez_gatt_application_new(vbluez_gatt_application **ret, const size_t services_size)
{
    _cleanup_vbluez_gatt_application_ vbluez_gatt_application *app;
    assert(ret);
    app = calloc(1, sizeof(vbluez_gatt_application));
    if (!app)
        return -ENOMEM;
    app->services_size = services_size;
    if (services_size > 0)
    {
        app->services = calloc(services_size, sizeof(vbluez_gatt_service *));
        if (!app->services)
            return -ENOMEM;
    }
    *ret = TAKE_PTR(app);
    return 0;
}

vbluez_gatt_application *vbluez_gatt_application_make(
    const size_t service_size, const char *uuid, const char *path, const char **flags,
    const void *data, size_t data_size, const sd_bus_vtable *vtable)
{
    _cleanup_vbluez_gatt_application_ vbluez_gatt_application *app = nullptr;
    if (vbluez_gatt_application_new(&app, service_size) < 0)
        return nullptr;
    app->info = vbluez_gatt_dbus_info_make(uuid, path, ORG_BLUEZ_GATT_APPLICATION_1, flags, data, data_size, vtable);
    if (!app->info)
        return nullptr;
    return TAKE_PTR(app);
}

vbluez_gatt_application *vbluez_gatt_application_free(vbluez_gatt_application *application)
{
    if (!application)
        return nullptr;
    for (size_t i = 0; i < application->services_size; i++)
    {
        vbluez_gatt_service *service = application->services[i];
        vbluez_gatt_service_free(service);
    }
    log_debug("\t%s\n", application->info->path);
    vbluez_gatt_dbus_info_free(application->info);
    free(application->services);
    free(application);
    return nullptr;
}

int vbluez_profile_new(vbluez_profile **ret)
{
    _cleanup_(vbluez_profile_free_p) vbluez_profile *profile;
    assert(ret);
    profile = calloc(1, sizeof(vbluez_profile));
    if (!profile)
        return -ENOMEM;
    profile->internal.is_registered = false;
    *ret = TAKE_PTR(profile);
    return 0;
}
int vbluez_profile_set(
    vbluez_profile *profile,
    const char *name, const char *alias,
    macaddress_t macaddress, bool use_local_macaddress)
{
    CHECK_CALL(fstrdup(&profile->name, name));
    CHECK_CALL(fstrdup(&profile->alias, alias));
    CHECK_CALL(vbluez_macaddress_from_string(macaddress, profile->macaddress));
    profile->use_local_macaddress = use_local_macaddress;
    return 0;
}
vbluez_profile *vbluez_profile_make(
    const char *name, const char *alias,
    macaddress_t macaddress, bool use_local_macaddress)
{
    _cleanup_vbluez_profile_ vbluez_profile *profile = nullptr;
    if (vbluez_profile_new(&profile) < 0)
        return nullptr;
    if (vbluez_profile_set(profile, name, alias, macaddress, use_local_macaddress))
        return nullptr;
    return TAKE_PTR(profile);
}
void vbluez_profile_clear(vbluez_profile *profile){
    if (!profile)
        return;
    profile->name = free_nullptr(profile->name);
    profile->alias = free_nullptr(profile->alias);
  
}
vbluez_profile *vbluez_profile_free(vbluez_profile *profile)
{
    log_debug("🔴 Delete Config\n");
    if (!profile)
        return nullptr;
    vbluez_profile_clear(profile);
    vbluez_gatt_application_free(profile->application);
    vbluez_service_info_free(profile->service_info);
    vbluez_dbus_advertisement_free(profile->advertisement);
    return free_nullptr(profile);
}

static bool is_valid_dbus_path(const char *path)
{
    return path != NULL && path[0] == '/' && path[1] != '\0';
}

/* Verifies that child_path strictly lives under parent_path (e.g. "/app/svc0" under "/app") */
static bool is_direct_child_path(const char *parent_path, const char *child_path)
{
    if (!is_valid_dbus_path(parent_path) || !is_valid_dbus_path(child_path))
    {
        return false;
    }
    size_t parent_len = strlen(parent_path);
    if (strncmp(parent_path, child_path, parent_len) != 0)
    {
        return false;
    }
    if (child_path[parent_len] != '/' || child_path[parent_len + 1] == '\0')
    {
        return false;
    }
    /* Ensure there are no extra nested slashes (matches split_bluez_path expectations) */
    return strchr(child_path + parent_len + 1, '/') == NULL;
}

int vbluez_profile_validate(const vbluez_profile *profile)
{
    if (!profile)
    {
        log_error("🚨 Validation failed: vbluez context is NULL\n");
        return -EINVAL;
    }
    if (!vbluez_is_valid_macaddress(profile->macaddress))
    {
        log_error("🚨 Validation failed: invalid macaddress\n");
        return -EINVAL;
    }
    if (!profile->advertisement)
    {
        log_error("🚨 Validation failed:  advertisement is NULL\n");
        return -EINVAL;
    }
    /* 1. Validate BLE Advertisement fields */
    if (!is_valid_dbus_path(profile->advertisement->adapter))
    {
        log_error("🚨 Validation failed: invalid advertisement->adapter path\n");
        return -EINVAL;
    }
    if (!is_valid_dbus_path(profile->advertisement->path))
    {
        log_error("🚨 Validation failed: invalid advertisement->path\n");
        return -EINVAL;
    }
    if (!profile->advertisement->type || profile->advertisement->type[0] == '\0')
    {
        log_error("🚨 Validation failed: advertisement->type is required (e.g. \"peripheral\")\n");
        return -EINVAL;
    }

    /* 2. Validate GATT Application root */
    const vbluez_gatt_application *app = profile->application;
    if (!app || !app->info)
    {
        log_error("🚨 Validation failed: config.application or application->info is NULL\n");
        return -EINVAL;
    }
    if (!is_valid_dbus_path(app->info->path))
    {
        log_error("🚨 Validation failed: invalid GATT application path\n");
        return -EINVAL;
    }
    if (!app->info->bluez_interface)
    {
        log_error("🚨 Validation failed: application->info->bluez_interface is NULL\n");
        return -EINVAL;
    }
    if (app->services_size > 0 && !app->services)
    {
        log_error("🚨 Validation failed: application->services is NULL with services_size > 0\n");
        return -EINVAL;
    }

    /* 3. Validate Services -> Characteristics -> Descriptors hierarchy */
    for (size_t i = 0; i < app->services_size; i++)
    {
        const vbluez_gatt_service *svc = app->services[i];
        if (!svc || !svc->info)
        {
            log_error("🚨 Validation failed: service[%zu] or its info is NULL\n", i);
            return -EINVAL;
        }
        if (!is_direct_child_path(app->info->path, svc->info->path))
        {
            log_error("🚨 Validation failed: service[%zu] path (%s) must be a direct child of %s\n",
                      i, svc->info->path ? svc->info->path : "NULL", app->info->path);
            return -EINVAL;
        }
        if (!svc->info->uuid || !svc->info->bluez_interface || !svc->info->vtable)
        {
            log_error("🚨 Validation failed: service[%zu] (%s) missing uuid, bluez_interface, or vtable\n",
                      i, svc->info->path);
            return -EINVAL;
        }
        if (svc->characteristics_size > 0 && !svc->characteristics)
        {
            log_error("🚨 Validation failed: service[%zu]->characteristics is NULL\n", i);
            return -EINVAL;
        }

        for (size_t j = 0; j < svc->characteristics_size; j++)
        {
            const vbluez_gatt_characteristic *ch = svc->characteristics[j];
            if (!ch || !ch->info)
            {
                log_error("🚨 Validation failed: service[%zu].char[%zu] or its info is NULL\n", i, j);
                return -EINVAL;
            }
            if (!is_direct_child_path(svc->info->path, ch->info->path))
            {
                log_error("🚨 Validation failed: char[%zu] path (%s) must be a direct child of %s\n",
                          j, ch->info->path ? ch->info->path : "NULL", svc->info->path);
                return -EINVAL;
            }
            if (!ch->info->uuid || !ch->info->bluez_interface || !ch->info->vtable)
            {
                log_error("🚨 Validation failed: char[%zu] (%s) missing uuid, bluez_interface, or vtable\n",
                          j, ch->info->path);
                return -EINVAL;
            }
            if (!ch->info->flags || !ch->info->flags[0])
            {
                log_error("🚨 Validation failed: char[%zu] (%s) must define at least one flag\n",
                          j, ch->info->path);
                return -EINVAL;
            }
            if (ch->info->data_size > 0 && !ch->info->data)
            {
                log_error("🚨 Validation failed: char[%zu] (%s) has data_size > 0 but data is NULL\n",
                          j, ch->info->path);
                return -EINVAL;
            }
            if (ch->descriptors_size > 0 && !ch->descriptors)
            {
                log_error("🚨 Validation failed: char[%zu]->descriptors is NULL\n", j);
                return -EINVAL;
            }

            for (size_t k = 0; k < ch->descriptors_size; k++)
            {
                const vbluez_gatt_descriptor *desc = ch->descriptors[k];
                if (!desc || !desc->info)
                {
                    log_error("🚨 Validation failed: char[%zu].desc[%zu] or its info is NULL\n", j, k);
                    return -EINVAL;
                }
                if (!is_direct_child_path(ch->info->path, desc->info->path))
                {
                    log_error("🚨 Validation failed: desc[%zu] path (%s) must be a direct child of %s\n",
                              k, desc->info->path ? desc->info->path : "NULL", ch->info->path);
                    return -EINVAL;
                }
                if (!desc->info->uuid || !desc->info->bluez_interface || !desc->info->vtable)
                {
                    log_error("🚨 Validation failed: desc[%zu] (%s) missing uuid, bluez_interface, or vtable\n",
                              k, desc->info->path);
                    return -EINVAL;
                }
            }
        }
    }

    return 0;
}
