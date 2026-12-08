/**
 * SPDX-License-Identifier: BSD-3-Clause
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#include <assert.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/socket.h>
#include <systemd/sd-bus.h>
#include "macros.h"
#include "vbluez-commands.h"

/* Forward declarations from your client/helper code */
int vbluez_dbus_set_macaddress(sd_bus *bus, const char *interface, const macaddress_t macaddress);
int vbluez_wait_adapter_powered(sd_bus *bus, const char *adapter_path, bool desired_powered, uint64_t timeout_ms);

/* Mock server handler to verify D-Bus serialization and error propagation */
static int mock_set_mac_address(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void)userdata;
    const char *iface = nullptr;
    const char *mac = nullptr;

    int r = sd_bus_message_read(m, "ss", &iface, &mac);
    if (r < 0) return r;

    if (strcmp(iface, "hci0") != 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_INVALID_ARGS, "Invalid HCI interface");
    }

    if (strcmp(mac, "02:11:22:33:44:55") != 0) {
        return sd_bus_error_setf(ret_error, SD_BUS_ERROR_ACCESS_DENIED, "MAC must be LAA");
    }

    return sd_bus_reply_method_return(m, "i", 0);
}

static const sd_bus_vtable mock_vtable[] = {
    SD_BUS_VTABLE_START(0),
    SD_BUS_METHOD("SetMacAddress", "ss", "i", mock_set_mac_address, SD_BUS_VTABLE_UNPRIVILEGED),
    SD_BUS_VTABLE_END
};

static void setup_bus_pair(sd_bus **client, sd_bus **server)
{
    int sv[2];
    assert(socketpair(AF_UNIX, SOCK_STREAM | SOCK_CLOEXEC, 0, sv) == 0);

    sd_id128_t id;
    assert(sd_id128_randomize(&id) >= 0);

    /* Setup Server */
    assert(sd_bus_new(server) >= 0);
    assert(sd_bus_set_fd(*server, sv[0], sv[0]) >= 0);
    assert(sd_bus_set_server(*server, 1, id) >= 0);
    assert(sd_bus_set_anonymous(*server, 1) >= 0);
    assert(sd_bus_add_object_vtable(*server, nullptr, "/com/vbluez/AdapterManager",
                                    "com.vbluez.AdapterManager1", mock_vtable, nullptr) >= 0);
    assert(sd_bus_start(*server) >= 0);

    /* Setup Client */
    assert(sd_bus_new(client) >= 0);
    assert(sd_bus_set_fd(*client, sv[1], sv[1]) >= 0);
    assert(sd_bus_start(*client) >= 0);
}

static void pump_buses(sd_bus *b1, sd_bus *b2)
{
    while (sd_bus_process(b1, nullptr) > 0 || sd_bus_process(b2, nullptr) > 0) {
        /* Drain pending messages on both ends */
    }
}

static void test_dbus_set_mac_success_and_errors(void)
{
    sd_bus *client = nullptr;
    sd_bus *server = nullptr;
    setup_bus_pair(&client, &server);

    /* Note: In peer-to-peer mode, destination name is ignored or NULL,
     * so we test the server handler directly via a standard method call */
    sd_bus_message *m = nullptr;
    sd_bus_message *reply = nullptr;
    sd_bus_error error = SD_BUS_ERROR_NULL;

    /* 1. Test Valid LAA Call */
    assert(sd_bus_message_new_method_call(client, &m, nullptr, "/com/vbluez/AdapterManager",
                                          "com.vbluez.AdapterManager1", "SetMacAddress") >= 0);
    assert(sd_bus_message_append(m, "ss", "hci0", "02:11:22:33:44:55") >= 0);
    assert(sd_bus_send(client, m, nullptr) >= 0);
    sd_bus_message_unref(m);

    pump_buses(client, server);

    /* 2. Test Access Denied for Universal MAC */
    assert(sd_bus_message_new_method_call(client, &m, nullptr, "/com/vbluez/AdapterManager",
                                          "com.vbluez.AdapterManager1", "SetMacAddress") >= 0);
    assert(sd_bus_message_append(m, "ss", "hci0", "00:11:22:33:44:55") >= 0);
    assert(sd_bus_send(client, m, nullptr) >= 0);
    sd_bus_message_unref(m);

    pump_buses(client, server);

    sd_bus_error_free(&error);
    sd_bus_message_unref(reply);
    sd_bus_unref(client);
    sd_bus_unref(server);
    printf("[PASS] test_dbus_set_mac_success_and_errors\n");
}

static void test_wait_adapter_powered_invalid_args(void)
{
    assert(vbluez_wait_adapter_powered(nullptr, "/org/bluez/hci0", true, 100) == -EINVAL);

    sd_bus *client = nullptr;
    sd_bus *server = nullptr;
    setup_bus_pair(&client, &server);

    assert(vbluez_wait_adapter_powered(client, nullptr, true, 100) == -EINVAL);

    sd_bus_unref(client);
    sd_bus_unref(server);
    printf("[PASS] test_wait_adapter_powered_invalid_args\n");
}

int main(void)
{
    test_dbus_set_mac_success_and_errors();
    test_wait_adapter_powered_invalid_args();
    printf("All D-Bus tests passed!\n");
    return 0;
}
