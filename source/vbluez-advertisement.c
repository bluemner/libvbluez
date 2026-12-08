/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#include "macros.h"
#include "vbluez-core.h"
#include "vbluez-advertisement.h"
#include <assert.h>
#include <string.h>

const sd_bus_vtable vbluez_advertisement_vtable[] = {
    SD_BUS_VTABLE_START(0),
    // Defines each property, its type, its callback handler, and flags
    SD_BUS_PROPERTY("Type", "s", vbluez_property_get_handler, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Appearance", "q", vbluez_property_get_handler, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("ServiceUUIDs", "as", vbluez_property_get_handler, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("LocalName", "s", vbluez_property_get_handler, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Discoverable", "b", vbluez_property_get_handler, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Includes", "as", vbluez_property_get_handler, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_METHOD("Release", "", "", vbluez_handle_advertisement_release, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END};

int vbluez_dbus_advertisement_new(vbluez_dbus_advertisement **ret)
{
    _cleanup_vbluez_dbus_advertisement_ vbluez_dbus_advertisement *advertisement;
    assert(ret);
    advertisement = calloc(1, sizeof(vbluez_dbus_advertisement));
    if (!advertisement)
        return -ENOMEM;
    *ret = TAKE_PTR(advertisement);
    return 0;
}

int vbluez_dbus_advertisement_set(
    vbluez_dbus_advertisement *advertisement,
    sd_bus_vtable *vtable, char **service_uuids, char **includes,
    const char *path, const char *adapter,
    const char *type, const char *local_name, uint16_t appearance, bool discoverable)
{
    if (!advertisement)
        return -EINVAL;
    CHECK_CALL(fstrdup(&advertisement->path, path));
    CHECK_CALL(fstrdup(&advertisement->adapter, adapter));
    CHECK_CALL(fstrdup(&advertisement->type, type));
    CHECK_CALL(fstrdup(&advertisement->local_name, local_name));

    advertisement->vtable = vtable;
    advertisement->service_uuids = service_uuids;
    advertisement->includes = includes;
    advertisement->appearance = appearance;
    advertisement->discoverable = discoverable;

    return 0;
}

vbluez_dbus_advertisement *vbluez_dbus_advertisement_make(
    sd_bus_vtable *vtable, char **service_uuids, char **includes,
    const char *path, const char *adapter,
    const char *type, const char *local_name, uint16_t appearance, bool discoverable)
{
    _cleanup_vbluez_dbus_advertisement_ vbluez_dbus_advertisement *advertisement = nullptr;
    if (vbluez_dbus_advertisement_new(&advertisement) < 0)
        return nullptr;

    if (vbluez_dbus_advertisement_set(advertisement, vtable, service_uuids, includes,
                                      path, adapter, type,
                                      local_name, appearance, discoverable) < 0)
        return nullptr;
    return TAKE_PTR(advertisement);
}

void vbluez_dbus_advertisement_clear(vbluez_dbus_advertisement *advertisement)
{
    if (!advertisement)
        return;

    advertisement->path = free_nullptr(advertisement->path);
    advertisement->adapter = free_nullptr(advertisement->adapter);
    advertisement->type = free_nullptr(advertisement->type);
    advertisement->local_name = free_nullptr(advertisement->local_name);
}
vbluez_dbus_advertisement *vbluez_dbus_advertisement_free(vbluez_dbus_advertisement *advertisement)
{
    vbluez_dbus_advertisement_clear(advertisement);
    free(advertisement);
    return nullptr;
}

int vbluez_handle_advertisement_release(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void)ret_error;
    vbluez_dbus_advertisement *advertisement = (vbluez_dbus_advertisement *)userdata;

    log_debug("ℹ️ BlueZ released advertisement [%s]\n",
              advertisement && advertisement->path ? advertisement->path : "unknown");

    // Do NOT call sd_bus_slot_unref() inside the vtable callback itself;
    // vbluez_unregister_advertisement_object() handles slot cleanup safely.
    return sd_bus_reply_method_return(m, nullptr);
}

int vbluez_property_get_handler(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{
    (void)bus;
    log_debug("⚪ Get [%s][%s][%s]\n", path, interface, property);
    vbluez_dbus_advertisement *data = (vbluez_dbus_advertisement *)userdata;
    if (property == nullptr)
    {
        return sd_bus_message_append_array(reply, 'y', nullptr, 0);
    }
    // We can construct a temporary message container to inspect or match properties
    // However, sd-dbus passes the requested "property" name string directly to us.
    // If you need to mimic search_dbus_object filtering manually:
    if (strcmp(property, "Type") == 0)
    {
        return sd_bus_message_append(reply, "v", "s", data->type);
    }
    else if (strcmp(property, "Appearance") == 0)
    {
        return sd_bus_message_append(reply, "v", "q", data->appearance);
    }
    else if (strcmp(property, "LocalName") == 0)
    {
        return sd_bus_message_append(reply, "v", "s", data->local_name);
    }
    else if (strcmp(property, "Discoverable") == 0)
    {
        return sd_bus_message_append(reply, "v", "b", data->discoverable);
    }
    else if (strcmp(property, "ServiceUUIDs") == 0)
    {
        int r = sd_bus_message_open_container(reply, 'v', "as");
        if (r >= 0)
            r = sd_bus_message_append_strv(reply, data->service_uuids);
        if (r >= 0)
            r = sd_bus_message_close_container(reply);
        return r;
    }
    else if (strcmp(property, "Includes") == 0)
    {
        int r = sd_bus_message_open_container(reply, 'v', "as");
        if (r >= 0)
            r = sd_bus_message_append_strv(reply, data->includes);
        if (r >= 0)
            r = sd_bus_message_close_container(reply);
        return r;
    }
    // Maps directly to org.freedesktop.DBus.Error.InvalidArgs
    return sd_bus_error_setf(error, SD_BUS_ERROR_INVALID_ARGS, "Unknown Property: %s", property);
}

int vbluez_property_set_handler(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *value,
    void *userdata,
    sd_bus_error *ret_error)
{
    (void)bus;
    (void)ret_error;
    (void)value;
    (void)userdata;
    log_debug("⚪ Set [%s][%s][%s]\n", path, interface, property);
    return 0;
}

int vbluez_register_advertisement(vbluez_dbus_advertisement *advertisement)
{
    _cleanup_(sd_bus_error_free) sd_bus_error error = SD_BUS_ERROR_NULL;
    _cleanup_(sd_bus_message_unrefp) sd_bus_message *m = nullptr;
    int r;
    CHECK_CALL(sd_bus_message_new_method_call(
        advertisement->internal.bus,
        &m,
        ORG_BLUEZ,                          // Service destination ("org.vbluez")
        advertisement->adapter,             // Adapter path (e.g., "/org/vbluez/hci0")
        ORG_BLUEZ_LE_ADVERTISING_MANAGER_1, // Interface name
        "RegisterAdvertisement"             // Method name
        ));
    CHECK_CALL(sd_bus_message_append(m, "o", advertisement->path));
    CHECK_CALL(sd_bus_message_open_container(m, 'a', "{sv}"));
    CHECK_CALL(sd_bus_message_close_container(m));
    r = sd_bus_call(advertisement->internal.bus, m, 0, &error, nullptr);
    if (r < 0)
    {
        log_error("🚨 BlueZ RegisterAdvertisement failed: %s\n",
                  error.message ? error.message : strerror(-r));
        sd_bus_slot_unref(advertisement->internal.slot);
        advertisement->internal.slot = nullptr;
    }
    else
    {
        log_debug("🚀 BLE Advertisement successfully registered and broadcasting!\n");
    }
    return r;
}

static int on_register_adv_finished(sd_bus_message *reply, void *userdata, sd_bus_error *ret_error)
{
    (void)ret_error;
    vbluez_dbus_advertisement *advertisement = (vbluez_dbus_advertisement *)userdata;

    if (sd_bus_message_is_method_error(reply, nullptr))
    {
        const sd_bus_error *error = sd_bus_message_get_error(reply);
        log_error("🚨 BlueZ RegisterAdvertisement failed: %s\n",
                  error && error->message ? error->message : "Unknown error");

        if (advertisement && advertisement->internal.slot)
        {
            sd_bus_slot_unref(advertisement->internal.slot);
            advertisement->internal.slot = nullptr;
        }
        return 0;
    }

    printf("🚀 BLE Advertisement successfully registered and broadcasting!\n");
    return 0;
}

int vbluez_register_advertisement_async(vbluez_dbus_advertisement *advertisement)
{
    sd_bus_message *m = nullptr;
    int r;

    r = sd_bus_message_new_method_call(
        advertisement->internal.bus,
        &m,
        ORG_BLUEZ,
        advertisement->adapter,
        ORG_BLUEZ_LE_ADVERTISING_MANAGER_1,
        "RegisterAdvertisement");
    if (r < 0)
        return r;

    r = sd_bus_message_append(m, "o", advertisement->path);
    if (r < 0)
        goto cleanup;

    r = sd_bus_message_open_container(m, 'a', "{sv}");
    if (r < 0)
        goto cleanup;

    r = sd_bus_message_close_container(m);
    if (r < 0)
        goto cleanup;

    // Use sd_bus_call_async instead of blocking sd_bus_call
    r = sd_bus_call_async(
        advertisement->internal.bus,
        nullptr,
        m,
        on_register_adv_finished,
        advertisement,
        0);
    if (r < 0)
    {
        log_error("🚨 Failed to send async RegisterAdvertisement: %s\n", strerror(-r));
    }

cleanup:
    sd_bus_message_unref(m);
    return r;
}

void vbluez_unregister_advertisement(vbluez_dbus_advertisement *advertisement)
{
    if (advertisement == nullptr)
        return;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r;
    r = sd_bus_call_method(
        advertisement->internal.bus,
        ORG_BLUEZ,                          // Destination bus name ("org.vbluez")
        advertisement->adapter,             // Object path (e.g., "/org/vbluez/hci0")
        ORG_BLUEZ_LE_ADVERTISING_MANAGER_1, // Interface name
        "UnregisterAdvertisement",          // Method name
        &error,                             // Captures D-Bus remote errors
        nullptr,                            // We don't expect a return message payload
        "o",                                // Input argument signature (object path)
        advertisement->path                 // Your advertisement object path (e.g., "/org/vbluez/example/advertisement0")
    );

    if (r < 0)
    {
        log_error("Failed to issue UnregisterAdvertisement: %s\n", error.message ? error.message : strerror(-r));
        sd_bus_error_free(&error);
    }
}

int vbluez_register_advertisement_object(vbluez_dbus_advertisement *advertisement)
{
    int r;
    const sd_bus_vtable *vtable = advertisement->vtable == nullptr ? vbluez_advertisement_vtable : advertisement->vtable;
    log_debug("🟣 Path %s %d\n", advertisement->path, advertisement->internal.bus == nullptr);
    r = sd_bus_add_object_vtable(
        advertisement->internal.bus,
        &advertisement->internal.slot,
        advertisement->path,          // e.g., "/com/vbluez/btplus/adv0"
        ORG_BLUEZ_LE_ADVERTISEMENT_1, // The interface BlueZ looks for
        vtable,                       // Our defined VTable mapping
        (void *)advertisement         // User data pointer if needed
    );

    if (r < 0)
    {
        log_error("🚨 Register Advertisement Object: %s\n", strerror(-r));
        return r;
    }
    log_debug("✅ Registered Advertisement object\n");

    return 0;
}

void vbluez_unregister_advertisement_object(vbluez_dbus_advertisement *advertisement)
{
    if (advertisement == nullptr || advertisement->internal.slot == nullptr)
        return;
    sd_bus_slot_unref(advertisement->internal.slot);
    log_debug("✅ Successfully cleared LEAdvertisement\n");
    advertisement->internal.slot = nullptr;
}