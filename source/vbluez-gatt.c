#include "vbluez-gatt.h"
#include <assert.h>
#include <stdlib.h>


int vbluez_gatt_dbus_info_new(vbluez_gatt_dbus_info **ret)
{
    vbluez_gatt_dbus_info *info;
    assert(ret);

    info = calloc(1, sizeof(vbluez_gatt_dbus_info));
    if (!info)
        return -ENOMEM;
    /* Initialize file descriptors to invalid state to prevent bad closes */
    info->internal.notify_fd = -1;
    *ret = info;
    return 0;

}

void vbluez_gatt_dbus_info_clone(vbluez_gatt_dbus_info *dest, vbluez_gatt_dbus_info*src){
    assert(dest);
    assert(src);
    dest->vtable          = src->vtable;
    dest->uuid            = src->uuid;
    dest->path            = src->path;
    dest->bluez_interface = src->bluez_interface;
    dest->flags           = src->flags;
    dest->data            = src->data;
    *(size_t *)&dest->data_size = src->data_size;

    dest->internal.notify_fd = -1;
}

int vbluez_gatt_dbus_info_dup(vbluez_gatt_dbus_info *src, vbluez_gatt_dbus_info **ret)
{
    _cleanup_vbluez_gatt_dbus_info_ vbluez_gatt_dbus_info *copy = nullptr;
    int r;
    assert(ret);

    if (!src)
    {
        *ret = nullptr;
        return 0;
    }
    r = vbluez_gatt_dbus_info_new(&copy);
    if (r < 0)
        return r;
    vbluez_gatt_dbus_info_clone(copy, src);
    *ret = TAKE_PTR(copy);
    return 0;
}


vbluez_gatt_dbus_info *vbluez_gatt_dbus_info_free(vbluez_gatt_dbus_info *info)
{
    if (!info)
        return nullptr;

    /* Unreference internal sd_bus library items */
    // sd_bus_unref(info->internal.bus);
    sd_bus_slot_unref(info->internal.slot);

    /* Close running file descriptors */
    if (info->internal.notify_fd >= 0) {
        close(info->internal.notify_fd);
    }
    free(info->internal.last_sent_data);
    free(info);
    return nullptr;
}


vbluez_gatt_descriptor *vbluez_gatt_descriptor_free(vbluez_gatt_descriptor *descriptor)
{
    log_debug("\t%s\n", descriptor->info->path);
    vbluez_gatt_dbus_info_free(descriptor->info);
    free(descriptor);
    return nullptr;
}

vbluez_gatt_characteristic *vbluez_gatt_characteristic_free(vbluez_gatt_characteristic *characteristic)
{

    for (size_t k = 0; k < characteristic->descriptors_size; k++)
    {

        vbluez_gatt_descriptor *descriptor = characteristic->descriptors[k];
        vbluez_gatt_descriptor_free(descriptor);
    }
    log_debug("\t%s\n", characteristic->info->path);
    vbluez_gatt_dbus_info_free(characteristic->info);
    free(characteristic->descriptors);
    free(characteristic);
    return nullptr;
}

vbluez_gatt_service *vbluez_gatt_service_free(vbluez_gatt_service *service)
{
    for (size_t j = 0; j < service->characteristics_size; j++)
    {
        vbluez_gatt_characteristic *characteristic = service->characteristics[j];
        vbluez_gatt_characteristic_free(characteristic);
    }
    log_debug("\t%s\n", service->info->path);
    vbluez_gatt_dbus_info_free(service->info);
    free(service->characteristics);
    free(service);
    return nullptr;
}
vbluez_gatt_application *vbluez_gatt_application_free(vbluez_gatt_application *application)
{
    for (size_t i = 0; i < application->services_size; i++)
    {
        vbluez_gatt_service *service = application->services[i];
        vbluez_gatt_service_free(service);
    }
    log_debug("\t%s\n", application->info->path);
    vbluez_gatt_dbus_info_free(application->info);
    free(application->services);
    free(application);
    return nullptr;
}

vbluez_gatt *vbluez_gatt_free(vbluez_gatt *config)
{
    log_debug("Delete Config\n");
    vbluez_gatt_application_free(config->application);
    if (config)
        free(config);
    return nullptr;
}