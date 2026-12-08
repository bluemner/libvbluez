
#include <systemd/sd-bus.h>
#include <stdbool.h>
#include <stdint.h>
#include <time.h>
#include <errno.h>
#include <string.h>
#include "macros.h"
#include "vbluez-commands.h"


typedef struct {
    bool target_state;
    bool matched;
} powered_wait_ctx_t;


/* Callback triggered when org.freedesktop.DBus.Properties.PropertiesChanged fires on the adapter */
static int on_adapter_properties_changed(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    powered_wait_ctx_t *ctx = (powered_wait_ctx_t *)userdata;
    const char *interface = nullptr;
    int r;

    r = sd_bus_message_read(m, "s", &interface);
    if (r < 0 || !interface) return 0;

    if (strcmp(interface, "org.bluez.Adapter1") != 0) {
        return 0;
    }

    r = sd_bus_message_enter_container(m, 'a', "{sv}");
    if (r < 0) return 0;

    while ((r = sd_bus_message_enter_container(m, 'e', "sv")) > 0) {
        const char *prop_name = nullptr;
        r = sd_bus_message_read(m, "s", &prop_name);
        if (r < 0) break;

        if (strcmp(prop_name, "Powered") == 0) {
            int powered = 0;
            r = sd_bus_message_read(m, "v", "b", &powered);
            if (r >= 0 && ((bool)powered == ctx->target_state)) {
                ctx->matched = true;
            }
        } else {
            sd_bus_message_skip(m, "v");
        }

        sd_bus_message_exit_container(m);
        if (ctx->matched) break;
    }

    sd_bus_message_exit_container(m);
    return 0;
}

/* Helper to read current org.bluez.Adapter1.Powered state */
static int vbluez_get_adapter_powered(sd_bus *bus, const char *adapter_path, bool *out_powered)
{
    _cleanup_(sd_bus_error_free) sd_bus_error error = SD_BUS_ERROR_NULL;
    int powered = 0;

    int r = sd_bus_get_property_trivial(
        bus,
        "org.bluez",
        adapter_path,
        "org.bluez.Adapter1",
        "Powered",
        &error,
        'b',
        &powered
    );

    if (r < 0) {
        return r;
    }

    *out_powered = (powered != 0);
    return 0;
}

/**
 * Waits up to `timeout_ms` for `adapter_path` (e.g., "/org/bluez/hci0")
 * to reach `desired_powered` (true or false) in BlueZ.
 * Returns 0 on success, -ETIMEDOUT if timeout expires, or negative errno.
 */
int vbluez_wait_adapter_powered(sd_bus *bus, const char *adapter_path, bool desired_powered, uint64_t timeout_ms)
{
    if (!bus || !adapter_path) return -EINVAL;

    powered_wait_ctx_t ctx = {
        .target_state = desired_powered,
        .matched = false,
    };

    _cleanup_(sd_bus_slot_unrefp) sd_bus_slot *match_slot = nullptr;
    int r = sd_bus_match_signal(
        bus,
        &match_slot,
        "org.bluez",
        adapter_path,
        "org.freedesktop.DBus.Properties",
        "PropertiesChanged",
        on_adapter_properties_changed,
        &ctx
    );
    if (r < 0) {
        return r;
    }

    /* Check current state AFTER installing match so we never miss a transition */
    bool current = false;
    if (vbluez_get_adapter_powered(bus, adapter_path, &current) == 0 && current == desired_powered) {
        return 0;
    }

    uint64_t deadline = get_monotonic_time_us() + (timeout_ms * 1000ULL);

    while (!ctx.matched) {
        uint64_t now = get_monotonic_time_us();
        if (now >= deadline) {
            r = -ETIMEDOUT;
            break;
        }

        r = sd_bus_process(bus, nullptr);
        if (r < 0) break;
        if (r > 0) continue;

        /* Re-check property in case adapter object was recreated after MAC change */
        if (vbluez_get_adapter_powered(bus, adapter_path, &current) == 0 && current == desired_powered) {
            r = 0;
            break;
        }

        uint64_t remaining_us = deadline - now;
        if (remaining_us > 100000ULL) {
            remaining_us = 100000ULL; /* Poll fallback every 100ms if object re-appeared */
        }

        r = sd_bus_wait(bus, remaining_us);
        if (r < 0 && r != -EINTR) break;
    }
    return ctx.matched ? 0 : r;
}

int vbluez_dbus_set_macaddress(sd_bus *bus, const char *interface, const macaddress_t macaddress)
{
    _cleanup_(sd_bus_error_free) sd_bus_error error = SD_BUS_ERROR_NULL;
    int status = 0;

    int r = sd_bus_call_method(
        bus,
        "com.vbluez.AdapterManager",
        "/com/vbluez/AdapterManager",
        "com.vbluez.AdapterManager1",
        "SetMacAddress",
        &error,
        nullptr,
        "ss",
        interface,
        macaddress
    );

    if (r < 0) {
        log_error("D-Bus SetMacAddress failed: %s\n",
                error.message ? error.message : strerror(-r));
        return r;
    }

    return status;
}


/* Callback signature: void (*on_status_changed)(bool is_online, void *userdata) */
static int on_name_owner_changed(sd_bus_message *m, void *userdata, sd_bus_error *ret_error)
{
    (void)ret_error;
    bool *is_online = (bool *)userdata;
    if (!is_online) return 0;

    const char *name = nullptr;
    const char *old_owner = nullptr;
    const char *new_owner = nullptr;

    if (sd_bus_message_read(m, "sss", &name, &old_owner, &new_owner) < 0) {
        return 0;
    }

    if (strcmp(name, "com.vbluez.AdapterManager") == 0) {
        /* When new_owner is non-empty, the service just claimed the bus name */
        *is_online = (new_owner && new_owner[0] != '\0');
    }

    return 0;
}

int vbluez_dbus_watch_service(sd_bus *bus, sd_bus_slot **slot, bool *vbluez_is_online)
{
    if (!bus || !slot || !vbluez_is_online) {
        return -EINVAL;
    }
    return sd_bus_match_signal(
        bus,
        slot,
        "org.freedesktop.DBus",
        "/org/freedesktop/DBus",
        "org.freedesktop.DBus",
        "NameOwnerChanged",
        on_name_owner_changed,
        vbluez_is_online
    );
}
