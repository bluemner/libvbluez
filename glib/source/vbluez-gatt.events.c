#include <stdio.h>
#include "vbluez-gatt.h"
#include "vbluez-gatt.events.h"


void emit_report_zero_copy(bluez_gatt_notify_info *hid_report)
{
    GError *error = NULL;
    // 1. Wrap your existing struct memory in a GVariant
    GVariant *value_array = g_variant_new_from_data(
        G_VARIANT_TYPE("ay"), // Type: Byte Array
        hid_report->report,
        hid_report->report_size, // Size of data
        TRUE,                    // Trusted (TRUE is standard for local data)
        NULL,                    // Callback to free memory
        NULL                     // Argument passed to the callback
    );

    // 2. Wrap in the PropertiesChanged dictionary (a{sv})
    GVariantBuilder dict;
    g_variant_builder_init(&dict, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_add(&dict, "{sv}", "Value", value_array);

    // 3. Wrap in the signal tuple (sa{sv}as)
    GVariantBuilder invalid;
    g_variant_builder_init(&invalid, G_VARIANT_TYPE("as"));
    //printf("Offset of z: %zu\n", offsetof(GamepadReport_t, z));
    g_dbus_connection_emit_signal(
        hid_report->connection,
        NULL,
        hid_report->path,
        ORG_DBUS_PROPERTIES, 
        "PropertiesChanged",
        g_variant_new("(sa{sv}as)",
                      ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                      &dict, &invalid),
        NULL);

    if (error)
    {
        g_printerr("🚨 Emit %s Failed: %s\n", hid_report->path, error->message);
        g_error_free(error);
    }
    else
    {
        g_debug("✅ Successfully emit: %s [%zu]\n", hid_report->path, hid_report->report_size);
    }
}

void emit(bluez_gatt_notify_info *hid_report)
{
    GError *error = NULL;
    GVariantBuilder props_builder;
    GVariantBuilder changed_builder;
    g_debug("🟠 Emit [%s]\n", hid_report->path);

    g_variant_builder_init(&props_builder, G_VARIANT_TYPE("a{sv}"));
    g_variant_builder_init(&changed_builder, G_VARIANT_TYPE("as"));

    GVariant *value_array = g_variant_new_fixed_array(G_VARIANT_TYPE_BYTE, hid_report->report, hid_report->report_size, sizeof(uint8_t));
    g_variant_builder_add(&props_builder, "{sv}", "Value", value_array);

    GVariant *data = g_variant_new("(sa{sv}as)",
                                   ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                                   &props_builder,
                                   &changed_builder);

    g_dbus_connection_emit_signal(hid_report->connection,
                                  NULL,             // Destination (NULL for broadcast)
                                  hid_report->path, // Your characteristic's object path
                                  ORG_DBUS_PROPERTIES,
                                  "PropertiesChanged",
                                  data,
                                  &error);
    if (error)
    {
        g_printerr("🚨 Emit %s Failed: %s\n", hid_report->path, error->message);
        g_error_free(error);
    }
    else
    {
        g_debug("✅ Successfully emit: %s\n", hid_report->path);
    }
}
void pprint(void* data,size_t size ){
    // Create the byte array (char array)
    uint8_t buffer[size];
    // Copy the struct's memory into the buffer
    memcpy(buffer, data, size);
    printf("[");
    for(int i=0; i<size; i++){
        printf("%d", buffer[i]);
    }
    printf("]\n");
}

void emit_on_change_delta(bluez_gatt_notify_info *hid_report){
    // Milliseconds limit time change because can cause issues;
    
    bool changed = memcmp(hid_report->report, hid_report->last_sent_report, hid_report->report_size) != 0;
    gint64 now = g_get_monotonic_time() / 1000;
    int delta = now - hid_report->last_send_time; 
    
    if (changed && now >=1) 
    {
        emit_report_zero_copy(hid_report);
        memcpy(hid_report->last_sent_report, hid_report->report, hid_report->report_size);
        hid_report->last_send_time = now;
    }
}

/**
 * Check last vs current for change and change
 * also add 1000 Time Delay
 */
void emit_on_change(bluez_gatt_notify_info *hid_report)
{
    // Milliseconds limit time change because can cause issues;
    
    bool changed = memcmp(hid_report->report, hid_report->last_sent_report, hid_report->report_size) != 0;
    //gint64 now = g_get_monotonic_time() / 1000;
    //int delta = now - hid_report->last_send_time; //&& (now - hid_report->last_send_time >= 10))
    
    if (changed) // && now >=1
    {
        // printf("Emit Report %d %s %d\n", changed, hid_report->path, delta);
        // printf("DEBUG: report addr: %p | last_sent addr: %p | diff [%d]\n", 
        //     (void*)hid_report->report, 
        //     (void*)hid_report->last_sent_report,
        //     changed
        // );
        // pprint(hid_report->report, hid_report->report_size);
        // pprint(hid_report->last_sent_report, hid_report->report_size);

        emit_report_zero_copy(hid_report);
        memcpy(hid_report->last_sent_report, hid_report->report, hid_report->report_size);
        //hid_report->last_send_time = now;
    }
}