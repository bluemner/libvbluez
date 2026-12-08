# vbluez

A lightweight C library and D-Bus daemon built on `systemd/sd-bus` and Linux Bluetooth MGMT sockets for creating virtual Bluetooth Low Energy (BLE) GATT peripherals (such as virtual HID gamepads) and managing local Bluetooth adapters.

---

## Architecture Overview

`vbluez` splits responsibilities into two primary layers:

1. **GATT & Advertisement Peripheral Library (`libvbluez`)**: Exposes a hierarchical GATT profile (`Application` $\rightarrow$ `Service` $\rightarrow$ `Characteristic` $\rightarrow$ `Descriptor`) and BLE advertisements over the System D-Bus to `org.bluez`, supporting both standard property-change signals and low-latency `AcquireNotify` UNIX `SOCK_SEQPACKET` sockets.
2. **Adapter Management Daemon (`com.vbluez.AdapterManager`)**: A privileged system service that communicates directly with the Linux Kernel Bluetooth MGMT socket (`BTPROTO_HCI` / `HCI_CHANNEL_CONTROL`) to power cycle adapters and assign Locally Administered Unicast MAC addresses.

```mermaid
graph TD
    subgraph User_App["Application / Virtual Peripheral"]
        APP[vbluez_t Context]
        GATT[GATT Tree<br/>App / Service / Char / Desc]
        ADV[BLE Advertisement]
        SOCK[SEQPACKET Socket<br/>AcquireNotify]
    end

    subgraph System_Bus["System D-Bus"]
        BLUEZ[org.bluez<br/>GattManager1 & LEAdvertisingManager1]
        MGR[com.vbluez.AdapterManager<br/>AdapterManager1]
    end

    subgraph Linux_Kernel["Linux Kernel"]
        HCI[HCI Driver / hci0]
        MGMT[Bluetooth MGMT Channel]
    end

    APP --> GATT
    APP --> ADV
    GATT -- "RegisterApplication (sd-bus)" --> BLUEZ
    ADV -- "RegisterAdvertisement (sd-bus)" --> BLUEZ
    SOCK <-- "Low-Latency HID Reports" --> BLUEZ
    APP -- "SetMacAddress / PowerOn / PowerOff" --> MGR
    MGR -- "MGMT_OP_SET_PUBLIC_ADDRESS<br/>MGMT_OP_SET_POWERED" --> MGMT
    MGMT --> HCI
    BLUEZ --> HCI
```

---

## Initialization & Runtime Lifecycle

When `vbluez_init()` is called, the library binds the GATT object hierarchy to `sd-bus`, registers the BLE advertisement object, and asynchronously chains `RegisterApplication` followed by `RegisterAdvertisement`.

```mermaid
sequenceDiagram
    participant App as Application
    participant Lib as vbluez Library
    participant Bus as System D-Bus (org.bluez)

    App->>Lib: Build GATT Tree (App -> Service -> Char -> Desc)
    App->>Lib: vbluez_init(&vbluez)
    Lib->>Bus: sd_bus_add_object_manager() & vtables
    Lib->>Bus: RegisterAdvertisement object vtable
    Lib->>Bus: RegisterApplication (Async)
    Bus-->>Lib: on_register_app_finished()
    Lib->>Bus: RegisterAdvertisement (Async)
    Bus-->>Lib: on_register_adv_finished()

    loop Event Loop
        App->>Bus: sd_bus_process() / sd_bus_wait()
        opt Client Subscribes (AcquireNotify)
            Bus->>Lib: vbluez_handle_acquire_notify()
            Lib-->>Bus: Returns socketpair FD + MTU
        end
        App->>Lib: trigger_ble_gamepad_update()
        alt Socket Acquired
            Lib->>Bus: write(notify_fd, data, size)
        else Legacy D-Bus Signal
            Lib->>Bus: sd_bus_emit_properties_changed("Value")
        end
    end

    App->>Lib: vbluez_free(&vbluez)
    Lib->>Bus: UnregisterAdvertisement & UnregisterApplication
```

---

## Core Modules

| File(s) | Purpose |
| :--- | :--- |
| `vbluez.c` | Top-level lifecycle management (`vbluez_new`, `vbluez_init`, `vbluez_destroy`, `vbluez_free`). |
| `vbluez-gatt.c` | Memory allocation, cloning, and recursive cleanup for GATT hierarchy nodes. |
| `vbluez-gatt.register.c` | `sd-bus` vtables for GATT Services, Characteristics (Read, Write, Notify, Battery), Descriptors, and `ObjectManager` registration. |
| `vbluez-gatt.events.c` | Property getters/setters, `StartNotify`/`StopNotify`/`AcquireNotify` handlers, and data emission (`trigger_ble_gamepad_update`). |
| `vbluez-advertisement.c` | `org.bluez.LEAdvertisement1` vtable, property serialization, and sync/async registration. |
| `vbluez-commands.c` | Raw kernel MGMT socket commands (`MGMT_OP_SET_POWERED`, `MGMT_OP_SET_PUBLIC_ADDRESS`), HCI status checks, and LAA MAC address utilities. |
| `vbluez-dbus.c` | D-Bus client helpers for calling `com.vbluez.AdapterManager`, watching bus name ownership, and waiting for adapter `Powered` state transitions. |
| `adapter-manager.c` | Standalone system daemon exposing `PowerOff`, `PowerOn`, and `SetMacAddress` over D-Bus. |

---

## Quick Start: Creating a Virtual BLE Peripheral

### 1. Prerequisites
* Linux kernel with BlueZ (`bluetoothd` running with `--experimental` if using certain GATT/LE features).
* `libsystemd-dev` (`sd-bus`) and `libbluetooth-dev`.

### 2. Build the GATT Hierarchy & Run the Event Loop

```c
#include <signal.h>
#include <stdbool.h>
#include <stdlib.h>
#include <systemd/sd-bus.h>
#include "vbluez.h"

static volatile bool keep_running = true;
static void handle_signal(int sig) { (void)sig; keep_running = false; }

static const char *FLAGS_READ_NOTIFY[] = { "read", "notify", NULL };
static uint8_t report_data[8] = { 0 };

int main(void)
{
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    /* 1. Allocate top-level context (uses GCC/Clang cleanup attribute) */
    _cleanup_vbluez_ vbluez_t *vbluez = vbluez_new();
    if (!vbluez) return EXIT_FAILURE;

    /* 2. Configure BLE Advertisement */
    vbluez->advertisement.adapter          = "/org/bluez/hci0";
    vbluez->advertisement.application_path = "/com/vbluez/app";
    vbluez->advertisement.path             = "/com/vbluez/adv0";
    vbluez->advertisement.local_name       = "Virtual BLE Controller";
    vbluez->advertisement.appearance       = APPEARANCE_GAMEPAD;
    vbluez->advertisement.type             = "peripheral";

    /* 3. Build GATT Tree: Application -> Service -> Characteristic */
    vbluez->config.application = calloc(1, sizeof(vbluez_gatt_application));
    vbluez_gatt_dbus_info_new(&vbluez->config.application->info);
    vbluez->config.application->info->path            = "/com/vbluez/app";
    vbluez->config.application->info->bluez_interface = ORG_BLUEZ_GATT_APPLICATION_1;

    vbluez->config.application->services_size = 1;
    vbluez->config.application->services = calloc(1, sizeof(vbluez_gatt_service *));

    vbluez_gatt_service *svc = calloc(1, sizeof(vbluez_gatt_service));
    vbluez_gatt_dbus_info_new(&svc->info);
    svc->info->uuid            = GATT_SERVICE_HID_UUID;
    svc->info->path            = "/com/vbluez/app/service0";
    svc->info->bluez_interface = ORG_BLUEZ_GATT_SERVICE_1;
    svc->info->vtable          = vbluez_gatt_service_vtable;
    vbluez->config.application->services[0] = svc;

    svc->characteristics_size = 1;
    svc->characteristics = calloc(1, sizeof(vbluez_gatt_characteristic *));

    vbluez_gatt_characteristic *chr = calloc(1, sizeof(vbluez_gatt_characteristic));
    vbluez_gatt_dbus_info_new(&chr->info);
    chr->info->uuid            = GATT_CHAR_REPORT_UUID;
    chr->info->path            = "/com/vbluez/app/service0/char0";
    chr->info->bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1;
    chr->info->flags           = FLAGS_READ_NOTIFY;
    chr->info->data            = report_data;
    *(size_t *)&chr->info->data_size = sizeof(report_data);
    chr->info->vtable          = vbluez_gatt_notification_characteristic_vtable;
    svc->characteristics[0] = chr;

    /* 4. Register objects on System D-Bus and start advertising */
    if (vbluez_init(vbluez) != 0) {
        return EXIT_FAILURE;
    }

    /* 5. Process D-Bus events */
    while (keep_running) {
        int r = sd_bus_process(vbluez->internal.bus, NULL);
        if (r < 0) break;
        if (r > 0) continue;

        /* Example: Push updated report data when state changes */
        // report_data[0] = 0x01;
        // trigger_ble_gamepad_update(chr->info);

        r = sd_bus_wait(vbluez->internal.bus, 500000);
        if (r < 0 && r != -EINTR) break;
    }

    return EXIT_SUCCESS;
}
```

---

## Using the Adapter Manager & MAC Utilities

### Changing an Adapter's MAC Address via D-Bus
Ensure the `adapter-manager` daemon is running with `CAP_NET_ADMIN` (or as `root`), then call it from any D-Bus client:

```c
mac_t raw_mac;
macaddress_t mac_str;

/* Generate a valid Locally Administered Unicast MAC address */
if (vbluez_macaddress_locally_administered_address(raw_mac) == 0 &&
    vbluez_generate_macaddress(raw_mac, mac_str) == 0) {

    /* Request MAC change via com.vbluez.AdapterManager */
    if (vbluez_dbus_set_macaddress(bus, "hci0", mac_str) == 0) {
        /* Wait up to 3 seconds for BlueZ to reflect Powered=true */
        vbluez_wait_adapter_powered(bus, "/org/bluez/hci0", true, 3000);
    }
}
```

### Direct MGMT Socket API (`vbluez-commands.h`)
If your process already holds `CAP_NET_ADMIN`, you can bypass the daemon and talk directly to the kernel Bluetooth MGMT channel:

```c
vbluez_power_off("hci0");
vbluez_change_macaddress("hci0", "02:AA:BB:CC:DD:EE");
vbluez_power_on("hci0");
```

---

## Sending Notifications

`vbluez` supports two notification transport modes automatically via `trigger_ble_gamepad_update(info)`:

1. **High-Speed Socket Mode (`AcquireNotify`)**: If BlueZ acquires a `SOCK_SEQPACKET` file descriptor via `AcquireNotify`, updates are written directly to `notify_fd` with zero D-Bus overhead.
2. **Standard D-Bus Signal Mode (`StartNotify`)**: If `AcquireNotify` is not used by the host BlueZ version, updates fall back to `org.freedesktop.DBus.Properties.PropertiesChanged` signals on the `"Value"` property.
