/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#ifndef __LIB_V_BLUEZ_CORE_DLL_H__
#define __LIB_V_BLUEZ_CORE_DLL_H__

// DBUS Constnats

#define ORG_DBUS_PROPERTIES     "org.freedesktop.DBus.Properties"
#define ORG_DBUS_OBJECT_MANAGER "org.freedesktop.DBus.ObjectManager"

// Org Bluez
#define ORG_BLUEZ                          "org.bluez"
#define ORG_BLUEZ_LE_ADVERTISEMENT_1       "org.bluez.LEAdvertisement1" 
#define ORG_BLUEZ_LE_ADVERTISING_MANAGER_1 "org.bluez.LEAdvertisingManager1"

#define ORG_BLUEZ_GATT_ADAPTER_1        "org.bluez.Adapter1"
#define ORG_BLUEZ_GATT_MANAGER_1        "org.bluez.GattManager1"
#define ORG_BLUEZ_GATT_APPLICATION_1    "org.bluez.GattApplication1"
#define ORG_BLUEZ_GATT_SERVICE_1        "org.bluez.GattService1"
#define ORG_BLUEZ_GATT_CHARACTERISTIC_1 "org.bluez.GattCharacteristic1"
#define ORG_BLUEZ_GATT_DESCRIPTOR_1     "org.bluez.GattDescriptor1"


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

#define GATT_POWER_LEVEL_UUID_U16              "00002a19"
#define GATT_POWER_LEVEL_UUID                  "00002a19-0000-1000-8000-00805f9b34fb"


// BLUEZ MTU
#define V_BLUEZ_MTU_MAX_SIZE      23
#define V_BLUEZ_MTU_MAX_DATA_SIZE 20
#define V_BLUEZ_MTU_OVERHEAD       3

//  PHYSICAL LE LINK PACKET (Over-The-Air Frame)
// +-------------------+-------------------+---------------------------------------+
// |   L2CAP Header    |    ATT Header     |           Your Raw Payload (Data)     |
// |     (4 Bytes)     |     (3 Bytes)     |              (13 Bytes)               |
// +-------------------+-------------------+---------------------------------------+
// | Length | Chan ID  | Opcode | Handle   | x | y | rx | ry | buttons | z | rz | hat
// | (2B)   |  (2B)    |  (1B)  |  (2B)    |               (13 Bytes)              |
// +--------+----------+--------+----------+---------------------------------------+
// \______________________________________/\_______________________________________/
//              Protocol Overhead                              Actual Data
//                 (7 Bytes)                                   (13 Bytes)
//  Total Physical Air Payload = 20 Bytes

#define V_BLUEZ_MIN(a, b) ((a) < (b) ? (a) : (b))
#define V_BLUEZ_MTU_SIZE(STRUCT_PACKET_SIZE) \
    V_BLUEZ_MIN(((STRUCT_PACKET_SIZE) + V_BLUEZ_MTU_OVERHEAD), V_BLUEZ_MTU_MAX_SIZE)

#endif

