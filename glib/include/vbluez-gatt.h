#ifndef __LIB_V_BLUEZ_GATT_DLL_H__
#define __LIB_V_BLUEZ_GATT_DLL_H__

#include <stdint.h>
#include <stdbool.h>
#include <gio/gio.h>

#include "vbluez-core.h"
#include "vbluez-hid.h"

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

} vbluez_service_info_t;

typedef struct bluez_gatt_dbus_info
{
    const char *uuid;
    const char *path;
    const char *xml;
    const char *bluez_interface;
    const char **flags;

    uint32_t bluez_object;
    uint32_t dbus_properties;

    const uint8_t *data;
    const size_t *data_size;
    const vbluez_service_info_t *service;
    callable on_method; // method for bluez_interface
    callable_data on_method_data;

} bluez_gatt_dbus_info;

typedef struct bluez_gatt_notify_info
{
    const char* path;  
    GDBusConnection *connection;
    bool notify;
    void *notify_start;
    void *notify_stop;
    void *report;
    uint64_t report_size;
    // uint16_t data_size; // raw data
    // uint16_t packet_size; // data_size + 1
    uint32_t report_rate;
    void *last_sent_report;
    int64_t last_send_time;

}bluez_gatt_notify_info;

typedef struct bluez_gatt_descriptor
{
    bluez_gatt_dbus_info *info;
} bluez_gatt_descriptor;

typedef struct bluez_gatt_characteristic
{
    bluez_gatt_dbus_info *info;    
    bluez_gatt_notify_info *hid_report;
    bluez_gatt_descriptor **descriptors;
    size_t descriptors_size;
} bluez_gatt_characteristic;

typedef struct bluez_gatt_service
{
    bluez_gatt_dbus_info *info;
    bluez_gatt_characteristic **characteristics;
    size_t characteristics_size;
} bluez_gatt_service;

typedef struct bluez_gatt_service_hid
{

    bluez_gatt_dbus_info info;

    // char0 HID - Information   Input
    // char1 HID - Report Map    Input
    // char2 HID - Control Point Input
    // char3 HID - Report 0x01	 Input	Gamepad (Buttons/Axes)	          Read, Notify
    // char4 HID - Report 0x02	 Input	Haptic/PID Feedback (Status)	  Read, Notify
    // char5 HID - Report 0x02	 Output	Rumble/Actuators	              Read, Write, Write Without Response
    // char6 HID - Report 0x03	 Input	Battery/Power Status (HID-style)  Read, Notify
    // char7 HID - Report 0x04	 Input	Keyboard (Keys/Modifiers)	      Read, Notify
    // char8 HID - Report 0x05	 Input	Mouse (Buttons/Movement)	      Read, Notify
    // char9 HID - Report 0x06	 Input	Consumer Control (Media keys)	  Read, Notify
    bluez_gatt_characteristic characteristics[11];

} bluez_gatt_service_hid;

typedef struct bluez_gatt_service_battery_service
{
    bluez_gatt_dbus_info info;
    // char0  Battery Level Input Read, Notify
    bluez_gatt_characteristic characteristics[2];

} bluez_gatt_service_battery_service;

typedef struct bluez_gatt_service_device_information_service
{

    bluez_gatt_dbus_info info;

    // char0 DIS - Manufacturer Name - Input - Read
    // char1 DIS - Model Number      - Input - Read
    // char2 DIS - Serial Number     - Input - Read
    // char3 DIS - Hardware Revision - Input - Read
    // char4 DIS - Firmware Revision - Input - Read
    // char5 DIS - Software Revision - Input - Read
    bluez_gatt_characteristic characteristics[7];
} bluez_gatt_service_device_information_service;

typedef struct bluez_gatt_application
{
    bluez_gatt_dbus_info *info;
    bluez_gatt_service **services;
    size_t services_size;

    bool online;

} bluez_gatt_application;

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
typedef struct bluez_gatt
{
    const char *adapter_path; // Bluetooth Adapter Path (e.g., "/org/bluez/hci0")
    bluez_gatt_application *application;
    GVariant *dbus_objects; // a{oa{sa{sv}}}
    GVariant *gatt_manager;
    GDBusConnection *connection;
    uint8_t battery_level;
    const char *alias;

    
} bluez_gatt;

#endif