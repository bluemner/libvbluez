/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#ifndef __LIB_V_BLUEZ_GATT_H__
#define __LIB_V_BLUEZ_GATT_H__

#include "macros.h"
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <systemd/sd-bus.h>

#include "vbluez-advertisement.h"
#include "vbluez-commands.h"

#ifndef __TYPE_VOID_CALLABLE__
#define __TYPE_VOID_CALLABLE__
typedef void *callable;
#endif

#ifndef __TYPE_VOID_PTR__
#define __TYPE_VOID_PTR__
typedef void *callable_data;
#endif

/**
 * For vendor, product and versions:
 * https://the-sz.com/products/usbid/index.php?v=0x28DE
 */
typedef struct vbluez_plug_and_play
{
    uint16_t source;  // Vendor ID source (e.g., 0x0001 for Bluetooth SIG, 0x0002 for USB Implementer's Forum
    uint16_t vendor;  // Vendor ID - Look up https://the-sz.com/products/usbid/index.php
    uint16_t product; // Product ID
    uint16_t version; // Version ID

} vbluez_plug_and_play_t;

typedef struct vbluez_service_info
{
    char *manufacture_name;
    char *model_number;
    char *serial_number;
    char *hardware_revision;
    char *firmware_revision;
    char *software_revision;

    vbluez_plug_and_play_t *pnp;

} vbluez_service_info_t;
typedef struct vbluez_gatt_dbus_info vbluez_gatt_dbus_info_t;
typedef int (*vbluez_gatt_callback)(vbluez_gatt_dbus_info_t *info);

typedef struct vbluez_gatt_dbus_info
{
    // User needs to define
    const sd_bus_vtable *vtable;
    const char **flags; // user owned null terminated str array

    char *uuid;            // bluez UUID
    char *path;            // dbus path
    char *bluez_interface; // dbus interface constant

    const void *data;       // user owned data should will not be freed
    const size_t data_size; // size of data object

    vbluez_gatt_callback on_write; // use for legacy

    // Internal data use by program should not need to touch normally
    struct
    {
        sd_bus *bus;
        sd_bus_slot *slot;
        void *last_sent_data;
        int64_t last_send_time;
        int notify_fd; // Socket FD from AcquireNotify (outgoing)
        int write_fd;  // Socket FD from AcquireWrite (incoming)
        uint16_t mtu;
        bool notify_legacy;   // Legacy StartNotify active
        bool notify_acquired; // AcquireNotify socket active
        bool write_acquired;  // AcquireWrite socket active
    } internal;
} vbluez_gatt_dbus_info_t;

typedef struct vbluez_gatt_descriptor
{
    vbluez_gatt_dbus_info_t *info;
} vbluez_gatt_descriptor;

typedef struct vbluez_gatt_characteristic
{
    vbluez_gatt_dbus_info_t *info;
    vbluez_gatt_descriptor **descriptors;
    size_t descriptors_size;
} vbluez_gatt_characteristic;

typedef struct vbluez_gatt_service
{
    vbluez_gatt_dbus_info_t *info;
    vbluez_gatt_characteristic **characteristics;
    size_t characteristics_size;
} vbluez_gatt_service;

typedef struct vbluez_gatt_application
{
    vbluez_gatt_dbus_info_t *info;
    vbluez_gatt_service **services;
    size_t services_size;
    bool online;

} vbluez_gatt_application;

/**
 * Bluez
 *
 * Application [11]
 *  ├── Service 0 (Service) [9]
 *  │   ├ Characteristic 0 (HID Information)
 *  │   ├ Characteristic 1 (Report Map)
 *  │   ├ Characteristic 2 (HID Control Point)
 *  │   ├ Characteristic 3 (Input Report) [actual data transmission, such as button presses or axis movements]
 *  │   │  └ Descriptor 0  (CCCD for notifications)
 *  │   ├ Characteristic 4 (Rumble)
 *  │   │  └ Descriptor 0  (Rumble notifications)
 *  │   └ Characteristic 5 (Power Level)
 *  └── Service1 [1]
 *
 *
 * Adapter
 *     Blues <---> Application
 */
typedef struct vbluez_profile
{
    bool use_local_macaddress; // if true will change macaddress for profile
    char *name;
    char *alias;
    macaddress_t macaddress; // Local Mac Address to use for profile

    vbluez_gatt_application *application;
    vbluez_service_info_t *service_info;      /* Device Information Service metadata */
    vbluez_dbus_advertisement *advertisement; /* BLE Advertisement payload */

    // Internal data use by program should not need to touch normally
    struct
    {
        sd_bus *bus;
        sd_bus_slot *slot;
        bool is_registered;
    } internal;

} vbluez_profile;

int vbluez_plug_and_play_new(vbluez_plug_and_play_t **ret);
int vbluez_plug_and_play_set(
    vbluez_plug_and_play_t *pnp,
    const uint16_t source, const uint16_t vendor,
    const uint16_t product, const uint16_t version);

vbluez_plug_and_play_t *vbluez_plug_and_play_make(
    const uint16_t source, const uint16_t vendor,
    const uint16_t product, const uint16_t version);

vbluez_plug_and_play_t *vbluez_plug_and_play_free(vbluez_plug_and_play_t *pnp);
DEFINE_FREE_P_FN(vbluez_plug_and_play_t, vbluez_plug_and_play_free)
#define _cleanup_vbluez_plug_and_play_ _cleanup_(vbluez_plug_and_play_free_p)

int vbluez_service_info_new(vbluez_service_info_t **ret);
int vbluez_service_info_set(
    vbluez_service_info_t *service,
    char *manufacture_name, char *model_number, char *serial_number,
    char *hardware_revision, char *firmware_revision, char *software_revision);

vbluez_service_info_t *vbluez_service_info_make(
    char *manufacture_name, char *model_number, char *serial_number,
    char *hardware_revision, char *firmware_revision, char *software_revision);
void vbluez_service_info_clear(vbluez_service_info_t *service);
vbluez_service_info_t *vbluez_service_info_free(vbluez_service_info_t *service);
DEFINE_FREE_P_FN(vbluez_service_info_t, vbluez_service_info_free)
#define _cleanup_vbluez_service_info_ _cleanup_(vbluez_service_info_free_p)

int vbluez_gatt_dbus_info_new(vbluez_gatt_dbus_info_t **ret);
void vbluez_gatt_dbus_info_clear(vbluez_gatt_dbus_info_t *info);

/**
 * DBus info set
 * @param[out] info
 * @param[in] uuid
 * @param[in] path
 * @param[in] bluez_interface
 * @param[in] flags
 * @param[in] data
 * @param[in] data_size
 * @param[in] sd_bus_vtable
 * @return 0 on success negative on string allocation issue;
 */
int vbluez_gatt_dbus_info_set(
    vbluez_gatt_dbus_info_t *info,
    const char *uuid, const char *path, const char *bluez_interface,
    const char **flags, const void *data, size_t data_size, const sd_bus_vtable *vtable);

/**
 * Helper method to set values into structure
 *
 * Will allocate instance and set values
 *
 *
 * @returns pointer to allocated vbluez_gatt_dbus_info
 */
vbluez_gatt_dbus_info_t *vbluez_gatt_dbus_info_make(
    const char *uuid, const char *path, const char *iface,
    const char **flags, const void *data, size_t data_size,
    const sd_bus_vtable *vtable);
vbluez_gatt_dbus_info_t *vbluez_gatt_dbus_info_free(vbluez_gatt_dbus_info_t *ptr);
DEFINE_FREE_P_FN(vbluez_gatt_dbus_info_t, vbluez_gatt_dbus_info_free)
#define _cleanup_vbluez_gatt_dbus_info_ _cleanup_(vbluez_gatt_dbus_info_free_p)

/**
 * vbluez_gatt_dbus_info_dup()
 *
 * @brief Deep copies ONLY the user-defined configuration fields of a structure.
 * @brief Fast shallow copy of configuration properties. User owns const data
 *
 * NOTE: This function is strictly for initial setup blueprints. It duplicates
 * static configurations (uuid, path, flags, user data). It completely IGNORES
 * and zeroes out the 'internal' runtime block (such as live bus connections,
 * slots, or open file descriptors) to guarantee a clean, unattached lifecycle.
 *
 *
 *
 * @param[in]  src The configuration template to copy (can be NULL).
 * @param[out] ret Double-pointer populated with the allocated copy on success.
 * @return 0 on success, or a negative errno code on failure (e.g., -ENOMEM).
 */
int vbluez_gatt_dbus_info_dup(vbluez_gatt_dbus_info_t *src, vbluez_gatt_dbus_info_t **ret);

/**
 * @brief Fast shallow copy of configuration properties.
 *
 * @param[out] dest Destination to copy data into if (can not be NULL)
 * @param[in]  src The configuration template to copy (can not be NULL).
 */
void vbluez_gatt_dbus_info_clone(vbluez_gatt_dbus_info_t *dest, vbluez_gatt_dbus_info_t *src);

/**
 * @brief Get notify fd and perform checks to make sure notify is acquired
 * @param[in] info The dbus info to get info from
 * @returns negative on error or the fd number
 */
int vbluez_get_notify_fd(const vbluez_gatt_dbus_info_t *info);

/**
 * @brief Get write fd and perform checks to make sure write is acquired
 * @param[in] info The dbus info to get info from
 * @returns negative on error or the fd number
 */
int vbluez_get_write_fd(const vbluez_gatt_dbus_info_t *info);

uint16_t vbluez_get_mtu(const vbluez_gatt_dbus_info_t *info);

vbluez_gatt_descriptor *vbluez_gatt_descriptor_make(
    const char *uuid, const char *path, const char **flags,
    const void *data, size_t data_size, const sd_bus_vtable *vtable);

vbluez_gatt_descriptor *vbluez_gatt_descriptor_free(vbluez_gatt_descriptor *ptr);
DEFINE_FREE_P_FN(vbluez_gatt_descriptor, vbluez_gatt_descriptor_free)
#define _cleanup_vbluez_gatt_descriptor_ _cleanup_(vbluez_gatt_descriptor_free_p)

int vbluez_gatt_characteristic_new(vbluez_gatt_characteristic **ret, const size_t descriptors_size);

vbluez_gatt_characteristic *vbluez_gatt_characteristic_make(
    const size_t descriptors_size,
    const char *uuid, const char *path, const char **flags,
    const void *data, size_t data_size, const sd_bus_vtable *vtable);

vbluez_gatt_characteristic *vbluez_gatt_characteristic_free(vbluez_gatt_characteristic *ptr);
DEFINE_FREE_P_FN(vbluez_gatt_characteristic, vbluez_gatt_characteristic_free)
#define _cleanup_vbluez_gatt_characteristic_ _cleanup_(vbluez_gatt_characteristic_free_p)

int vbluez_gatt_service_new(vbluez_gatt_service **ret, const size_t characteristics_size);
vbluez_gatt_service *vbluez_gatt_service_make(
    const size_t characteristics_size,
    const char *uuid, const char *path, const char **flags,
    const void *data, size_t data_size, const sd_bus_vtable *vtable);

vbluez_gatt_service *vbluez_gatt_service_free(vbluez_gatt_service *ptr);
DEFINE_FREE_P_FN(vbluez_gatt_service, vbluez_gatt_service_free)
#define _cleanup_vbluez_gatt_service_ _cleanup_(vbluez_gatt_service_free_p)

int vbluez_gatt_application_new(vbluez_gatt_application **ret, const size_t services_size);
vbluez_gatt_application *vbluez_gatt_application_make(const size_t service_size, const char *uuid, const char *path, const char **flags,
                                                      const void *data, size_t data_size, const sd_bus_vtable *vtable);

vbluez_gatt_application *vbluez_gatt_application_free(vbluez_gatt_application *ptr);
DEFINE_FREE_P_FN(vbluez_gatt_application, vbluez_gatt_application_free)
#define _cleanup_vbluez_gatt_application_ _cleanup_(vbluez_gatt_application_free_p)

int vbluez_profile_new(vbluez_profile **ret);
int vbluez_profile_set(
    vbluez_profile *profile,
    const char *name, const char *alias,
    macaddress_t macaddress, bool use_local_macaddress);

vbluez_profile *vbluez_profile_make(
    const char *name, const char *alias,
    macaddress_t macaddress, bool use_local_macaddress);
vbluez_profile *vbluez_profile_free(vbluez_profile *profile);
DEFINE_FREE_P_FN(vbluez_profile, vbluez_profile_free)
#define _cleanup_vbluez_profile_ _cleanup_(vbluez_profile_free_p)

/**
 * Validate profile
 *
 * @param[in] profile to be checked to ensure path and nested structure is valid
 * @returns 0 if valid negative for errors
 */
int vbluez_profile_validate(const vbluez_profile *profile);

#endif