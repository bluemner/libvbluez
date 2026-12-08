#include "vbluez-core.h"
#include "vbluez-gatt.events.h"

#include "macros.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <string.h>
#include <unistd.h>

#include <sys/types.h>
#include <sys/socket.h>

#include "vbluez-core.h"

#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>

/**
 * Need to emit a property change
 */
int vbluez_emit_property_change(vbluez_gatt_dbus_info *info, const char *property_name)
{

    if (!info || !info->internal.bus || !info->path || !info->bluez_interface || !property_name)
    {
        return 1;
    }

    return sd_bus_emit_properties_changed(
        info->internal.bus,
        info->path,
        info->bluez_interface,
        property_name,
        nullptr // null sentinel terminates the list of changed properties
    );
}

void vbluez_emit(vbluez_gatt_dbus_info *info)
{

    int r = vbluez_emit_property_change(info, "Value");
    if (r < 0)
    {
        log_error("🚨 Emit %s Failed: %s\n", info->path, strerror(-r));
    }
    else
    {
        log_info("✅ Successfully emitted signal: %s [%ld bytes]\n", info->path, info->data_size);
    }
}

static inline int vbluez_internal_update_last_sent_data(vbluez_gatt_dbus_info *info)
{
    if (!info->internal.last_sent_data)
    {
        info->internal.last_sent_data = malloc(info->data_size);
    }
    if (!info->internal.last_sent_data)
    {
        return -ENOMEM;
    }

    memcpy(info->internal.last_sent_data, info->data, info->data_size);
    int64_t now = get_monotonic_time_us();
    info->internal.last_send_time = now;
    return 0;
}

void vbluez_emit_on_change(vbluez_gatt_dbus_info *info)
{
    if (memcmp(info->data, info->internal.last_sent_data, info->data_size) != 0)
    {
        vbluez_emit(info);
        vbluez_internal_update_last_sent_data(info);
    }
}

void vbluez_emit_on_change_delta(vbluez_gatt_dbus_info *info)
{
    bool changed = memcmp(info->data, info->internal.last_sent_data, info->data_size) != 0;
    int64_t now = get_monotonic_time_us();
    int64_t delta = now - info->internal.last_send_time;

    if (changed && delta >= 1)
    {
        vbluez_emit(info);
        vbluez_internal_update_last_sent_data(info);
    }
}

void cleanup_notify_socket(vbluez_gatt_dbus_info *info)
{
    if (info == nullptr)
        return;

    log_info("ℹ️ Cleaning up notification socket (FD: %d)...\n", info->internal.notify_fd);

    if (info->internal.notify_fd >= 0)
    {
        if (close(info->internal.notify_fd) < 0)
        {
            log_error("⚠️ Error while closing notify_fd: %s\n", strerror(errno));
        }
        info->internal.notify_fd = -1;
    }

    info->internal.notify_acquired = false;
    /*
    if (info->internal.notify_event_slot)
    {
        sd_bus_slot_unref(info->internal.notify_event_slot);
        info->internal.notify_event_slot = NULL;
    }
    */
    log_info("✅ Notification socket successfully detached and cleaned up.\n");
}

void send_fd_notification(vbluez_gatt_dbus_info *info)
{
    if (!info->internal.notify_acquired || info->internal.notify_fd < 0)
    {
        return;
    }
    if (info->data_size > V_BLUEZ_MTU_MAX_DATA_SIZE)
    {
        log_error("Date size e %ld should be <20", info->data_size);
        return;
    }
    ssize_t written = write(info->internal.notify_fd, info->data, info->data_size);
    if (written < 0)
    {
        if (errno == EPIPE || errno == EBADF)
        {
            cleanup_notify_socket(info);
        }
    }
}

int trigger_ble_gamepad_update(vbluez_gatt_dbus_info *info)
{
    if (!info || !info->data || info->data_size == 0)
        return -EINVAL;

    if (info->internal.last_sent_data)
    {
        if (memcmp(info->data, info->internal.last_sent_data, info->data_size) == 0)
        {
            return 0;
        }
    }
    else
    {
        info->internal.last_sent_data = malloc(info->data_size);
        if (!info->internal.last_sent_data)
            return -ENOMEM;
    }

    /* 2. STRATEGY A: High-Performance Socket (AcquireNotify Mode) */
    if (info->internal.notify_acquired && info->internal.notify_fd >= 0)
    {
        if (info->data_size > 20)
        {
            fprintf(stderr, "Data size %zu exceeds BLE notification limit\n", info->data_size);
            return -EMSGSIZE;
        }

        ssize_t written = write(info->internal.notify_fd, info->data, info->data_size);
        if (written >= 0)
        {
            memcpy(info->internal.last_sent_data, info->data, info->data_size);
            return 0;
        }

        if (errno == EPIPE || errno == EBADF)
        {
            cleanup_notify_socket(info);
        }
    }

    /* 3. STRATEGY B: Legacy Mode (Uses internal info->bus pointer) */
    if (!info->internal.bus || !info->path || !info->bluez_interface)
    {
        return -EINVAL;
    }

    int r = sd_bus_emit_properties_changed(
        info->internal.bus, // Automatically pulled from the struct state
        info->path,
        info->bluez_interface,
        "Value",
        nullptr);

    if (r >= 0)
    {
        memcpy(info->internal.last_sent_data, info->data, info->data_size);
    }

    return r;
}

int vbluez_property_get_bytes(sd_bus *bus, const char *path, const char *interface,
                              const char *property, sd_bus_message *reply,
                              void *userdata, sd_bus_error *ret_error)
{
    vbluez_gatt_dbus_info *info = (vbluez_gatt_dbus_info *)userdata;
    if (!info || !info->internal.notify || !info->data)
    {
        return sd_bus_reply_method_return(reply, "ay", 0, nullptr);
    }
    // Automatically wraps and sends your raw byte array as 'ay'
    return sd_bus_message_append_array(reply, 'y', info->data, info->data_size);
}

int vbluez_property_get_value(sd_bus *bus, const char *path, const char *interface,
                              const char *property, sd_bus_message *reply,
                              void *userdata, sd_bus_error *ret_error)
{
    vbluez_gatt_dbus_info *info = userdata;
    if (!info || info->data == nullptr || info->data_size == 0)
    {
        return sd_bus_message_append_array(reply, 'y', nullptr, 0);
    }
    return sd_bus_message_append_array(reply, 'y', info->data, info->data_size);
}

/**
 * Reads the battery capacity from sysfs.
 * Returns a value from 0-100, or 255 on error.
 */
uint8_t read_hardware_battery_level(void)
{
    // Replace 'BAT0' with your actual battery name from /sys/class/power_supply/
    const char *battery_path = "/sys/class/power_supply/BAT0/capacity";
    FILE *fp;
    char buffer[8];
    uint8_t level = 100;
    fp = fopen(battery_path, "r");
    if (fp == nullptr)
    {
        perror("Failed to open battery sysfs");
        return level;
    }
    if (fgets(buffer, sizeof(buffer), fp) != nullptr)
    {
        int val = atoi(buffer);
        if (val < 0)
            val = 0;
        if (val > 100)
            val = 100;
        level = (uint8_t)val;
    }
    fclose(fp);
    return level;
}

// Battery level reader
int vbluez_property_get_battery(sd_bus *bus, const char *path, const char *interface,
                                const char *property, sd_bus_message *reply,
                                void *userdata, sd_bus_error *ret_error)
{
    uint8_t level = read_hardware_battery_level();
    return sd_bus_message_append(reply, "y", level);
}

// Rumble output receiver (Handles Write Without Response automatically)
int property_set_rumble(sd_bus *bus, const char *path, const char *interface,
                        const char *property, sd_bus_message *value,
                        void *userdata, sd_bus_error *ret_error)
{
    const void *data;
    size_t n_elements;
    // sd-bus automatically hands you the already-extracted raw value type
    int r = sd_bus_message_read_array(value, 'y', &data, &n_elements);
    if (r >= 0 && n_elements > 0)
    {
        const uint8_t *bytes = data;
        printf("🏎️ Rumble Data Received: 0x%02x (%zu bytes)\n", bytes[0], n_elements);
    }
    return 1;
}

/**
 * Clean getter callback for the standard BlueZ "UUID" property.
 * Appends a string value into the systemd message serializer stream.
 */
int vbluez_property_get_uuid(sd_bus *bus, const char *path, const char *interface,
                             const char *property, sd_bus_message *reply,
                             void *userdata, sd_bus_error *ret_error)
{
    vbluez_gatt_dbus_info *info = userdata;
    if (!info || !info->uuid)
    {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_FAILED, "Missing UUID");
    }
    return sd_bus_message_append(reply, "s", info->uuid);
}

void split_bluez_path(const char *path, char **parent)
{
    const char *last_slash = strrchr(path, '/');
    if (last_slash == nullptr)
    {
        *parent = strdup("");
        return;
    }
    size_t parent_len = (last_slash == path) ? 1 : (size_t)(last_slash - path);

    *parent = (char *)malloc(parent_len + 1);
    if (*parent != nullptr)
    {
        strncpy(*parent, path, parent_len);
        (*parent)[parent_len] = '\0';
    }
}

// int vbluez_property_get_parent(
//     sd_bus *bus,
//     const char *path,
//     const char *interface,
//     const char *property,
//     sd_bus_message *reply,
//     void *userdata,
//     sd_bus_error *error)
// {
//     vbluez_gatt_characteristic *config = userdata;

//     char *parent = nullptr;
//     split_bluez_path(config->info->path, &parent);
//     int r = sd_bus_message_append(reply, "o", parent);
//     free(parent);
//     return r;
// }

// int vbluez_property_get_parent(
//     sd_bus *bus,
//     const char *path,
//     const char *interface,
//     const char *property,
//     sd_bus_message *reply,
//     void *userdata,
//     sd_bus_error *error)
// {
//     // Fix: Properly cast userdata to our standard data node
//     vbluez_gatt_dbus_info *info = (vbluez_gatt_dbus_info *)userdata;
//     if (!info || !info->path) {
//         return sd_bus_error_setf(error, SD_BUS_ERROR_FAILED, "Missing node info path context");
//     }

//     // Fix: Check if BlueZ is inspecting a Service or a Characteristic/Descriptor
//     if (strcmp(interface, "org.bluez.GattService1") == 0) {
//         // "Primary" property expects a boolean ("b"). True (1) means primary.
//         return sd_bus_message_append(reply, "b", 1);
//     }

//     // For Characteristics and Descriptors, extract and return the parent Object Path ("o")
//     char *parent = nullptr;
//     split_bluez_path(info->path, &parent);

//     int r = sd_bus_message_append(reply, "o", parent);
//     free(parent);
//     return r;
// }

int vbluez_property_get_parent(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{
    vbluez_gatt_dbus_info *info = (vbluez_gatt_dbus_info *)userdata;
    if (!info || !info->path)
    {
        return sd_bus_error_setf(error, SD_BUS_ERROR_FAILED, "Missing context");
    }

    // Explicitly handle the "Primary" property for Services
    if (strcmp(property, "Primary") == 0)
    {
        int is_primary = 1; // Enforce explicit full int for D-Bus 'b' type stability
        return sd_bus_message_append(reply, "b", is_primary);
    }

    // Explicitly handle "Service" and "Characteristic" parent object path references
    if (strcmp(property, "Service") == 0 || strcmp(property, "Characteristic") == 0)
    {
        char *parent = nullptr;
        split_bluez_path(info->path, &parent);

        int r = sd_bus_message_append(reply, "o", parent);
        free(parent);
        return r;
    }

    return sd_bus_error_setf(error, SD_BUS_ERROR_FAILED, "Unknown property: %s", property);
}

// int vbluez_property_get_flags(
//     sd_bus *bus,
//     const char *path,
//     const char *interface,
//     const char *property,
//     sd_bus_message *reply,
//     void *userdata,
//     sd_bus_error *error)
// {
//     vbluez_gatt_characteristic *config = userdata;
//     return sd_bus_message_append_strv(reply, (char **)config->info->flags);
// }

int vbluez_property_get_flags(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{
    // Fix: Cast directly to the info node
    vbluez_gatt_dbus_info *info = (vbluez_gatt_dbus_info *)userdata;
    if (!info || !info->flags)
    {
        // Return an empty string array safely if no flags are assigned
        return sd_bus_message_append_strv(reply, nullptr);
    }

    return sd_bus_message_append_strv(reply, (char **)info->flags);
}

int vbluez_property_get_notifying(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{
    vbluez_gatt_dbus_info *info = userdata;

    if (!info || !info->internal.notify)
    {
        // Return false/0 safely if context tracking isn't fully initialized
        return sd_bus_message_append(reply, "b", 0);
    }

    return sd_bus_message_append(reply, "b", info->internal.notify);
}

int vbluez_property_get_notify_acquired(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{
    vbluez_gatt_dbus_info *info = userdata;

    if (!info || !info->internal.notify)
    {
        return sd_bus_message_append(reply, "b", 0);
    }

    return sd_bus_message_append(reply, "b", info->internal.notify_acquired);
}

int vbluez_handle_read_value(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    vbluez_gatt_dbus_info *info = userdata;
    sd_bus_message *reply = nullptr;
    int r;

    r = sd_bus_message_new_method_return(m, &reply);
    if (r < 0)
        return r;

    if (info == nullptr || info->data == nullptr || info->data_size == 0)
    {
        r = sd_bus_message_append_array(reply, 'y', nullptr, 0);
    }
    else
    {
        r = sd_bus_message_append_array(reply, 'y', info->data, info->data_size);
    }

    if (r < 0)
    {
        sd_bus_message_unref(reply);
        return r;
    }
    return sd_bus_send(nullptr, reply, nullptr);
}

int vbluez_handle_write_value(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    return sd_bus_reply_method_return(m, nullptr);
}

int vbluez_handle_acquire_notify(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    vbluez_gatt_dbus_info *info = userdata;

    if (!info)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Invalid context or HID report structure missing");
    }

    int fds[2];

    // 1. BlueZ Spec Constraint: Only one client context can acquire the socket lock at a time
    if (info->internal.notify_acquired)
    {
        return sd_bus_reply_method_errorf(m, "org.bluez.Error.NotPermitted", "Notification pathway already acquired");
    }

    // 2. Create the sequenced socket pair bypass channel
    if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, fds) < 0)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_FAILED, "Failed to initialize high-speed socket pair: %m");
    }

    // Assign tracking parameters
    info->internal.notify_fd = fds[0]; // The application writes to fds[0]
    info->internal.notify_acquired = true;

    // Use default BLE base MTU if unconfigured
    if (info->internal.mtu == 0)
    {
        info->internal.mtu = V_BLUEZ_MTU_SIZE(info->data_size);
    }

    // If traditional timer notification loops are currently active, stop them!
    // if (info->internal.timer_source && *info->internal.timer_source) {
    //     sd_event_source_set_enabled(*info->internal.timer_source, SD_EVENT_OFF);
    // }

    // 3. Package and return the file descriptor ('h') and the MTU ('q') to BlueZ
    // BlueZ will take control of fds[1]
    int r = sd_bus_reply_method_return(m, "hq", fds[1], info->internal.mtu);

    // Always close your copy of the remote endpoint file descriptor immediately
    // after appending it to the outbound D-Bus message payload
    close(fds[1]);

    return r;
}

int send_notification(sd_event_source *s, uint64_t usec, void *userdata)
{
    vbluez_gatt_dbus_info *info = userdata;

    if (!info->internal.notify)
        return 0;

    // uint64_t next;
    // sd_event_now(sd_event_source_get_event(s), &next, info->internal.timer_source);
    // sd_event_source_set_time(s, next + ((uint64_t)info->internal.report_rate * 1000));
    return 1;
}

int vbluez_handle_start_notify(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{

    vbluez_gatt_dbus_info *info = userdata;

    if (!info)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Invalid context or HID report structure missing");
    }

    info->internal.notify = info->data_size > 0;
    // if (info->internal.notify)
    // {
    //     if (info->internal.timer_source)
    //     {
    //         info->internal.timer_source = sd_event_source_unref(info->internal.timer_source);
    //     }
    //     uint64_t now;
    //     sd_event *loop = sd_bus_get_event(sd_bus_message_get_bus(m));
    //     sd_event_now(loop, CLOCK_MONOTONIC, &now);
    //     sd_event_add_time(loop, &info->internal.timer_source, CLOCK_MONOTONIC,
    //                       now + ((uint64_t)info->internal.report_rate * 1000), 0, send_notification, userdata);
    // }

    return sd_bus_reply_method_return(m, nullptr);
}

int vbluez_handle_stop_notify(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    vbluez_gatt_dbus_info *info = userdata;
    if (!info)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Invalid context or HID report structure missing");
    }
    if (info->internal.notify)
    {
        info->internal.notify = false;
    }
    return sd_bus_reply_method_return(m, nullptr);
}
