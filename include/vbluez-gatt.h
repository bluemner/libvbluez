#ifndef __LIB_V_BLUEZ_GATT_H__
#define __LIB_V_BLUEZ_GATT_H__

#include "macros.h"
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <systemd/sd-bus.h>



#ifndef __TYPE_VOID_CALLABLE__
    #define __TYPE_VOID_CALLABLE__
    typedef void* callable;
#endif

#ifndef __TYPE_VOID_PTR__
    #define __TYPE_VOID_PTR__
    typedef void* callable_data;
#endif


/**
 * For vendor, product and versions:
 * https://the-sz.com/products/usbid/index.php?v=0x28DE
 */
typedef struct plug_and_play_id
{
    uint16_t source;  // Vendor ID source (e.g., 0x0001 for Bluetooth SIG, 0x0002 for USB Implementer's Forum
    uint16_t vendor;  // Vendor ID - Look up https://the-sz.com/products/usbid/index.php
    uint16_t product; // Product ID
    uint16_t version; // Version ID

} plug_and_play_id_t;

typedef struct service_info
{
    char *manufacture_name;
    char *model_number;
    char *serial_number;
    char *hardware_revision;
    char *firmware_revision;
    char *software_revision;

    plug_and_play_id_t *pnp;

} service_info_t;


typedef struct vbluez_gatt_dbus_info
{
    // User needs to define
    const sd_bus_vtable *vtable;
    const char *uuid;
    const char *path;
    const char *bluez_interface;
    const char **flags;
    const void *data;
    const size_t data_size;

    // Internal data use by program should not need to touch normally
    struct {
        sd_bus *bus;
        sd_bus_slot *slot;
        void *last_sent_data;
        int64_t last_send_time;
        int notify_fd;
        uint16_t mtu;
        bool notify; // Legacy mode
        bool notify_acquired; // notify fd is used
    } internal;
} vbluez_gatt_dbus_info;


typedef struct vbluez_gatt_descriptor
{
    vbluez_gatt_dbus_info *info;
} vbluez_gatt_descriptor;

typedef struct vbluez_gatt_characteristic
{
    vbluez_gatt_dbus_info *info;
    vbluez_gatt_descriptor **descriptors;
    size_t descriptors_size;
} vbluez_gatt_characteristic;

typedef struct vbluez_gatt_service
{
    vbluez_gatt_dbus_info *info;
    vbluez_gatt_characteristic **characteristics;
    size_t characteristics_size;
} vbluez_gatt_service;

typedef struct vbluez_gatt_application
{
    vbluez_gatt_dbus_info *info;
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
typedef struct vbluez_gatt
{
    vbluez_gatt_application *application;
    const char *adapter_path; // Bluetooth Adapter Path (e.g., "/org/vbluez/hci0")
    const char *alias;
    // Internal data use by program should not need to touch normally
    struct {
        sd_bus *bus;
        sd_bus_slot *slot;
    } internal;
} vbluez_gatt;


int vbluez_gatt_dbus_info_new(vbluez_gatt_dbus_info **ret);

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
int vbluez_gatt_dbus_info_dup(vbluez_gatt_dbus_info *src, vbluez_gatt_dbus_info**ret);

/**
 * vbluez_gatt_dbus_info_clone()
 *
 * @brief Fast shallow copy of configuration properties.
 *
 * NOTE: This is a function
 *
 * @param[out] dest Destination to copy data into if (can not be NULL)
 * @param[in]  src The configuration template to copy (can not be NULL).
 */
void vbluez_gatt_dbus_info_clone(vbluez_gatt_dbus_info *dest, vbluez_gatt_dbus_info *src);


vbluez_gatt_dbus_info* vbluez_gatt_dbus_info_free(vbluez_gatt_dbus_info* ptr);
vbluez_gatt_descriptor* vbluez_gatt_descriptor_free(vbluez_gatt_descriptor* ptr);
vbluez_gatt_characteristic* vbluez_gatt_characteristic_free(vbluez_gatt_characteristic* ptr);
vbluez_gatt_service*  vbluez_gatt_service_free(vbluez_gatt_service* ptr);
vbluez_gatt_application* vbluez_gatt_application_free(vbluez_gatt_application* ptr);
vbluez_gatt * vbluez_gatt_free(vbluez_gatt *config);


DEFINE_FREE_P_FN(vbluez_gatt_dbus_info, vbluez_gatt_dbus_info_free)
#define _cleanup_vbluez_gatt_dbus_info_ _cleanup_(vbluez_gatt_dbus_info_free_p)

DEFINE_FREE_P_FN(vbluez_gatt_descriptor, vbluez_gatt_descriptor_free)
#define _cleanup_vbluez_gatt_descriptor_ _cleanup_(vbluez_gatt_descriptor_free_p)

DEFINE_FREE_P_FN(vbluez_gatt_characteristic, vbluez_gatt_characteristic_free)
#define _cleanup_vbluez_gatt_characteristic_ _cleanup_(vbluez_gatt_characteristic_free_p)

DEFINE_FREE_P_FN(vbluez_gatt_service, vbluez_gatt_service_free)
#define _cleanup_vbluez_gatt_service_ _cleanup_(vbluez_gatt_service_free_p)

DEFINE_FREE_P_FN(vbluez_gatt_application, vbluez_gatt_application_free)
#define _cleanup_vbluez_gatt_application_ _cleanup_(vbluez_gatt_application_free_p)

DEFINE_FREE_P_FN(vbluez_gatt, vbluez_gatt_free)
#define _cleanup_vbluez_gatt_ _cleanup_(vbluez_gatt_free_p)

#endif