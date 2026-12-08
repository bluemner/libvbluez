/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */

#ifndef __LIB_V_BLUEZ_GATT_REGISTER_H__
#define __LIB_V_BLUEZ_GATT_REGISTER_H__

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <stdbool.h>
#include <systemd/sd-bus.h>

#include "vbluez-core.h"
#include "vbluez-gatt.h"
#include "vbluez-advertisement.h"
#include "vbluez-gatt.events.h"





/**
 * vbluez_gatt_service_vtable
 *
 * +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
 * | Macro Type            | Member Name / Method | Input (in) | Output(out) | Handler Function           | Flags / Modifiers            |
 * +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
 * | SD_BUS_VTABLE_START   | —                    | —          | —           | —                          | 0                            |
 * | SD_BUS_PROPERTY       | "UUID"               | —          | "s" (Str)   | vbluez_property_get_uuid   | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_PROPERTY       | "Primary"            | —          | "b" (Bool)  | vbluez_property_get_parent | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_VTABLE_END     | —                    | —          | —           | —                          | —                            |
 * +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
 */
extern const sd_bus_vtable vbluez_gatt_service_vtable[];

/**
 * vbluez_gatt_read_characteristic_vtable
 *
 * +-----------------------+----------------------+---------------+----------------+----------------------------+------------------------------+
 * | Macro Type            | Member Name / Method | Input (in)    | Output (out)   | Handler Function           | Flags / Modifiers            |
 * +-----------------------+----------------------+---------------+----------------+----------------------------+------------------------------+
 * | SD_BUS_VTABLE_START   | —                    | —             | —              | —                          | 0                            |
 * | SD_BUS_PROPERTY       | "UUID"               | —             | "s" (String)   | vbluez_property_get_uuid   | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_PROPERTY       | "Service"            | —             | "o" (Obj Path) | vbluez_property_get_parent | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_PROPERTY       | "Flags"              | —             | "as" (Arr Str) | vbluez_property_get_flags  | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_METHOD         | "ReadValue"          | "a{sv}" (Dict)| "ay" (Arr Byte)| vbluez_handle_read_value   | SD_BUS_VTABLE_UNPRIVILEGED   |
 * | SD_BUS_VTABLE_END     | —                    | —             | —              | —                          | —                            |
 * +-----------------------+----------------------+---------------+----------------+----------------------------+------------------------------+
 */
extern const sd_bus_vtable vbluez_gatt_read_characteristic_vtable[];

/**
 * vbluez_gatt_write_characteristic_vtable
 *
 * +-----------------------+----------------------+------------+-------------+------------------------------------+------------------------------------+
 * | Macro Type            | Member Name / Method | Input (in) | Output(out) | Handler Function                   | Flags / Modifiers                  |
 * +-----------------------+----------------------+------------+-------------+------------------------------------+------------------------------------+
 * | SD_BUS_VTABLE_START   | —                    | —          | —           | —                                  | 0                                  |
 * | SD_BUS_PROPERTY       | "UUID"               | —          | "s" (Str)   | vbluez_property_get_uuid           | SD_BUS_VTABLE_PROPERTY_CONST       |
 * | SD_BUS_PROPERTY       | "Service"            | —          | "o" (Obj)   | vbluez_property_get_parent         | SD_BUS_VTABLE_PROPERTY_CONST       |
 * | SD_BUS_PROPERTY       | "Flags"              | —          | "as" (Arr)  | vbluez_property_get_flags          | SD_BUS_VTABLE_PROPERTY_CONST       |
 * | SD_BUS_METHOD         | "WriteValue"         | "aya{sv}"  | "" (Void)   | vbluez_handle_write_value          | SD_BUS_VTABLE_UNPRIVILEGED         |
 * | SD_BUS_METHOD         | "AcquireWrite"       | "a{sv}"    | "hq" (Fd,Q) | vbluez_handle_acquire_write        | SD_BUS_VTABLE_UNPRIVILEGED         |
 * | SD_BUS_PROPERTY       | "WriteAcquired"      | —          | "b" (Bool)  | vbluez_property_get_write_acquired | SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE|
 * | SD_BUS_VTABLE_END     | —                    | —          | —           | —                                  | —                                  |
 * +-----------------------+----------------------+------------+-------------+------------------------------------+------------------------------------+
 */
extern const sd_bus_vtable vbluez_gatt_write_characteristic_vtable[];


/**
 * vbluez_gatt_notification_characteristic_vtable
 *
 * +-----------------------+----------------------+------------+-------------+----------------------------------------+------------------------------------+
 * | Macro Type            | Member Name / Method | Input (in) | Output(out) | Handler Function                       | Flags / Modifiers                  |
 * +-----------------------+----------------------+------------+-------------+----------------------------------------+------------------------------------+
 * | SD_BUS_VTABLE_START   | —                    | —          | —           | —                                      | 0                                  |
 * | SD_BUS_PROPERTY       | "UUID"               | —          | "s" (Str)   | vbluez_property_get_uuid               | SD_BUS_VTABLE_PROPERTY_CONST       |
 * | SD_BUS_PROPERTY       | "Value"              | —          | "ay" (Arr)  | vbluez_property_get_value              | SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE|
 * | SD_BUS_PROPERTY       | "Service"            | —          | "o" (Obj)   | vbluez_property_get_parent             | SD_BUS_VTABLE_PROPERTY_CONST       |
 * | SD_BUS_PROPERTY       | "Flags"              | —          | "as" (Arr)  | vbluez_property_get_flags              | SD_BUS_VTABLE_PROPERTY_CONST       |
 * | SD_BUS_METHOD         | "ReadValue"          | "a{sv}"    | "ay" (Arr)  | vbluez_handle_read_value               | SD_BUS_VTABLE_UNPRIVILEGED         |
 * | SD_BUS_METHOD         | "StartNotify"        | ""         | "" (Void)   | vbluez_handle_start_notify             | SD_BUS_VTABLE_UNPRIVILEGED         |
 * | SD_BUS_METHOD         | "StopNotify"         | ""         | "" (Void)   | vbluez_handle_stop_notify              | SD_BUS_VTABLE_UNPRIVILEGED         |
 * | SD_BUS_PROPERTY       | "Notifying"          | —          | "b" (Bool)  | vbluez_property_get_notifying          | SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE|
 * | SD_BUS_METHOD         | "AcquireNotify"      | "a{sv}"    | "hq" (Fd,Q) | vbluez_handle_acquire_notify           | SD_BUS_VTABLE_UNPRIVILEGED         |
 * | SD_BUS_PROPERTY       | "NotifyAcquired"     | —          | "b" (Bool)  | vbluez_property_get_notify_acquired    | SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE|
 * | SD_BUS_VTABLE_END     | —                    | —          | —           | —                                      | —                                  |
 * +-----------------------+----------------------+------------+-------------+----------------------------------------+------------------------------------+
 */
extern const sd_bus_vtable vbluez_gatt_notification_characteristic_vtable[];

/**
 * vbluez_gatt_descriptor_vtable
 *
 * +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
 * | Macro Type            | Member Name / Method | Input (in) | Output(out) | Handler Function           | Flags / Modifiers            |
 * +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
 * | SD_BUS_VTABLE_START   | —                    | —          | —           | —                          | 0                            |
 * | SD_BUS_PROPERTY       | "UUID"               | —          | "s" (Str)   | vbluez_property_get_uuid   | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_PROPERTY       | "Flags"              | —          | "as" (Arr)  | vbluez_property_get_flags  | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_PROPERTY       | "Characteristic"     | —          | "o" (Obj)   | vbluez_property_get_parent | SD_BUS_VTABLE_PROPERTY_CONST |
 * | SD_BUS_METHOD         | "ReadValue"          | "a{sv}"    | "ay" (Arr)  | vbluez_handle_read_value   | SD_BUS_VTABLE_UNPRIVILEGED   |
 * | SD_BUS_VTABLE_END     | —                    | —          | —           | —                          | —                            |
 * +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
 */
extern const sd_bus_vtable vbluez_gatt_descriptor_vtable[];

/**
* vbluez_battery_characteristic_vtable
* +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
* | Macro Type            | Member Name / Method | Input (in) | Output(out) | Handler Function           | Flags / Modifiers            |
* +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
* | SD_BUS_VTABLE_START   | —                    | —          | —           | —                          | 0                            |
* | SD_BUS_PROPERTY       | "UUID"               | —          | "s" (Str)   | vbluez_property_get_uuid   | SD_BUS_VTABLE_PROPERTY_CONST |
* | SD_BUS_PROPERTY       | "Value"              | —          | "y" (Byte)  | vbluez_property_get_battery| 0                            |
* | SD_BUS_VTABLE_END     | —                    | —          | —           | —                          | —                            |
* +-----------------------+----------------------+------------+-------------+----------------------------+------------------------------+
*/
extern const sd_bus_vtable vbluez_gatt_battery_characteristic_vtable[];


/** 
BlueZ GATT Characteristic Flags

• read Allows clients to read the value.
• write Allows clients to write the value (with response).
• write-without-response Allows fast writes (no link-layer response).
• notify Allows clients to subscribe to unacknowledged updates.
• indicate Allows clients to subscribe to acknowledged updates.
• encrypt-read Requires an encrypted link to read.
• encrypt-write Requires an encrypted link to write.
• encrypt-authenticated-read Requires encrypted and authenticated (MITM protection) link to read.
• encrypt-authenticated-write Requires encrypted and authenticated link to write.
• secure-read Requires LE Secure Connections to read.
• secure-write Requires LE Secure Connections to write.
• broadcast Allows the characteristic to be broadcasted.
• authenticated-signed-writes Allows signed writes.
• extended-properties Indicates extended properties are present.
• reliable-write Allows reliable (queued) writes.
• writable-auxiliaries Allows writing to the user description descriptor.
• authorize Forces BlueZ to request authorization from your application before granting client access.
• acquire-write Tells BlueZ your application prefers a direct file descriptor (socket/MTU pipe) for receiving write streams rather than handling individual D-Bus method calls.
• acquire-notify Tells BlueZ your application prefers a direct file descriptor for pushing notification data out, avoiding D-Bus IPC overhead for high-frequency streaming.
*/



int vbluez_register_gatt_application_async(vbluez_profile *profile);
int vbluez_register_gatt_application(vbluez_profile *profile);
int vbluez_unregister_gatt_application(vbluez_profile *profile);

void vbluez_register_services(vbluez_profile *profile);
void vbluez_unregister_services(vbluez_profile *profile);

int vbluez_profile_register(vbluez_profile *profile);
void vbluez_profile_unregister(vbluez_profile *profile);


#endif