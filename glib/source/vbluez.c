#include "vbluez.h"

int bluez_init(vbluez_t *bluez)
{
    bluez->device = new_hid_device();
    bluez->last_device = new_hid_device();
    bluez->connection = g_bus_get_sync(G_BUS_TYPE_SYSTEM, NULL, NULL);

    if (!bluez->connection)
    {
        fprintf(stderr, "Could not connect to System Bus\n");
        return 1;
    }
    bluez->config.adapter_path = bluez->adapter_path;
    bluez->alias = bluez->alias;

    init_config(&bluez->config, bluez->application_path, bluez->device, bluez->last_device, &bluez->service_info, bluez->connection);
    
    bluez->advertisement.path = bluez->advertisement_path;
    bluez->advertisement.adapter = bluez->adapter_path;
    bluez->advertisement.connection = bluez->connection;
    
    return 0;
}

int bluez_start(vbluez_t *bluez)
{
    register_bluez(&bluez->config);
    init_advertisement(&bluez->advertisement);
    setup_advertisement(&bluez->advertisement);
    return register_gatt_application(&bluez->config, &bluez->advertisement);
}

void bluez_free(vbluez_t *bluez)
{
    delete_advertisement(&bluez->advertisement);
    unregister(&bluez->config);
    unregister_gatt_application(&bluez->config);
    delete_config(&bluez->config);
    g_object_unref(bluez->connection);
    delete_hid_device(bluez->device);
    delete_hid_device(bluez->last_device);
}


