#ifndef __LIB_V_BLUEZ_GATT_SETUP_H__
#define __LIB_V_BLUEZ_GATT_SETUP_H__

#include "vbluez-gatt.h"

void init_config(bluez_gatt *config, const char *path, const hid_device_t *device, const hid_device_t *last_device, const vbluez_service_info_t *service_info, GDBusConnection *connection);
void delete_config(bluez_gatt *config);

#endif