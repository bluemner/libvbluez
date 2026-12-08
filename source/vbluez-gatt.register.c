#include "vbluez-gatt.register.h"

const sd_bus_vtable vbluez_gatt_service_vtable[] = {
    SD_BUS_VTABLE_START(0),
    // Core properties mandated by the org.vbluez.GattService1 interface
    SD_BUS_PROPERTY("UUID", "s", vbluez_property_get_uuid, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Primary", "b", vbluez_property_get_parent, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_VTABLE_END};


const sd_bus_vtable vbluez_gatt_read_characteristic_vtable[] = {
    SD_BUS_VTABLE_START(0),

    // Properties matching the "org.vbluez.GattCharacteristic1" API layout maps
    SD_BUS_PROPERTY("UUID", "s", vbluez_property_get_uuid, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Service", "o", vbluez_property_get_parent, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Flags", "as", vbluez_property_get_flags, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    // Method Definitions
    SD_BUS_METHOD("ReadValue", "a{sv}", "ay", vbluez_handle_read_value, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END};


const sd_bus_vtable vbluez_gatt_write_characteristic_vtable[] = {
    SD_BUS_VTABLE_START(0),

    // Properties matching the "org.vbluez.GattCharacteristic1" API layout maps
    SD_BUS_PROPERTY("UUID", "s", vbluez_property_get_uuid, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Service", "o", vbluez_property_get_parent, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Flags", "as", vbluez_property_get_flags, 0, SD_BUS_VTABLE_PROPERTY_CONST),

    // Method Definitions
    SD_BUS_METHOD("WriteValue", "aya{sv}", "", vbluez_handle_write_value, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END};


const sd_bus_vtable vbluez_gatt_notification_characteristic_vtable[] = {
    SD_BUS_VTABLE_START(0),

    SD_BUS_PROPERTY("UUID", "s", vbluez_property_get_uuid, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Value", "ay", vbluez_property_get_value, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    SD_BUS_PROPERTY("Service", "o", vbluez_property_get_parent, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Flags", "as", vbluez_property_get_flags, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    // Method Definitions
    SD_BUS_METHOD("ReadValue", "a{sv}", "ay", vbluez_handle_read_value, SD_BUS_VTABLE_UNPRIVILEGED),
    //  Legacy/Standard Notification Pathway

    SD_BUS_METHOD("StartNotify", "", "", vbluez_handle_start_notify, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("StopNotify", "", "", vbluez_handle_stop_notify, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_PROPERTY("Notifying", "b", vbluez_property_get_notifying, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),
    // High-Speed/Low-Latency Socket Pathway
    SD_BUS_METHOD("AcquireNotify", "a{sv}", "hq", vbluez_handle_acquire_notify, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_PROPERTY("NotifyAcquired", "b", vbluez_property_get_notify_acquired, 0, SD_BUS_VTABLE_PROPERTY_EMITS_CHANGE),

    SD_BUS_VTABLE_END};

const sd_bus_vtable vbluez_gatt_descriptor_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("UUID", "s", vbluez_property_get_uuid, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Flags", "as", vbluez_property_get_flags, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Characteristic", "o", vbluez_property_get_parent, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_METHOD("ReadValue", "a{sv}", "ay", vbluez_handle_read_value, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END};


const sd_bus_vtable vbluez_battery_characteristic_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_PROPERTY("UUID", "s", vbluez_property_get_uuid, 0, SD_BUS_VTABLE_PROPERTY_CONST),
    SD_BUS_PROPERTY("Value", "y", vbluez_property_get_battery, 0, 0), // Clean single-byte property
    SD_BUS_VTABLE_END};


const sd_bus_vtable vbluez_gatt_application_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_VTABLE_END
};

static int on_register_app_finished(sd_bus_message *reply, void *userdata, sd_bus_error *ret_error)
{
    if (sd_bus_message_is_method_error(reply, nullptr))
    {
        const sd_bus_error *error = sd_bus_message_get_error(reply);
        log_error("🚨 GATT Application registration failed: %s\n", error->message);
        return 0;
    }

    log_info("✅ BlueZ successfully acknowledged our GATT Application layout!\n");
    //vbluez_register_advertisement(userdata);
    vbluez_register_advertisement_async(userdata);
    return 0;
}

int vbluez_register_gatt_application_async(vbluez_gatt *config, vbluez_dbus_advertisement *advertisement)
{
    int r;
    log_info("🌀 Registering Gatt Application [%s][%s]\n",
           config->adapter_path,
           config->application->info->path);

    r = sd_bus_call_method_async(
        config->internal.bus,            // The active sd_bus connection context
        nullptr, //&advertisement->internal.slot,             // Optional slot out tracking reference
        ORG_BLUEZ,                       // Destination service ("org.bluez")
        config->adapter_path,            // Object Path (e.g., "/org/bluez/hci0")
        ORG_BLUEZ_GATT_MANAGER_1,        // Interface name
        "RegisterApplication",           // Method name
        on_register_app_finished,        // Your callback function triggered when BlueZ replies
        advertisement,                   // User data payload passed down to the callback
        "oa{sv}",                        // Arguments signature: 'o' (object path), 'a{sv}' (options dict)
        config->application->info->path, // Path argument 'o'
        0                                // 0 elements to supply an empty dictionary 'a{sv}'
    );

    if (r < 0)
    {
        log_error("🚨 Failed to issue asynchronous RegisterApplication: %s\n", strerror(-r));
        return 0;
    }
    return 1;
}

int vbluez_register_gatt_application2(vbluez_gatt *config)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    sd_bus_message *m = nullptr;
    int r;
    log_info("🌀 Registering GATT Application Natively\n\tAdapter[%s]\n\tApp Path[%s]\n",
           config->adapter_path,
           config->application->info->path);

    r = sd_bus_message_new_method_call(
        config->internal.bus,
        &m,
        ORG_BLUEZ,                  // Destination service ("org.vbluez")
        config->adapter_path,       // Object Path (e.g., "/org/bluez/hci0")
        ORG_BLUEZ_GATT_MANAGER_1,   // Interface name
        "RegisterApplication"       // Method name
    );
    if (r < 0) return r;
    r = sd_bus_message_append(m, "o", config->application->info->path);
    if (r < 0) goto cleanup;
    r = sd_bus_message_open_container(m, 'a', "{sv}");
    if (r < 0) goto cleanup;
    r = sd_bus_message_close_container(m);
    if (r < 0) goto cleanup;
    r = sd_bus_call(config->internal.bus, m, 0, &error, nullptr);
    if (r < 0)
    {
        log_error("🚨 GATT Application registration failed: %s\n", 
                error.message ? error.message : strerror(-r));
        sd_bus_error_free(&error);
        goto cleanup;
    }

    log_info("✅ BlueZ successfully acknowledged our GATT Application layout!\n");

cleanup:
    sd_bus_message_unref(m);
    return r;
}


int vbluez_register_gatt_application(vbluez_gatt *config)
{
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r;
    
    log_info("🌀 Registering GATT Application Natively\n\tAdapter[%s]\n\tApp Path[%s]\n",
           config->adapter_path,
           config->application->info->path);

    // Use sd_bus_call_method to handle the dictionary serialization natively
    r = sd_bus_call_method(
        config->internal.bus,             // Active system bus connection
        ORG_BLUEZ,                        // Hardcoded or verified service string
        config->adapter_path,             // Adapter Object Path (e.g., "/org/bluez/hci0")
        ORG_BLUEZ_GATT_MANAGER_1,         // GATT Manager Interface
        "RegisterApplication",            // Method name
        &error,                           // Error log tracker
        nullptr,                          // We don't need the return message layout
        "oa{sv}",                         // Expected Signature: Object Path + Dict
        config->application->info->path,  // 'o' value
        0                                 // 'a{sv}' value (0 elements / empty dict)
    );

    if (r < 0)
    {
        log_error("🚨 GATT Application registration failed: %s\n", 
                error.message ? error.message : strerror(-r));
        sd_bus_error_free(&error);
        return r;
    }

    log_info("✅ BlueZ successfully acknowledged our GATT Application layout!\n");
    return 0;
}

int vbluez_unregister_gatt_application(vbluez_gatt *config)
{
    if(config->application == nullptr) return 0;
    sd_bus_error error = SD_BUS_ERROR_NULL;
    int r;
    r = sd_bus_call_method(
        config->internal.bus,           // Active connection
        ORG_BLUEZ,                      // Destination service
        config->adapter_path,           // Object Path
        ORG_BLUEZ_GATT_MANAGER_1,       // Interface
        "UnregisterApplication",        // Method
        &error,                         // Captures error details if execution fails
        nullptr,                        // Return message layout (nullptr means we ignore return payload)
        "o",                            // Input signature: 'o' (object path)
        config->application->info->path // Path argument 'o'
    );

    if (r < 0)
    {
        log_error("🚨 Failed to Unregister GATT Application: %s\n",
                error.message ? error.message : strerror(-r));
        sd_bus_error_free(&error);
    }
    else
    {
        log_info("✅ Successfully Unregistered GATT Application: %s\n",
               config->application->info->path);
    }
    return r;
}
void vbluez_register_services(vbluez_gatt *config)
{
    log_info("⚪ Registering BlueZ GATT Tree natively via sd-bus properties...\n");
    sd_bus_add_object_manager(config->internal.bus, &config->internal.slot, config->application->info->path);
    sd_bus_add_object_vtable(config->internal.bus,
                            &config->application->info->internal.slot,
                            config->application->info->path,
                            config->application->info->bluez_interface, 
                            vbluez_gatt_application_vtable, 
                            config->application->info);
    config->application->info->internal.bus = config->internal.bus;

    for (size_t i = 0; i < config->application->services_size; i++)
    {

        vbluez_gatt_service *service = config->application->services[i];
        sd_bus_add_object_vtable(config->internal.bus,
                                 &service->info->internal.slot,
                                 service->info->path,
                                 service->info->bluez_interface,
                                 service->info->vtable, service->info);
        service->info->internal.bus = config->internal.bus;
        for (size_t j = 0; j < service->characteristics_size; j++)
        {
            vbluez_gatt_characteristic *ch = service->characteristics[j];
            sd_bus_add_object_vtable(config->internal.bus,
                                     &ch->info->internal.slot,
                                     ch->info->path,
                                     ch->info->bluez_interface,
                                     ch->info->vtable, ch->info);
            ch->info->internal.bus = config->internal.bus;
            for (size_t k = 0; k < ch->descriptors_size; k++)
            {
                vbluez_gatt_descriptor *des = ch->descriptors[k];
                sd_bus_add_object_vtable(config->internal.bus, &des->info->internal.slot, des->info->path,
                                         des->info->bluez_interface,
                                         des->info->vtable, des->info);
                des->info->internal.bus = config->internal.bus;
            }
        }
    }
}

void vbluez_unregister_services(vbluez_gatt *config)
{
    if(config->application == nullptr) return;
    log_info("🔴 Unregistering BlueZ GATT Tree...\n");
    for (size_t i = 0; i < config->application->services_size; i++)
    {
        vbluez_gatt_service *service = config->application->services[i];
        for (size_t j = 0; j < service->characteristics_size; j++)
        {
            vbluez_gatt_characteristic *ch = service->characteristics[j];
            for (size_t k = 0; k < ch->descriptors_size; k++)
            {
                vbluez_gatt_descriptor *des = ch->descriptors[k];
                if(des->info->internal.slot != nullptr){
                des->info->internal.slot = sd_bus_slot_unref(des->info->internal.slot);
                }
            }
            if(ch->info->internal.slot != nullptr){
            ch->info->internal.slot = sd_bus_slot_unref(ch->info->internal.slot);
            }
        }
        if(service->info->internal.slot != nullptr){
        service->info->internal.slot = sd_bus_slot_unref(service->info->internal.slot);
        }
    }
    config->internal.slot = sd_bus_slot_unref(config->internal.slot);
}


void vbluez_register(vbluez_gatt *config){}
void vbluez_unregister(vbluez_gatt *config){}