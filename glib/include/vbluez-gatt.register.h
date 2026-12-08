
#ifndef __LIB_V_BLUEZ_GATT_REGISTER_H__
#define __LIB_V_BLUEZ_GATT_REGISTER_H__
#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <gio/gio.h>

#include "vbluez-core.h"
#include "vbluez-gatt.h"
#include "vbluez-gatt.events.h"
#include "vbluez-advertisement.h"

int register_alias_property(bluez_gatt *config);

int register_gatt_application(bluez_gatt *config, dbus_advertisement *advertisement);

void unregister_gatt_application(bluez_gatt *config);

/**
 * Creates the Bluez & DBus objects for bluethooth.
 *
 * @param connection GDBusConnection
 * @param config bluez_gatt
 * @param xml_data [in] DBUS XML about interfaces
 * @param bluez_interface [in] Name of bluez interface ex: ORG_BLUEZ_GATT_SERVICE_1
 * @param path [in]
 * @param method_call [in] will be registered on the objects
 * @param bluez_object    [out] objects fd number needed to unregister
 * @param dbus_properties [out] objects fd number needed to unregister
 */
void register_objects_helper(
    GDBusConnection *connection,
    bluez_gatt *config,
    const char *xml_data,
    const char *bluez_interface,
    const char *path,
    void *method_call,
    void *method_free,
    gpointer user_data,
    uint32_t *bluez_object,
    uint32_t *dbus_properties);



static void on_read_value(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data);

static void on_write_value(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data);

static void on_properties(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data);

 static void on_notification(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data);

static void on_rumble(GDBusConnection *connection,
        const gchar *sender,
        const gchar *object_path,
        const gchar *interface_name,
        const gchar *method_name,
        GVariant *parameters,
        GDBusMethodInvocation *invocation,
        gpointer user_data);


/**
 * GVariant *dbus_objects a{oa{sa{sv}}}
 *
 * @param[out] config
 * @return GVariant config->dbus_objects a{oa{sa{sv}}}
 */
GVariant * create_managed_objects(bluez_gatt *config);

void register_bluez(bluez_gatt *config);
void unregister(bluez_gatt *config);

#endif