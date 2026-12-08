
#ifndef __LIB_V_BLUEZ_DLL_H__
#define __LIB_V_BLUEZ_DLL_H__
#include "macros.h"
#include <stdlib.h>
#include <stdio.h>

#include "vbluez-advertisement.h"
#include "vbluez-gatt.register.h"
#include "vbluez-gatt.events.h"


typedef struct vbluez
{
    vbluez_gatt config;
    service_info_t service_info;
    vbluez_dbus_advertisement advertisement;

    char *alias;
    // Internal data use by program should not need to touch normally
    struct {
        sd_bus *bus;
    } internal;


} vbluez_t;

/*
 * Creates new object will not call vbluez_init(vbluez_t *bluez)
 */
vbluez_t* vbluez_new();

/*
 * Initialize the blues instance and starts the service
 *  
 *  * Connects to DBUS 
 *  * Creates Objects for BlueZ GATT Tree of services, characteristics and descriptors
 *  * Creates Object for BlueZ Advertisement
 *  * Registers BlueZ GATT application 
 *  * Registers advertisement
 */
int vbluez_init(vbluez_t *bluez);


/**
 * * Calls unregister functions in reverse order
 * * frees only .internal objects that where allocated as part of init. 
 */
void vbluez_destroy(vbluez_t *bluez);

/**
 * Calls free on all pointers in vbluez_t structure
 * 
 * 
 *  * vbluez_destroy
 *  * vbluez_free_gatt 
 */
void vbluez_free(vbluez_t *bluez);
DEFINE_FREE_P_FN(vbluez_t, vbluez_free)
#define _cleanup_vbluez_ _cleanup_(vbluez_free_p)


#endif
