#ifndef __LIB_V_BLUEZ_ADVERTISEMENT_DLL_H__
#define __LIB_V_BLUEZ_ADVERTISEMENT_DLL_H__
#include <stdbool.h>
#include <systemd/sd-bus.h>


typedef struct vbluez_dbus_advertisement
{
   
    sd_bus_vtable *vtable;

    //Note arrays should have NULL at end
    char **service_uuids; // Array of uuids ex: { GATT_SERVICE_HID_UUID_16, GATT_SERVICE_BATTERY_SERVICE_UUID_16, GATT_SERVICE_DEVICE_INFORMATION_UUID_16 }
    char **includes; // ex {tx-power}

    const char *application_path;      //application -> path  `/com/vbluez`
    const char *path;    // advertisement->path  `/com/vbluez/avd0`
    // Bluetooth adapter
    const char *adapter; // adapter -> path (org/vbluez/hci0)
    const char *type; // peripheral
    const char *local_name;

    uint16_t appearance; // EX APPEARANCE_GAMEPAD
    bool discoverable;
    struct {
        sd_bus_slot *slot;
        sd_bus *bus;
    } internal;

} vbluez_dbus_advertisement;


extern const sd_bus_vtable vbluez_advertisement_vtable[];


int vbluez_property_get_handler(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error);

int vbluez_property_set_handler(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *value,
    void *userdata,
    sd_bus_error *error);

int vbluez_handle_advertisement_release(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
int vbluez_register_advertisement(vbluez_dbus_advertisement *advertisement);
int vbluez_register_advertisement_async(vbluez_dbus_advertisement *advertisement);
void vbluez_unregister_advertisement(vbluez_dbus_advertisement *advertisement);
int vbluez_register_advertisement_object(vbluez_dbus_advertisement *advertisement);
void vbluez_unregister_advertisement_object(vbluez_dbus_advertisement *advertisement);
#endif
