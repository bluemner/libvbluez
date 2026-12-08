#include "vbluez-core.h"

GVariant *search_dbus_object(GVariant *dbus_objects, const gchar *target_path, const gchar *target_interface, const gchar *target_property)
{
    GVariantIter iter;
    GVariant *interfaces;
    const gchar *path;
    GVariant *value = NULL;
    g_variant_iter_init(&iter, dbus_objects);
    while (g_variant_iter_next(&iter, "{&o@a{sa{sv}}}", &path, &interfaces))
    {
        g_variant_ref_sink(interfaces);
        if (g_strcmp0(path, target_path) != 0)
        {
            g_variant_unref(interfaces);
            continue;
        }
        g_debug("Path [%s][%s][%s]\n", path, target_path, target_interface);
        GVariant *properties = g_variant_lookup_value(interfaces, target_interface, G_VARIANT_TYPE_VARDICT);
        g_variant_unref(interfaces);
        g_variant_ref_sink(properties);

        if (properties == NULL)
        {
            g_print("missing\n");
            return NULL;
        }

        value = (target_property == NULL) ? properties : g_variant_lookup_value(properties, target_property, NULL);
        g_variant_unref(properties);
        break;
    }
    if (value ==  NULL){
        g_printerr("🚨 Search value is null [%s]\n", target_property);
    }
    return value;
}
