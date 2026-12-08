#include "vbluez-advertisement.h"

/**
 *  XML Definition for org.bluez.LEAdvertisement1 and
 *                    org.freedesktop.DBus.Properties
 * for Get,GetALL, and Set
 */
static const char introspect_xml[] =
    "<node>"
    "  <interface name='org.bluez.LEAdvertisement1'>"
    "    <method name='Release' />"
    "    <property name='Type' type='s' access='read' />"
    "    <property name='ServiceUUIDs' type='as' access='read' />"
    "    <property name='LocalName' type='s' access='read' />"
    "    <property name='Appearance' type='q' access='read' />"
    "    <property name='Discoverable' type='b' access='read' />"
    "    <property name='Includes' type='as' access='read' />"
    "  </interface>"
    "  <interface name='org.freedesktop.DBus.Properties'>"
    "    <method name='Get'>"
    "      <arg type='s' direction='in' />"
    "      <arg type='s' direction='in' />"
    "      <arg type='v' direction='out' />"
    "    </method>"
    "    <method name='GetAll'>"
    "      <arg name='interface_name' type='s' direction='in' />"
    "      <arg name='props' type='a{sv}' direction='out' />"
    "    </method>"
    "    <method name='Set'>"
    "      <arg type='s' direction='in' />"
    "      <arg type='s' direction='in' />"
    "      <arg type='v' direction='in' />"
    "    </method>"
    "  </interface>"
    "</node>";

GVariant *create_advertisement_properties()
{
    GVariantBuilder builder;
    g_variant_builder_init(&builder, G_VARIANT_TYPE("a{sv}"));

    // All entries must use "{sv}" to match the builder's initialization
    g_variant_builder_add(&builder, "{sv}", "Type", g_variant_new_string("peripheral"));
    g_variant_builder_add(&builder, "{sv}", "Appearance", g_variant_new_uint16(APPEARANCE_GAMEPAD));

    const char *uuids[] = {
        GATT_SERVICE_HID_UUID_16,
        GATT_SERVICE_BATTERY_SERVICE_UUID_16,
        GATT_SERVICE_DEVICE_INFORMATION_UUID_16,
        NULL};
    g_variant_builder_add(&builder, "{sv}", "ServiceUUIDs", g_variant_new_strv(uuids, -1));

    g_variant_builder_add(&builder, "{sv}", "LocalName", g_variant_new_string("Steam Deck BT"));

    // Fixed: Key must be 's' (string), and value must be wrapped in g_variant_new_variant
    g_variant_builder_add(&builder, "{sv}", "Discoverable", g_variant_new_boolean(TRUE));

    const char *includes[] = {"tx-power", NULL};
    g_variant_builder_add(&builder, "{sv}", "Includes", g_variant_new_strv(includes, -1));
    g_print("🟠 create_advertisement_properties\n");
    return g_variant_builder_end(&builder);
}

/**
 * on method call
 *
 * GDBusInterfaceMethodCallFunc:
 *
 * @connection: A #GDBusConnection.
 * @sender: (nullable): The unique bus name of the remote caller, or `NULL` if
 *     not specified by the caller, e.g. on peer-to-peer connections.
 * @object_path: The object path that the method was invoked on.
 * @interface_name: (nullable): The D-Bus interface name the method was invoked on,
 *     or `NULL` if not specified by the sender.
 * @method_name: The name of the method that was invoked.
 * @parameters: A #GVariant tuple with parameters.
 * @invocation: (transfer full): A #GDBusMethodInvocation object that must be used to return a value or error.
 * @user_data: The @user_data #gpointer passed to g_dbus_connection_register_object().
 *
 */
static void on_method_call(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data)
{

    g_print("⚪ Got Message: %s\n", method_name);
    // TODO: implement Get

    if (g_strcmp0(method_name, "Get") == 0)
    {
        const gchar *target_interface, *target_property;
        g_variant_get(parameters, "(&s&s)", &target_interface, &target_property);
        g_print("⚪ Get [%s][%s][%s][%s]...\n",sender, object_path, target_interface, target_property);
        GVariant *result = search_dbus_object(create_advertisement_properties(), object_path, target_interface, target_property);
        if (result == NULL)
        {
            g_dbus_method_invocation_return_dbus_error(
                invocation, "org.freedesktop.DBus.Error.InvalidArgs", "Unknown Property");
            return;
        }
        g_dbus_method_invocation_return_value(invocation, result);
    }
    else if (g_strcmp0(method_name, "GetAll") == 0)
    {

        g_print("⚪ Reading properties [%s][%s]\n", sender, object_path);
        GVariant *objects = create_advertisement_properties();

        g_dbus_method_invocation_return_value(invocation, g_variant_new("(@a{sv})", objects));

        g_print("⚪ ok\n");
    }
    else if (g_strcmp0(method_name, "Set") == 0)
    {
        g_print("⚪ Set [%s][%s]\n", sender, object_path);
        g_dbus_method_invocation_return_value(invocation, NULL);
        g_print("⚪ ok\n");
    }
    else
    {
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}

static void on_advertisement_method_call(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data)
{

    if (!strcmp(method_name, "Release"))
    {
        g_print("⚪ Release [%s][%s]\n", sender, object_path);
        g_dbus_method_invocation_return_value(invocation, NULL);
        g_print("⚪ ok\n");
    }
    else
    {
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}

GVariant *on_advertisement_get_call(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *property_name,
    GError **error,
    gpointer user_data)
{
    g_print("⚪ On advertisement get call: %s\n", property_name);
    return search_dbus_object(create_advertisement_properties(), object_path, interface_name, property_name);
}

void setup_advertisement(dbus_advertisement *advertisement)
{
    GError *error = NULL;

    GDBusNodeInfo *xml = g_dbus_node_info_new_for_xml(introspect_xml, &error);
    if (error != NULL)
    {
        g_printerr("🚨 Failed loading introspect_xml: %s\n", error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully loaded introspect_xml\n");
    }

    /* interface 'org.bluez.LEAdvertisement1' */
    GDBusInterfaceInfo *LEAdvertisement1 = g_dbus_node_info_lookup_interface(
        xml, ORG_BLUEZ_LE_ADVERTISEMENT_1);

    GDBusInterfaceVTable interface_vtable = {
        .method_call = on_advertisement_method_call,
        .get_property = on_advertisement_get_call,
        .set_property = NULL};

    advertisement->bluez_object = g_dbus_connection_register_object(
        advertisement->connection,
        advertisement->path,
        LEAdvertisement1,
        &interface_vtable,
        NULL,
        NULL,
        &error);

    if (error != NULL)
    {
        g_printerr("🚨 Failed advertising object[%s]: %s\n", ORG_BLUEZ_LE_ADVERTISEMENT_1, error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully advertisement object[%s]\n", ORG_BLUEZ_LE_ADVERTISEMENT_1);
    }

    /* interface 'org.freedesktop.DBus.Properties' */
    GDBusInterfaceInfo *DBusProperties = g_dbus_node_info_lookup_interface(
        xml, ORG_DBUS_PROPERTIES);

    GDBusInterfaceVTable interface_vtable2 = {
        .method_call = on_method_call,
        .get_property = NULL,
        .set_property = NULL};

    advertisement->dbus_objects = g_dbus_connection_register_object(
        advertisement->connection,
        advertisement->path,
        DBusProperties,
        &interface_vtable2,
        NULL,
        NULL,
        &error);

    if (error != NULL)
    {
        g_printerr("🚨 Failed advertising Dbus object[%s]: %s\n", ORG_DBUS_PROPERTIES, error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully advertisement Dbus object[%s]\n", ORG_DBUS_PROPERTIES);
    }
    g_dbus_node_info_unref(xml);
}

void clear_advertisement(dbus_advertisement *advertisement)
{
    if (advertisement == NULL)
        return;
    g_print("🌀 Unregistering advertising object\n");

    if (advertisement->bluez_object != 0)
    {
        if (g_dbus_connection_unregister_object(advertisement->connection, advertisement->bluez_object))
        {
            g_print("✅ Successfully cleared LEAdvertisement1_FP\n");
        }
        else
        {
            g_print("🚨 Failed to unregister LEAdvertisement1_FP   \n");
        }
    }
    if (advertisement->dbus_objects != 0)
    {
        if (g_dbus_connection_unregister_object(advertisement->connection, advertisement->dbus_objects))
        {
            g_print("✅ Successfully cleared DBusProperties_FP\n");
        }
        else
        {
            g_print("🚨 Failed to unregister DBusProperties_FP \n");
        }
    }
}

static void on_register_advertisement_finished(GObject *source, GAsyncResult *res, gpointer user_data)
{
    GError *error = NULL;
    GVariant *result = g_dbus_connection_call_finish(G_DBUS_CONNECTION(source), res, &error);

    if (error)
    {
        g_printerr("❌ Registration Failed: %s\n", error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Advertisement Registered Successfully!\n");
        g_variant_unref(result);
    }
}

void register_advertisement(dbus_advertisement *advertisement)
{
    // GError *error = NULL;
    // Set appearance to Keyboard (0x03C1)
    GVariant *advertisement_props = create_advertisement_properties();
    g_print("🌀 Registering Advertisement; Can take a sec.\n");

    GVariant *opv = g_variant_new("(o@a{sv})", advertisement->path, advertisement_props);
    g_dbus_connection_call(
        advertisement->connection,
        ORG_BLUEZ,
        advertisement->adapter,
        ORG_BLUEZ_LE_ADVERTISING_MANAGER_1,
        "RegisterAdvertisement",
        opv,
        NULL,
        G_DBUS_CALL_FLAGS_NONE,
        -1,
        NULL,
        on_register_advertisement_finished, // Callback happens when BlueZ is done
        advertisement);
}

void unregister_advertisement(dbus_advertisement *advertisement)
{

    GError *error = NULL;
    GVariant *result;
    if (advertisement->manager == NULL)
        return;
    // Call the method on the LEAdvertisingManager1 interface
    result = g_dbus_connection_call_sync(
        advertisement->connection,
        ORG_BLUEZ,                                 // Bus Name
        advertisement->adapter,                    // Object Path (e.g., "/org/bluez/hci0")
        ORG_BLUEZ_LE_ADVERTISING_MANAGER_1,        // Interface
        "UnregisterAdvertisement",                 // Method
        g_variant_new("(o)", advertisement->path), // Parameters
        NULL,                                      // Expected reply type
        G_DBUS_CALL_FLAGS_NONE,                    // DBUS Call flags
        5000,                                      // Default timeout
        NULL,                                      // Cancellable
        &error                                     // Error Message
    );

    if (error != NULL)
    {
        g_printerr("🚨 Failed to unregister: %s\n", error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully unregistered advertisement: %s\n", advertisement->path);
        g_variant_unref(result);
    }
    g_variant_unref(advertisement->manager);
}

void init_advertisement(dbus_advertisement *advertisement)
{
    advertisement->dbus_objects = 0;
    advertisement->bluez_object = 0;
}

void delete_advertisement(dbus_advertisement *advertisement)
{
    clear_advertisement(advertisement);
    unregister_advertisement(advertisement);
}
