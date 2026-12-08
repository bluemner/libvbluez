/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#ifndef __LIB_V_BLUEZ_ADVERTISEMENT_DLL_H__
#define __LIB_V_BLUEZ_ADVERTISEMENT_DLL_H__

#include "macros.h"
#include <systemd/sd-bus.h>
#include <stdbool.h>


typedef struct vbluez_dbus_advertisement
{
   
    sd_bus_vtable *vtable;
    char **service_uuids; // Array of uuids ex: { GATT_SERVICE_HID_UUID_16, GATT_SERVICE_BATTERY_SERVICE_UUID_16, GATT_SERVICE_DEVICE_INFORMATION_UUID_16, NULL }
    char **includes;      // ex {tx-power, NULL}

    char *path;              // advertisement -> path  `/com/vbluez/avd0`
    char *adapter;           // bluetooth adapter -> path (/org/bluez/hci0)
    char *type;              // bluetooth peripheral type
    char *local_name;

    uint16_t appearance; // EX APPEARANCE_GAMEPAD
    bool discoverable;
    struct {
        sd_bus_slot *slot;
        sd_bus *bus;
    } internal;

} vbluez_dbus_advertisement;

extern const sd_bus_vtable vbluez_advertisement_vtable[];

int vbluez_dbus_advertisement_new(vbluez_dbus_advertisement **ret);
int vbluez_dbus_advertisement_set(vbluez_dbus_advertisement *advertisement,
                                  sd_bus_vtable *vtable, char **service_uuids, char **includes,
                                  const char *path, const char *adapter,
                                  const char *type, const char *local_name, uint16_t appearance,
                                  bool discoverable);

vbluez_dbus_advertisement *vbluez_dbus_advertisement_make(
    sd_bus_vtable *vtable, char **service_uuids, char **includes,
    const char *path, const char *adapter,
    const char *type, const char *local_name,
    uint16_t appearance, bool discoverable
);

void vbluez_dbus_advertisement_clear(vbluez_dbus_advertisement *advertisement);
vbluez_dbus_advertisement* vbluez_dbus_advertisement_free(vbluez_dbus_advertisement *advertisement);

DEFINE_FREE_P_FN(vbluez_dbus_advertisement, vbluez_dbus_advertisement_free)
#define _cleanup_vbluez_dbus_advertisement_ _cleanup_(vbluez_dbus_advertisement_free_p)


int vbluez_property_get_handler(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error);

int vbluez_property_set_handler(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *value,
    void *userdata,
    sd_bus_error *error);

int vbluez_handle_advertisement_release(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
int vbluez_register_advertisement(vbluez_dbus_advertisement *advertisement);
int vbluez_register_advertisement_async(vbluez_dbus_advertisement *advertisement);
void vbluez_unregister_advertisement(vbluez_dbus_advertisement *advertisement);
int vbluez_register_advertisement_object(vbluez_dbus_advertisement *advertisement);
void vbluez_unregister_advertisement_object(vbluez_dbus_advertisement *advertisement);
#endif
