#ifndef __LIB_V_BLUEZ_CORE_DLL_H__
#define __LIB_V_BLUEZ_CORE_DLL_H__
#include <stdlib.h>
#include <gio/gio.h>

// DBUS Constnats

#define ORG_DBUS_PROPERTIES "org.freedesktop.DBus.Properties"
#define ORG_DBUS_OBJECT_MANAGER "org.freedesktop.DBus.ObjectManager"

// Org Bluez
#define ORG_BLUEZ "org.bluez"
#define ORG_BLUEZ_LE_ADVERTISEMENT_1 "org.bluez.LEAdvertisement1" 
#define ORG_BLUEZ_LE_ADVERTISING_MANAGER_1 "org.bluez.LEAdvertisingManager1"

#define ORG_BLUEZ_GATT_ADAPTER_1 "org.bluez.Adapter1"
#define ORG_BLUEZ_GATT_MANAGER_1 "org.bluez.GattManager1"
#define ORG_BLUEZ_GATT_SERVICE_1 "org.bluez.GattService1"
#define ORG_BLUEZ_GATT_CHARACTERISTIC_1 "org.bluez.GattCharacteristic1"
#define ORG_BLUEZ_GATT_DESCRIPTOR_1 "org.bluez.GattDescriptor1"


// --- HID SETTINGS ---
#define APPEARANCE_KEYBOARD 0x03C1
#define APPEARANCE_MOUSE    0x03C2
#define APPEARANCE_JOYSTICK 0x03C3
#define APPEARANCE_GAMEPAD  0x03C4 // RUMBLE

// GATT DESCRIPTORS
#define GATT_DESCRIPTOR_REPORT_REFERENCE_UUID  "00002908-0000-1000-8000-00805f9b34fb"
#define GATT_DESCRIPTOR_USER_DESCRIPTION       "00002901-0000-1000-8000-00805f9b34fb"
// GATT SERVICES
#define GATT_SERVICE_GENERIC_ACCESS_UUID_16        "1800"
#define GATT_SERVICE_GENERIC_ACCESS_UUID       "00001800-0000-1000-8000-00805f9b34fb"
#define GATT_SERVICE_HID_UUID_16                   "1812"
#define GATT_SERVICE_HID_UUID                  "00001812-0000-1000-8000-00805f9b34fb"
#define GATT_SERVICE_DEVICE_INFORMATION_UUID_16    "180a"
#define GATT_SERVICE_DEVICE_INFORMATION_UUID   "0000180a-0000-1000-8000-00805f9b34fb"
#define GATT_SERVICE_DEVICE_NAME_UUID          "00002a00-0000-1000-8000-00805f9b34fb"

#define GATT_SERVICE_BATTERY_SERVICE_UUID_16       "180f"
#define GATT_SERVICE_BATTERY_SERVICE_UUID      "0000180f-0000-1000-8000-00805f9b34fb"

// GATT CHARACTERISTICS
#define GATT_CHAR_HID_INFORMATION_UUID         "00002a4a-0000-1000-8000-00805f9b34fb"
#define GATT_CHAR_REPORT_MAP_UUID              "00002a4b-0000-1000-8000-00805f9b34fb"
#define GATT_CHAR_HID_CONTROL_POINT_UUID       "00002a4c-0000-1000-8000-00805f9b34fb"
#define GATT_CHAR_REPORT_UUID                  "00002a4d-0000-1000-8000-00805f9b34fb"
#define GATT_CHAR_MANUFACTURER_NAME_UUID       "00002a29-0000-1000-8000-00805f9b34fb"
#define GATT_CHAR_MODEL_NUMBER_UUID            "00002a24-0000-1000-8000-00805f9b34fb"
#define GATT_CHAR_PNP_ID_UUID                  "00002a50-0000-1000-8000-00805f9b34fb"
#define GATT_POWER_LEVEL                       "00002a19-0000-1000-8000-00805f9b34fb"

/**
 *
 * Example:
 * ```c
 *     GVariant* result = search_dbus_object(config.dbus_objects, "/com/steamdeck/btplus/service0","org.bluez.GattService1", "UUID" );
 *     if( result != NULL ){
 *        // Found
 *        g_variant_unref(result);
 *      }
 * ```
 *
 * @param dbus_objects     [in] Must be in format a{oa{sa{sv}}}
 * @param target_path      [in] path can use object_path or any bluez_gatt.application.service0.path expected path create in  create_managed_objects
 * @param target_interface [in] interface ORG_BLUEZ_GATT_SERVICE_1, ORG_BLUEZ_GATT_CHARACTERISTIC_1, ORG_BLUEZ_GATT_DESCRIPTOR_1 value is added by iface_builder
 * @param target_property  [in] If null will return all properties for "GetAll" if provided will return "Get" value.
 *
 * @returns GVariant * or NULL do a NULL check if not null you need to unset
 *
 */
GVariant *search_dbus_object(GVariant *dbus_objects, const gchar *target_path, const gchar *target_interface, const gchar *target_property);

// const char *GATT_FLAGS_NONE[1] = { NULL }; // NO FLAGS
// const char *GATT_FLAGS_READ[2] = {"read", NULL};
// const char *GATT_FLAGS_READ_NOTIFY[3] = {"read", "notify", NULL};
// const char *GATT_FLAGS_READ_WRITE[4] = {"read", "write", "write-without-response", NULL};

#endif