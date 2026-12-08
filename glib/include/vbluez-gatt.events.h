
#ifndef __LIB_V_BLUEZ_GATT_EMIT_DLL_H__
#define __LIB_V_BLUEZ_GATT_EMIT_DLL_H__
#include <gio/gio.h>
#include "vbluez-core.h"

void emit(bluez_gatt_notify_info * hid_report);

void emit_on_change_delta(bluez_gatt_notify_info *hid_report);
void emit_on_change(bluez_gatt_notify_info * hid_report);

#endif