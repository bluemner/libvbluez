#ifndef __LIB_V_BLUEZ_GATT_EVENTS_DLL_H__
#define __LIB_V_BLUEZ_GATT_EVENTS_DLL_H__

#include <systemd/sd-bus.h>


#include "vbluez-gatt.h"

void vbluez_emit(vbluez_gatt_dbus_info *info);
void vbluez_emit_on_change_delta(vbluez_gatt_dbus_info *info);
void vbluez_emit_on_change(vbluez_gatt_dbus_info *info);


int vbluez_property_get_bytes(sd_bus *bus, const char *path, const char *interface,
                          const char *property, sd_bus_message *reply,
                          void *userdata, sd_bus_error *ret_error);

int vbluez_property_get_battery(sd_bus *bus, const char *path, const char *interface,
                          const char *property, sd_bus_message *reply,
                          void *userdata, sd_bus_error *ret_error);

int property_set_rumble(sd_bus *bus, const char *path, const char *interface,
                          const char *property, sd_bus_message *reply,
                          void *userdata, sd_bus_error *ret_error);

int vbluez_property_get_uuid(sd_bus *bus, const char *path, const char *interface, 
                             const char *property, sd_bus_message *reply, 
                             void *userdata, sd_bus_error *ret_error);

int vbluez_property_get_value(sd_bus *bus, const char *path, const char *interface, 
                             const char *property, sd_bus_message *reply, 
                             void *userdata, sd_bus_error *ret_error);

int vbluez_property_get_parent(sd_bus *bus, const char *path, const char *interface,
                                const char *property, sd_bus_message *reply,
                                void *userdata, sd_bus_error *ret_error);

int vbluez_property_get_flags(sd_bus *bus, const char *path, const char *interface,
                                const char *property, sd_bus_message *reply,
                                void *userdata, sd_bus_error *ret_error);

int vbluez_property_get_notifying(sd_bus *bus, const char *path, const char *interface,
                                const char *property, sd_bus_message *reply,
                                void *userdata, sd_bus_error *ret_error);
int vbluez_property_get_notify_acquired(sd_bus *bus, const char *path, const char *interface,
                                const char *property, sd_bus_message *reply,
                                void *userdata, sd_bus_error *ret_error);
                                

int vbluez_handle_read_value(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
int vbluez_handle_write_value(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);

int vbluez_handle_acquire_notify(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);

int vbluez_handle_start_notify(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);
int vbluez_handle_stop_notify(sd_bus_message *m, void *userdata, sd_bus_error *ret_error);


#endif