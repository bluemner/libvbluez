#ifndef __LIB_V_BLUEZ_ADVERTISEMENT_DLL_H__
#define __LIB_V_BLUEZ_ADVERTISEMENT_DLL_H__

#include <gio/gio.h>
#include "vbluez-core.h"

typedef struct dbus_advertisement
{

    
    const char *app;
    const char *path;    // advertisement->path
    const char *adapter; // adapter -> path
    
    int bluez_object;
    int dbus_objects;
    
    GDBusConnection *connection;
    GVariant* manager;
} dbus_advertisement;

/**
 * Create advertisement properties variant
 *
 * @returns GVariant G_VARIANT_TYPE("a{sv}")
 */
GVariant *create_advertisement_properties();

/**
 * Setup the introspect xml
 */
void setup_advertisement(dbus_advertisement *advertisement);

/**
 * Clear advertisement
 */
void clear_advertisement(dbus_advertisement *advertisement);

/**
 * Calls DBUS:
 * RegisterAdvertisement(object advertisement, dict options): Registers an advertisement object.
 * The advertisement parameter is the D-Bus object path of an object implementing the org.bluez.LEAdvertisement1 interface
 *
 * @param conn[out] Dbus connection
 * @param adapter_path[in] path to device normally /org/bluez/hci0 unless multiple devices
 * @param advertisement_path[in] path to device ex: /com/steamdeck/btplus/adv0
 */
void register_advertisement(dbus_advertisement *advertisement);

/**
 * Calls DBUS
 * UnregisterAdvertisement(object advertisement): Stops a previously registered advertisement
 *
 * @param conn[out] Dbus connection
 */
void unregister_advertisement(dbus_advertisement *advertisement);


void init_advertisement(dbus_advertisement *advertisement);
void delete_advertisement(dbus_advertisement *advertisement);
#endif
