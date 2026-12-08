/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 *
 * Creates dbus service that can interface with bluetooth stack
 */
#include "macros.h"
#include <systemd/sd-bus.h>
#include <signal.h>
#include <stdbool.h>
#include <errno.h>
#include "vbluez-commands.h"

static volatile bool keep_running = true;

static void on_signal(int sig)
{
    (void)sig;
    keep_running = false;
}

static int method_power_off(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void) userdata;
    const char *iface = nullptr;
    int r = sd_bus_message_read(m, "s", &iface);
    if (r < 0) return r;

    if (vbluez_parse_bluetooth_id(iface) < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "Invalid HCI interface: %s", iface);
    }

    r = vbluez_power_off(iface);
    if (r < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_FAILED, "PowerOff failed: %s", strerror(-r));
    }
    log_info("Interface Shutdown: %s\n", iface);
    return sd_bus_reply_method_return(m, "i", 0);
}

static int method_power_on(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void) userdata;
    const char *iface = nullptr;
    int r = sd_bus_message_read(m, "s", &iface);
    if (r < 0) return r;

    if (vbluez_parse_bluetooth_id(iface) < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "Invalid HCI interface: %s", iface);
    }

    r = vbluez_power_on(iface);
    if (r < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_FAILED, "PowerOn failed: %s", strerror(-r));
    }
    log_info("Interface Online: %s\n", iface);
    return sd_bus_reply_method_return(m, "i", 0);
}

static int method_set_mac_address(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void) userdata;
    const char *iface = nullptr;
    const char *mac_str = nullptr;
    int r = sd_bus_message_read(m, "ss", &iface, &mac_str);
    if (r < 0) return r;
    log_info("method_set_mac_address %s %s\n", iface, mac_str);
    const char *hci_name = iface;
    const char *prefix = "/org/bluez/";
    size_t prefix_len = strlen(prefix);

    if (strncmp(iface, prefix, prefix_len) == 0) {
        hci_name = iface + prefix_len;
    }
    const int device_id =  vbluez_parse_bluetooth_id(hci_name);
    if (device_id < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "Invalid HCI interface: %s", iface);
    }

    if (!vbluez_is_valid_macaddress(mac_str)) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "Invalid MAC format: %s", mac_str);
    }

    /* Security guard: only allow Locally Administered Unicast MACs */
    mac_t raw_mac;
    if (vbluez_generate_mac(mac_str, raw_mac) != 0 ||
        !vbluez_macaddress_valid_locally_administered_address(raw_mac)) {
        log_error("MAC must be a Locally Administered Unicast address\n");
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_ACCESS_DENIED,
                                 "MAC must be a Locally Administered Unicast address");
    }

    r = vbluez_change_macaddress(device_id, mac_str);
    if (r < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_FAILED, "SetMacAddress failed: %s", strerror(-r));
    }
    log_info("Changed macaddress on interface %s %s\n", iface, mac_str);

    return sd_bus_reply_method_return(m, "i", 0);
}

static int method_reset_mac_address(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void)userdata;
    const char *iface = nullptr;
    int r = sd_bus_message_read(m, "s", &iface);
    if (r < 0) return r;
    log_info("method_reset_mac_address %s \n", iface);

    const char *hci_name = iface;
    const char *prefix = "/org/bluez/";
    size_t prefix_len = strlen(prefix);

    if (strncmp(iface, prefix, prefix_len) == 0) {
        hci_name = iface + prefix_len;
    }
    const int device_id = vbluez_parse_bluetooth_id(hci_name);
    if (device_id < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "Invalid HCI interface: %s", iface);
    }

    r = vbluez_reset_macaddress(device_id);
    if (r < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_FAILED, "ResetMacAddress failed: %s", strerror(-r));
    }

    return sd_bus_reply_method_return(m, "i", 0);
}

static int method_generate_lla_mac_address(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void)userdata;

    mac_t raw_mac = {0};
    int r = vbluez_macaddress_locally_administered_address(raw_mac);
    if (r < 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_FAILED,
                                 "Failed to generate LAA MAC: %s", strerror(-r));
    }

    macaddress_t mac_str = {0};
    if (vbluez_generate_macaddress(raw_mac, mac_str) != 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_FAILED,
                                 "Failed to format generated MAC address");
    }

    return sd_bus_reply_method_return(m, "s", mac_str);
}



static const sd_bus_vtable adapter_manager_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("PowerOff",        "s",  "i", method_power_off,       SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("PowerOn",         "s",  "i", method_power_on,        SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("SetMacAddress",  "ss",  "i", method_set_mac_address, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("ResetMacAddress", "s",  "i", method_reset_mac_address, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_METHOD("GenerateLaaMacAddress", "",   "s", method_generate_lla_mac_address, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END
};

int main(void)
{
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    _cleanup_(sd_bus_unrefp) sd_bus *bus = nullptr;
    _cleanup_(sd_bus_slot_unrefp) sd_bus_slot *slot = nullptr;
    int r = sd_bus_open_system(&bus);
    if (r < 0) {
        log_error("Failed to connect to system bus: %s\n", strerror(-r));
        return 1;
    }
    vbluez_backup_all_original_macs();
    r = sd_bus_add_object_vtable(
        bus, &slot,
        "/com/vbluez/AdapterManager",
        "com.vbluez.AdapterManager1",
        adapter_manager_vtable,
        nullptr
    );
    if (r < 0) {
        log_error("Error with DBus\n");
        return 1;
    }

    r = sd_bus_request_name(bus, "com.vbluez.AdapterManager", 0);
    if (r < 0) {
        log_error("Error with Requesting Name: %s\n", strerror(-r));
        return 1;
    }
    log_info("String VBluez DBUS Interface.\n");
    while (keep_running) {
        r = sd_bus_process(bus, nullptr);
        if (r < 0) return 1;
        if (r > 0) continue;
        r = sd_bus_wait(bus, 500000);
        if (r < 0 && r != -EINTR) break;
    }
    vbluez_restore_all_original_macs();
    log_info("Shutdown of VBluez DBUS interface completed.\n");
    return 0;
}
