
#ifndef __LIB_V_BLUEZ_DLL_H__
#define __LIB_V_BLUEZ_DLL_H__

#include <stdlib.h>
#include <gio/gio.h>
#include <stdio.h>

#include "vbluez-advertisement.h"
#include "vbluez-gatt.h"
#include "vbluez-gatt.register.h"
#include "vbluez-gatt.setup.h"
#include "vbluez-gatt.events.h"

typedef struct bluez
{
    bluez_gatt config;
    hid_device_t *device;
    hid_device_t * last_device;
    service_info_t service_info;
    dbus_advertisement advertisement;
    GDBusConnection *connection;
    

    char *alias;
    char *adapter_path;
    char *application_path;
    char *advertisement_path;


}vbluez_t;

int bluez_init(vbluez_t* bluez);
int bluez_start(vbluez_t* bluez);
void bluez_free(vbluez_t* bluez);
void bluez_setup(vbluez_t *bluez);
#endif
