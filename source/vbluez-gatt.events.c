/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */

#include "vbluez-core.h"
#include "vbluez-gatt.events.h"

#include "macros.h"

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>


#include <sys/types.h>
#include <sys/socket.h>


static int vbluez_emit_property_change(vbluez_gatt_dbus_info_t *info, const char *property_name)
{

    if (!info || !info->internal.bus || !info->path || !info->bluez_interface || !property_name)
    {
        return -EINVAL;
    }
    return sd_bus_emit_properties_changed(
        info->internal.bus,
        info->path,
        info->bluez_interface,
        property_name,
        nullptr // null sentinel terminates the list of changed properties
    );
}

int vbluez_emit(vbluez_gatt_dbus_info_t *info)
{
    if(!info->internal.notify_legacy) return -EPERM;
    int r = vbluez_emit_property_change(info, "Value");
    if (r < 0)
    {
        log_error("🚨 Emit %s Failed: %s\n", info->path, strerror(-r));
        return r;
    }
    log_debug("✅ Successfully emitted signal: %s [%ld bytes]\n", info->path, info->data_size);
    return 0;
}


static inline bool vbluez_last_sent_data_changed(vbluez_gatt_dbus_info_t *info){
    return memcmp(info->data, info->internal.last_sent_data, info->data_size) != 0;
}

static int vbluez_internal_update_last_sent_data(vbluez_gatt_dbus_info_t *info)
{
    memcpy(info->internal.last_sent_data, info->data, info->data_size);
    int64_t now = get_monotonic_time_us();
    info->internal.last_send_time = now;
    return 0;
}

int vbluez_emit_on_change(vbluez_gatt_dbus_info_t *info)
{   
    int r =0;
    if (vbluez_last_sent_data_changed(info))
    {
        r +=vbluez_emit(info);
        r +=vbluez_internal_update_last_sent_data(info);
    }
    return r;
}

int vbluez_emit_on_change_delta(vbluez_gatt_dbus_info_t *info)
{
    bool changed = vbluez_last_sent_data_changed(info);
    int64_t now = get_monotonic_time_us();
    int64_t delta = now - info->internal.last_send_time;
    int r =0;
    if (changed && delta >= 1)
    {
        r+=vbluez_emit(info);
        r+=vbluez_internal_update_last_sent_data(info);
    }
    return r;
}

void vbluez_cleanup_notify_socket(vbluez_gatt_dbus_info_t *info)
{
    if (info == nullptr)
        return;

    log_debug("ℹ️  Cleaning up notification socket (FD: %d)\n", info->internal.notify_fd);
    close_p(&info->internal.notify_fd);
    info->internal.notify_acquired = false;
    log_debug("✅ Notification socket successfully detached and cleaned up.\n");
}

void vbluez_cleanup_write_socket(vbluez_gatt_dbus_info_t *info)
{
    if (info == nullptr)
        return;

    log_debug("ℹ️  Cleaning up write socket (FD: %d)\n", info->internal.write_fd);
    close_p(&info->internal.write_fd);
    info->internal.write_acquired = false;
    log_debug("✅ Write socket successfully detached and cleaned up.\n");
}

void vbluez_cleanup_sockets(vbluez_gatt_dbus_info_t *info)
{
    vbluez_cleanup_write_socket(info);
    vbluez_cleanup_notify_socket(info);   
}

int vbluez_notify_send(vbluez_gatt_dbus_info_t *info)
{
    if (!info || !info->data || info->data_size == 0)
    {
        return -EINVAL;
    }

    if(info->internal.notify_legacy){
        return vbluez_emit_on_change(info);
    }

    if (!info->internal.notify_acquired || info->internal.notify_fd < 0)
    {
        return -EAGAIN; // Not subscribed yet
    }

    if (info->data_size > V_BLUEZ_MTU_MAX_DATA_SIZE)
    {
        log_error("Data size %zu exceeds max (%d)\n", info->data_size, V_BLUEZ_MTU_MAX_DATA_SIZE);
        return -EMSGSIZE;
    }

    ssize_t written = write(info->internal.notify_fd, info->data, info->data_size);
    if (written < 0)
    {
        int err = -errno;
        if (errno == EPIPE || errno == EBADF || errno == ECONNRESET)
        {
            vbluez_cleanup_notify_socket(info);
        }
        return err;
    }

    return 0;
}

int vbluez_property_get_bytes(sd_bus *bus, const char *path, const char *interface,
                              const char *property, sd_bus_message *reply,
                              void *userdata, sd_bus_error *error)
{
    (void) bus;
    (void) error;
    log_debug("⚪ Get Bytes [%s][%s][%s]\n", path, interface, property);
    vbluez_gatt_dbus_info_t *info = (vbluez_gatt_dbus_info_t *)userdata;
    if (!info || !info->internal.notify_legacy || !info->data)
    {
        return sd_bus_message_append_array(reply, 'y', nullptr, 0);
    }
    // Automatically wraps and sends your raw byte array as 'ay'
    return sd_bus_message_append_array(reply, 'y', info->data, info->data_size);
}

int vbluez_property_get_value(sd_bus *bus, const char *path, const char *interface,
                              const char *property, sd_bus_message *reply,
                              void *userdata, sd_bus_error *error)
{
    (void) bus;
    (void) error;
    log_debug("⚪ Get Value [%s][%s][%s]\n", path, interface, property);
    vbluez_gatt_dbus_info_t *info = userdata;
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
static uint8_t read_hardware_battery_level(void)
{
    // Replace 'BAT0' with your actual battery name from /sys/class/power_supply/
    const char *battery_path = "/sys/class/power_supply/BAT0/capacity";
    
    char buffer[8];
    uint8_t level = 100;
    _cleanup_(fclose_p) FILE *fp = fopen(battery_path, "r");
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
    return level;
}

// Battery level reader
int vbluez_property_get_battery(sd_bus *bus, const char *path, const char *interface,
                                const char *property, sd_bus_message *reply,
                                void *userdata, sd_bus_error *error)
{
    (void) bus;
    (void) error;
    (void) userdata;
    log_debug("⚪ Get Battery [%s][%s][%s]\n", path, interface, property);
    uint8_t level = read_hardware_battery_level(); 
    return sd_bus_message_append(reply, "y", level);
}

/**
 * Clean getter callback for the standard BlueZ "UUID" property.
 * Appends a string value into the systemd message serializer stream.
 */
int vbluez_property_get_uuid(sd_bus *bus, const char *path, const char *interface,
                             const char *property, sd_bus_message *reply,
                             void *userdata, sd_bus_error *error)
{

    (void) bus;
    log_debug("⚪ Get UUID [%s][%s][%s]\n", path, interface, property);
    vbluez_gatt_dbus_info_t *info = userdata;
    if (!info || !info->uuid)
    {
        return sd_bus_error_setf(error, SD_BUS_ERROR_FAILED, "Missing UUID");
    }
    return sd_bus_message_append(reply, "s", info->uuid);
}

static inline void split_bluez_path(const char *path, char **parent)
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


int vbluez_property_get_parent(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{
    (void) bus;
    log_debug("⚪ Get Parent [%s][%s][%s]\n", path, interface, property);
    vbluez_gatt_dbus_info_t *info = (vbluez_gatt_dbus_info_t *)userdata;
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

int vbluez_property_get_flags(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{

    (void) bus;
    (void) error;
    log_debug("⚪ Get Flags [%s][%s][%s]\n", path, interface, property);
    vbluez_gatt_dbus_info_t *info = (vbluez_gatt_dbus_info_t *)userdata;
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
    (void) bus;
    (void) error;
    log_debug("⚪ Get Notifying [%s][%s][%s]\n", path, interface, property);
    vbluez_gatt_dbus_info_t *info = userdata;

    if (!info || !info->internal.notify_legacy)
    {
        // Return false/0 safely if context tracking isn't fully initialized
        return sd_bus_message_append(reply, "b", 0);
    }

    return sd_bus_message_append(reply, "b", info->internal.notify_legacy);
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
    (void) bus;
    (void) error;
    log_debug("⚪ Notify Acquired [%s][%s][%s]\n", path, interface, property);  
    vbluez_gatt_dbus_info_t *info = userdata;

    if (!info)
    {
        return sd_bus_message_append(reply, "b", 0);
    }

    return sd_bus_message_append(reply, "b", info->internal.notify_acquired);
}

int vbluez_property_get_write_acquired(
    sd_bus *bus,
    const char *path,
    const char *interface,
    const char *property,
    sd_bus_message *reply,
    void *userdata,
    sd_bus_error *error)
{
    (void) bus;
    (void) error;
    log_debug("⚪ Notify Acquired [%s][%s][%s]\n", path, interface, property);  
    vbluez_gatt_dbus_info_t *info = userdata;
    if (!info)
    {
        return sd_bus_message_append(reply, "b", 0);
    }

    return sd_bus_message_append(reply, "b", info->internal.write_acquired);
}

int vbluez_handle_read_value(sd_bus_message *m, void *userdata, sd_bus_error *error)
{
    (void) error;
    vbluez_gatt_dbus_info_t *info = userdata;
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

int vbluez_handle_write_value(sd_bus_message *m, void *userdata, sd_bus_error *error)
{
    (void) error;
    vbluez_gatt_dbus_info_t *info = userdata;
    if (!info)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Missing dbus info context");
    }

    const void *bytes = nullptr;
    size_t len = 0;
    int r = sd_bus_message_read_array(m, 'y', &bytes, &len);
    if (r < 0)
        return r;

    r = sd_bus_message_skip(m, "a{sv}");
    if (r < 0)
        return r;

    // r = vbluez_gatt_store_incoming_data(info, bytes, len);
    //  if (r < 0)
    //      return r;

    // if (info->on_write)
    // {
    //     r = info->on_write(info);
    //     if (r < 0)
    //         return r;
    // }

    return sd_bus_reply_method_return(m, nullptr);
}

int vbluez_handle_acquire_notify(sd_bus_message *m, void *userdata, sd_bus_error *error)
{
    (void) error;
    vbluez_gatt_dbus_info_t *info = userdata;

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

int vbluez_handle_acquire_write(sd_bus_message *m, void *userdata, sd_bus_error *error)
{
    (void) error;
    vbluez_gatt_dbus_info_t *info = userdata;
    if (!info)
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Invalid context");

    if (info->internal.write_acquired)
        return sd_bus_reply_method_errorf(m, "org.bluez.Error.NotPermitted", "Write pathway already acquired");

    int fds[2];
    if (socketpair(AF_UNIX, SOCK_SEQPACKET | SOCK_NONBLOCK | SOCK_CLOEXEC, 0, fds) < 0)
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_FAILED, "Failed to create socket pair: %m");

    info->internal.write_fd = fds[0];
    info->internal.write_acquired = true;

    if (info->internal.mtu == 0)
        info->internal.mtu = V_BLUEZ_MTU_SIZE(info->data_size > 0 ? info->data_size : V_BLUEZ_MTU_MAX_DATA_SIZE);

    int r = sd_bus_reply_method_return(m, "hq", fds[1], info->internal.mtu);
    close(fds[1]);

    return r;
}


int vbluez_handle_start_notify(sd_bus_message *m, void *userdata, sd_bus_error *error)
{
    (void) error;
    vbluez_gatt_dbus_info_t *info = userdata;

    if (!info)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Invalid context or HID report structure missing");
    }

    if (!info->internal.last_sent_data)
    {
        info->internal.last_sent_data = calloc(1,info->data_size);
    }
    if (!info->internal.last_sent_data)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Got out of memory for last sent data");
    }

    info->internal.notify_legacy = info->data_size > 0;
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

int vbluez_handle_stop_notify(sd_bus_message *m, void *userdata, sd_bus_error *error)
{
    (void) error;
    vbluez_gatt_dbus_info_t *info = userdata;
    if (!info)
    {
        return sd_bus_reply_method_errorf(m, SD_BUS_ERROR_INVALID_ARGS, "Invalid context or HID report structure missing");
    }
    if (info->internal.notify_legacy)
    {
        info->internal.notify_legacy = false;
    }
    return sd_bus_reply_method_return(m, nullptr);
}
