#include "vbluez-gatt.register.h"

int register_alias_property(bluez_gatt *config)
{
    GError *error = NULL;
    GVariantBuilder options;
    GVariant *result;
    g_variant_builder_init(&options, G_VARIANT_TYPE("a{sv}"));
    g_print("🌀 Registering Alias [%s]\n", config->alias);
    // BlueZ calls your ObjectManager at this path to find 1812 (HID) service
    GVariant *parameters = g_variant_new("(ssv)", ORG_BLUEZ_GATT_ADAPTER_1, "Alias", g_variant_new_string(config->alias));
    result = g_dbus_connection_call_sync(
        config->connection,
        ORG_BLUEZ,              // Bus Name
        config->adapter_path,   // Object Path (e.g., "/org/bluez/hci0")
        ORG_DBUS_PROPERTIES,    // Interface
        "Set",                  // Method
        parameters,             // Parameters
        NULL,                   // Expected reply type
        G_DBUS_CALL_FLAGS_NONE, // DBUS Call flags
        G_MAXINT,               // Default timeout
        NULL,                   // Cancellable
        &error                  // Error Message
    );

    if (error)
    {
        g_printerr("🚨 Registration %s Failed: %s\n", ORG_BLUEZ_GATT_MANAGER_1, error->message);
        g_error_free(error);
        return 0;
    }
    else
    {
        g_print("✅ Successfully Registered GATT: %s\n", config->application->info->path);
        g_variant_unref(result);
    }
    return 1;
}

static void on_register_app_finished(GObject *source, GAsyncResult *res, gpointer user_data)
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
        g_print("✅ Application Registered Successfully!\n");
        g_variant_unref(result);
        register_advertisement(user_data);
    }
}

int register_gatt_application(bluez_gatt *config, dbus_advertisement *advertisement)
{
    GVariantBuilder options;
    g_variant_builder_init(&options, G_VARIANT_TYPE("a{sv}"));
    g_print("🌀 Registering Gatt Application [%s][%s]\n", config->adapter_path, config->application->info->path);

    GVariant *parameters = g_variant_new("(oa{sv})", config->application->info->path, &options);

    // BlueZ calls your ObjectManager at this path to find 1812 (HID) service
    // config->gatt_manager = g_dbus_connection_call_sync(
    //     config->connection,
    //     ORG_BLUEZ,                                                            // Bus Name
    //     config->adapter_path,                                                 // Object Path (e.g., "/org/bluez/hci0")
    //     ORG_BLUEZ_GATT_MANAGER_1,                                             // Interface
    //     "RegisterApplication",                                                // Method
    //     parameters,                                                                      // Parameters
    //     NULL,                                                                 // Expected reply type
    //     G_DBUS_CALL_FLAGS_NONE,                                               // DBUS Call flags
    //     30000,                                                             // Default timeout
    //     NULL,                                                                 // Cancellable
    //     &error                                                                // Error Message
    // );
    // if (error)
    // {
    //     g_printerr("🚨 Registration %s Failed: %s\n", ORG_BLUEZ_GATT_MANAGER_1, error->message);
    //     g_error_free(error);
    //     return 0;
    // }
    // else
    // {
    //     g_print("✅ Successfully Registered GATT: %s\n", config->application->info->path);
    // }
    g_dbus_connection_call(
        config->connection,
        ORG_BLUEZ,
        config->adapter_path,
        ORG_BLUEZ_GATT_MANAGER_1,
        "RegisterApplication",
        parameters,
        NULL,
        G_DBUS_CALL_FLAGS_NONE,
        -1,
        NULL,
        on_register_app_finished, // Callback happens when BlueZ is done
        advertisement);

    return 1;
}

void unregister_gatt_application(bluez_gatt *config)
{
    GError *error = NULL;
    GVariant *result;
    if (config->gatt_manager == NULL)
        return;

    result = g_dbus_connection_call_sync(
        config->connection,
        ORG_BLUEZ,                                             // Bus Name
        config->adapter_path,                                  // Object Path (e.g., "/org/bluez/hci0")
        ORG_BLUEZ_GATT_MANAGER_1,                              // Interface
        "UnregisterApplication",                               // Method
        g_variant_new("(o)", config->application->info->path), // Parameters
        NULL,                                                  // Expected reply type
        G_DBUS_CALL_FLAGS_NONE,                                // DBUS Call flags
        G_MAXINT,                                              // Default timeout
        NULL,                                                  // Cancellable
        &error                                                 // Error Message
    );
    if (error != NULL)
    {
        g_printerr("🚨 Failed to Unregister GATT Application: %s\n", error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully Unregistered GAT ApplicationT: %s\n", config->application->info->path);
        g_variant_unref(result);
    }
    g_variant_unref(config->gatt_manager);
}

static void on_object_manager(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data)
{

    bluez_gatt *config = (bluez_gatt *)user_data;

    if (g_strcmp0(method_name, "GetManagedObjects") == 0)
    {

        GVariant *objects = create_managed_objects(config);
        // g_print("Type: %s\n", g_variant_get_type_string(objects));
        g_print("⚪ On Application Message: %s [%s]\n", method_name, config->application->info->path);

        g_dbus_method_invocation_return_value(invocation, g_variant_new("(@a{oa{sa{sv}}})", objects));
    }
    else
    {
        g_print("🟣 On Application Message: %s\n", method_name);
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}

GVariant *on_object_manager_get_call(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *property_name,
    GError **error,
    gpointer user_data)
{
    bluez_gatt *config = (bluez_gatt *)user_data;

    g_print("⚪ On Object Manager GET: %s\n", property_name);
    return search_dbus_object(create_managed_objects(config), object_path, interface_name, property_name);
}

void register_object_manager(bluez_gatt *config)
{
    GError *error = NULL;
    GDBusNodeInfo *xml = g_dbus_node_info_new_for_xml(config->application->info->xml, &error);

    if (error != NULL)
    {
        g_printerr("Failed XML Register application object[%s]: %s\n", config->application->info->path, error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully XML Register application object[%s]\n", config->application->info->path);
    }
    GDBusInterfaceVTable interface_vtable = {
        .method_call = on_object_manager,
        .get_property = on_object_manager_get_call,
        .set_property = NULL};

    config->application->info->dbus_properties = g_dbus_connection_register_object(
        config->connection, // Connection
        config->application->info->path,
        xml->interfaces[0],
        &interface_vtable,
        ((gpointer)config),
        NULL,
        &error);

    if (error != NULL)
    {
        g_printerr("Failed Register application object[%s]: %s\n", config->application->info->path, error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully Register application object[%s]\n", config->application->info->path);
    }
    g_dbus_node_info_unref(xml);
}

void add_report_reference_descriptor(GVariantBuilder *root_builder, bluez_gatt_dbus_info *characteristic, bluez_gatt_dbus_info *descriptor)
{
    GVariantBuilder prop_builder;
    g_variant_builder_init(&prop_builder, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&prop_builder, "{sv}", "UUID", g_variant_new_string(descriptor->uuid));
    g_variant_builder_add(&prop_builder, "{sv}", "Characteristic", g_variant_new_object_path(characteristic->path));
    const char *flags[] = {"read", NULL};
    g_variant_builder_add(&prop_builder, "{sv}", "Flags", g_variant_new_strv(flags, -1));

    GVariantBuilder iface_builder;
    g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("a{sa{sv}}"));
    g_variant_builder_add(&iface_builder, "{sa{sv}}", descriptor->bluez_interface, &prop_builder);
    g_variant_builder_add(root_builder, "{oa{sa{sv}}}", descriptor->path, &iface_builder);
}

void add_report_reference_characteristic(GVariantBuilder *root_builder, bluez_gatt_service *service, bluez_gatt_characteristic *characteristic)
{

    GVariantBuilder iface_builder;
    GVariantBuilder prop_builder;

    g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("a{sa{sv}}"));
    g_variant_builder_init(&prop_builder, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&prop_builder, "{sv}", "UUID", g_variant_new_string(characteristic->info->uuid));
    g_variant_builder_add(&prop_builder, "{sv}", "Service", g_variant_new_object_path(service->info->path));

    g_variant_builder_add(&prop_builder, "{sv}", "Flags", g_variant_new_strv(characteristic->info->flags, -1));
    size_t size = characteristic->descriptors_size + 1;
    const char **descriptors = g_new0(const char *, size);
    g_debug("Size %ld - %ld\n", size, characteristic->descriptors_size);
    for (int i = 0; i < characteristic->descriptors_size; i++)
    {
        descriptors[i] = characteristic->descriptors[i]->info->path;
    }
    g_variant_builder_add(&prop_builder, "{sv}", "Descriptors", g_variant_new_objv(descriptors, -1));
    g_free(descriptors);

    g_variant_builder_add(&iface_builder, "{sa{sv}}", characteristic->info->bluez_interface, &prop_builder);
    g_variant_builder_add(root_builder, "{oa{sa{sv}}}", characteristic->info->path, &iface_builder);
}

void add_report_reference_service(GVariantBuilder *root_builder, bluez_gatt_service *service)
{

    GVariantBuilder iface_builder;
    GVariantBuilder prop_builder;
    g_variant_builder_init(&iface_builder, G_VARIANT_TYPE("a{sa{sv}}"));
    g_variant_builder_init(&prop_builder, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&prop_builder, "{sv}", "UUID", g_variant_new_string(service->info->uuid));
    g_variant_builder_add(&prop_builder, "{sv}", "Primary", g_variant_new_boolean(TRUE));
    // const char *characteristics[11]; // 10 elements + 1 for NULL
    size_t size = service->characteristics_size + 1;
    const char **characteristics = g_new0(const char *, size);
    for (int i = 0; i < service->characteristics_size; i++)
    {
        characteristics[i] = service->characteristics[i]->info->path;
    }
    g_variant_builder_add(&prop_builder, "{sv}", "Characteristics", g_variant_new_objv(characteristics, -1));
    g_free(characteristics);

    g_variant_builder_add(&iface_builder, "{sa{sv}}", ORG_BLUEZ_GATT_SERVICE_1, &prop_builder);
    g_variant_builder_add(root_builder, "{oa{sa{sv}}}", service->info->path, &iface_builder);
}

GVariant *create_managed_objects(bluez_gatt *config)
{

    GVariantBuilder root_builder;
    g_variant_builder_init(&root_builder, G_VARIANT_TYPE("a{oa{sa{sv}}}"));
    bluez_gatt_service *service;
    bluez_gatt_characteristic *characteristic;
    // com/steamdeck/btplus/service0 hid

    for (int k = 0; k < config->application->services_size; k++)
    {
        service = config->application->services[k];
        if (service == NULL)
            continue;
        // /com/steamdeck/btplus/service0
        g_print("Creating %s\n", service->info->path);
        add_report_reference_service(&root_builder, service);
        // /com/steamdeck/btplus/service[0]/char[N]/
        for (int i = 0; i < service->characteristics_size; i++)
        {
            characteristic = service->characteristics[i];
            g_print("Creating %s\n", characteristic->info->path);
            add_report_reference_characteristic(&root_builder, service, characteristic);
            // /com/steamdeck/btplus/service0/char[i]/desc[j]
            for (int j = 0; j < characteristic->descriptors_size; ++j)
            {
                g_print("Creating %s\n", characteristic->descriptors[j]->info->path);
                add_report_reference_descriptor(&root_builder, characteristic->info, characteristic->descriptors[j]->info);
            }
        }
    }
    g_print("🟠 create_managed_objects\n");
    return g_variant_builder_end(&root_builder);
}

static gboolean send_notification(gpointer user_data)
{
    bluez_gatt_notify_info *hid_report = (bluez_gatt_notify_info *)user_data;
    emit_on_change(hid_report);
    return hid_report->notify;
}

static void on_properties(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data)
{
    bluez_gatt *config = (bluez_gatt *)user_data;
    g_print("⚪ on_properties [%s] [%s] [%s] \n", object_path, interface_name, method_name);

    if (g_strcmp0(method_name, "Get") ==0)
    {
        const gchar *target_interface, *target_property;
        g_variant_get(parameters, "(&s&s)", &target_interface, &target_property);
        GVariant *result = search_dbus_object(config->dbus_objects, object_path, target_interface, target_property);
        if (result == NULL)
        {
            g_dbus_method_invocation_return_dbus_error(
                invocation, "org.freedesktop.DBus.Error.InvalidArgs", "Unknown Property");
            return;
        }
        g_dbus_method_invocation_return_value(invocation, result);
    }
    else if (g_strcmp0(method_name, "GetAll") ==0)
    {
        const gchar *target_interface;
        g_variant_get(parameters, "(&s)", &target_interface);
        GVariant *result = search_dbus_object(config->dbus_objects, object_path, target_interface, NULL);
        if (result == NULL)
        {
            g_dbus_method_invocation_return_dbus_error(
                invocation, "org.freedesktop.DBus.Error.InvalidArgs", "Target Path or Interface is wrong");
            return;
        }

        g_dbus_method_invocation_return_value(invocation, result);
    }
    else
    {
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}

static void on_read_value(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data)
{
    g_print("⚪ on_read_value [%s] [%s] [%s] \n", object_path, interface_name, method_name);
    if (g_strcmp0(method_name, "ReadValue") == 0)
    {
        bluez_gatt_dbus_info *config = (bluez_gatt_dbus_info *)user_data;
        if(config->data == NULL){
            g_printerr("🚨 Data is not set \n");
            g_dbus_method_invocation_return_value(invocation, NULL);
            return;
        }
        GVariant* data = g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE, config->data, *config->data_size, 1);
        GVariant *bytes = g_variant_new("(@ay)", data);
        g_dbus_method_invocation_return_value(invocation, bytes);
    }
    else
    {
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}


static void on_write_value(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data)
{
    g_print("⚪ on_write_value [%s] [%s] [%s] \n", object_path, interface_name, method_name);
    if (g_strcmp0(method_name, "WriteValue") == 0)
    {
        g_dbus_method_invocation_return_value(invocation, NULL);
    }
    else
    {
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}

static void on_rumble(GDBusConnection *connection,
                      const gchar *sender,
                      const gchar *object_path,
                      const gchar *interface_name,
                      const gchar *method_name,
                      GVariant *parameters,
                      GDBusMethodInvocation *invocation,
                      gpointer user_data)
{

    if (g_strcmp0(method_name, "ReadValue") ==0)
    {
        GVariant *data = g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE, HID_REPORT_RUMBLE_OUT, sizeof(HID_REPORT_RUMBLE_OUT), 1);
        GVariant *bytes = g_variant_new("(ay)", data);
        g_dbus_method_invocation_return_value(invocation, bytes);
    }
    else if (g_strcmp0(method_name, "WriteValue") ==0)
    {
        GVariantIter *iter;
        GVariant *options;
        const guchar *data;
        gsize n_elements;

        // 1. Unpack parameters: (ay a{sv})
        // 'ay' is the byte array (the rumble command)
        // 'a{sv}' are options (like "offset" or "type")
        g_variant_get(parameters, "(aya{sv})", &iter, &options);

        // 2. Extract the actual rumble bytes
        GVariant *value_variant = g_variant_iter_next_value(iter);
        data = (const guchar *) g_variant_get_fixed_array(value_variant, &n_elements, sizeof(guchar));

        if (n_elements > 0)
        {
            // --- ACTION: SEND TO HARDWARE ---
            // Example: trigger_motors(data, n_elements);
            g_print("Rumble received! First byte: 0x%02x (Total: %lu bytes)\n", data[0], n_elements);
        }

        // 3. Handle Method Return
        // Important: "Write Without Response" (WOB) still triggers this D-Bus call.
        // Even for WOB, you MUST return an empty result to D-Bus to complete the invocation.
        g_dbus_method_invocation_return_value(invocation, NULL);

        // 4. Cleanup
        g_variant_iter_free(iter);
        g_variant_unref(value_variant);
        g_variant_unref(options);
    }
    else
    {
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}

static void on_notification(
    GDBusConnection *connection,
    const gchar *sender,
    const gchar *object_path,
    const gchar *interface_name,
    const gchar *method_name,
    GVariant *parameters,
    GDBusMethodInvocation *invocation,
    gpointer user_data)
{
    bluez_gatt_notify_info *hid_report = (bluez_gatt_notify_info *)user_data;
    g_print("⚪ on_notification [%s] [%s] [%s] \n", object_path, interface_name, method_name);
    if (g_strcmp0(method_name, "ReadValue")==0)
    {
        g_print("✔️ on_notification ReadValue\n");
        if(hid_report == NULL || hid_report->report == NULL){
            g_printerr("🚨 Report is not set \n");
        }
        GVariant *value_array = g_variant_new_fixed_array(
            G_VARIANT_TYPE_BYTE,
            hid_report->report,
            hid_report->report_size,
            sizeof(uint8_t));
        GVariant *bytes = g_variant_new("(@ay)",value_array);

        g_print("Type: %s\n", g_variant_get_type_string(bytes));
        g_dbus_method_invocation_return_value(invocation, bytes);
    }
    else if (g_strcmp0(method_name, "StartNotify") ==0)
    {
        if (hid_report->notify == true)
        {
            return;
        }
        g_print("✔️ Starting Notifications\n");
        hid_report->notify = true;
        if (hid_report->report_rate > 0)
        {
            g_print("⚫ Adding Timeout\n");
            // Might need to change priority
            g_timeout_add(hid_report->report_rate, send_notification, hid_report);
            //g_timeout_add_full(G_PRIORITY_HIGH_IDLE, hid_report->report_rate, send_notification, hid_report, NULL);
        }

        g_dbus_method_invocation_return_value(invocation, NULL);
    }
    else if (g_strcmp0(method_name, "StopNotify") ==0)
    {
        g_print("🛑 Starting Notifications\n");
        hid_report->notify = false;
        g_dbus_method_invocation_return_value(invocation, NULL);
    }
    else
    {
        g_dbus_method_invocation_return_dbus_error(
            invocation, "org.freedesktop.DBus.Error.UnknownMethod", "Unknown method\n");
    }
}


/**
 * Reads the battery capacity from sysfs.
 * Returns a value from 0-100, or 255 on error.
 */
uint8_t read_hardware_battery_level(void) {
    // Replace 'BAT0' with your actual battery name from /sys/class/power_supply/
    const char *battery_path = "/sys/class/power_supply/BAT0/capacity";
    FILE *fp;
    char buffer[8];
    uint8_t level = 100;
    fp = fopen(battery_path, "r");
    if (fp == NULL) {
        perror("Failed to open battery sysfs");
        return level; 
    }

    if (fgets(buffer, sizeof(buffer), fp) != NULL) {
        int val = atoi(buffer);
        if (val < 0) val = 0;
        if (val > 100) val = 100;
        level = (uint8_t)val;
    }
    fclose(fp);
    return level;
}


static gboolean battery_tick_cb(gpointer user_data) {
    bluez_gatt_notify_info *config = (bluez_gatt_notify_info *)user_data;
    
    // 1. Read hardware battery % (0-100)
    uint8_t current_level = read_hardware_battery_level();
    BatteryReport_t *last = config->last_sent_report;
    // 2. Only update if the level has actually dropped
    if (current_level < last->battery ) {
        
        GVariantBuilder props;
        g_variant_builder_init(&props, G_VARIANT_TYPE("a{sv}"));
        
        // Characteristic: Battery Level (UUID 2A19)
        g_variant_builder_add(&props, "{sv}", "Value", 
                              g_variant_new_byte(current_level));

        // Emit PropertiesChanged on the Battery Characteristic path
        g_dbus_connection_emit_signal(config->connection,
            NULL, 
            config->path, 
            "org.freedesktop.DBus.Properties", "PropertiesChanged",
            g_variant_new("(sa{sv}as)", "org.bluez.GattCharacteristic1", &props, NULL), 
            NULL);

        last->battery = current_level;
    }

    return G_SOURCE_CONTINUE;
}


void register_on_function_data(bluez_gatt *config, bluez_gatt_dbus_info *info, void *method_call, gpointer user_data)
{

    GError *error = NULL;
    GDBusInterfaceInfo *data;
    if(info->xml == NULL) return;
    GDBusNodeInfo *xml = g_dbus_node_info_new_for_xml(info->xml, &error);

    // DBUS Properties
    data = g_dbus_node_info_lookup_interface(xml, ORG_DBUS_PROPERTIES);
    GDBusInterfaceVTable interface_vtable2 = {
        .method_call = on_properties,
        .get_property = NULL,
        .set_property = NULL};

    info->dbus_properties = g_dbus_connection_register_object(
        config->connection,
        info->path,
        data,
        &interface_vtable2,
        ((gpointer)config),
        NULL,
        &error);
    if (error != NULL)
    {
        g_printerr("🚨 Failed Registering %s [%s]: %s\n", ORG_DBUS_PROPERTIES, info->path, error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully Registered Dbus %s [%s]\n", ORG_DBUS_PROPERTIES, info->path);
    }

    if (info->bluez_interface == NULL)
        return;
    // BLUES
    data = g_dbus_node_info_lookup_interface(xml, info->bluez_interface);
    GDBusInterfaceVTable interface_vtable = {
        .method_call = method_call,
        .get_property = NULL,
        .set_property = NULL};

    info->bluez_object = g_dbus_connection_register_object(
        config->connection,
        info->path,
        data,
        &interface_vtable,
        user_data,
        NULL,
        &error);

    if (error != NULL)
    {
        g_printerr("🚨 Failed Registering %s [%s]: %s\n", info->bluez_interface, info->path, error->message);
        g_error_free(error);
    }
    else
    {
        g_print("✅ Successfully Registered Dbus %s [%s]\n", info->bluez_interface, info->path);
    }
    g_dbus_node_info_unref(xml);
}

void register_on_function(bluez_gatt *config, bluez_gatt_dbus_info *info, void *method_call)
{
    register_on_function_data(config, info, method_call, info);
}

void register_bluez(bluez_gatt *config)
{
    g_print("⚪ Register bluez\n");
    register_object_manager(config);

    size_t i = 0;
    bluez_gatt_service *service = config->application->services[0];
    register_on_function_data(config, service->info, NULL, NULL);

    // char0 HID - Information   Input
    // char1 HID - Report Map    Input
    // char2 HID - Control Point Input
    register_on_function(config, service->characteristics[0]->info, on_read_value);
    register_on_function(config, service->characteristics[1]->info, on_read_value);
    register_on_function(config, service->characteristics[2]->info, on_write_value);

    // char3 HID - Report 0x01	 Input	Gamepad (Buttons/Axes)	          Read, Notify
    // char4 HID - Report 0x02	 Input	Haptic/PID Feedback (Status)	  Read, Notify
    // char5 HID - Report 0x02	 Output	Rumble/Actuators	              Read, Write, Write Without Response
    // char6 HID - Report 0x03	 Input	Battery/Power Status (HID-style)  Read, Notify
    // char7 HID - Report 0x04	 Input	Keyboard (Keys/Modifiers)	      Read, Notify
    // char8 HID - Report 0x05	 Input	Mouse (Buttons/Movement)	      Read, Notify
    // char9 HID - Report 0x06	 Input	Consumer Control (Media keys)	  Read, Notify
  
    for (i = 3; i < service->characteristics_size; i++)
    {
        bluez_gatt_characteristic * characteristic = service->characteristics[i];
        if (i == 5)
        {
            register_on_function_data(config, characteristic->info, on_rumble, characteristic->hid_report);
        }
        else
        {
            register_on_function_data(config, characteristic->info, on_notification, characteristic->hid_report);
        }

        register_on_function(config, characteristic->descriptors[0]->info, on_read_value);
    }

    /**
     * Battery Service
     */
    service = config->application->services[1];
    register_on_function_data(config, service->info, NULL, NULL);

    // char0  - Battery Level Input Read, Notify
    register_on_function_data(config, service->characteristics[0]->info, on_notification, service->characteristics[0]->hid_report);
    register_on_function(config, service->characteristics[0]->descriptors[0]->info, on_read_value);

    /**
     * Service information
     */
    service = config->application->services[2];
    register_on_function_data(config, service->info, NULL, NULL);

    // char0 DIS - Manufacturer Name - Input - Read
    // char1 DIS - Model Number      - Input - Read
    // char2 DIS - Serial Number     - Input - Read
    // char3 DIS - Hardware Revision - Input - Read
    // char4 DIS - Firmware Revision - Input - Read
    // char5 DIS - Software Revision - Input - Read
    for (i = 0; i < service->characteristics_size; i++)
    {
        register_on_function(config, service->characteristics[i]->info, on_read_value);
    }
}

inline void unregister_helper(GDBusConnection *connection, bluez_gatt_dbus_info *info)
{
    if (info->dbus_properties > 0)
        g_dbus_connection_unregister_object(connection, info->dbus_properties);
    if (info->bluez_object > 0)
        g_dbus_connection_unregister_object(connection, info->bluez_object);
}

void unregister(bluez_gatt *config)
{

    unregister_helper(config->connection, config->application->info);
    bluez_gatt_service *service;
    bluez_gatt_characteristic *characteristic;
    bluez_gatt_descriptor *descriptor;
    for (int i = 0; i < config->application->services_size; i++)
    {
        service = config->application->services[i];
        unregister_helper(config->connection, service->info);
        for (int j = 0; j < service->characteristics_size; j++)
        {
            characteristic = service->characteristics[j];
            unregister_helper(config->connection, characteristic->info);
            for (int k = 0; k < characteristic->descriptors_size; k++)
            {
                descriptor = characteristic->descriptors[k];
                unregister_helper(config->connection, descriptor->info);
            }
        }
    }
}
