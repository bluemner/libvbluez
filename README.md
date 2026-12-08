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
        APP[vbluez_t Context & vbluez_profile]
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
    participant Bus as System D-Bus (org.bluez / com.vbluez)
    

    App->>Lib: Build vbluez_profile & GATT Tree
    App->>Lib: vbluez_add_profile(vbluez, profile)
    App->>Lib: vbluez_init(vbluez)
    opt use_local_macaddress
    Lib->>Bus: sd_bus_change mac address() (com.vbluez)
    end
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
| `vbluez-dbus-client.c` | D-Bus client helpers for calling `com.vbluez.AdapterManager`, watching bus name ownership, and waiting for adapter `Powered` state transitions. |
| `vbluez-dbus-helper.c` | Standalone service for setting changing macaddress |
---

## Quick Start: Creating a Virtual BLE Peripheral

### 1. Prerequisites
* Linux kernel with BlueZ (`bluetoothd` running with `--experimental` if using certain GATT/LE features).
* `libsystemd-dev` (`sd-bus`) and `libbluetooth-dev`.

### 2. Build the GATT Hierarchy & Run the Event Loop

```c
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <signal.h>
#include <systemd/sd-bus.h>
#include "vbluez.h"
#include "vbluez-core.h"
#include "vbluez-gatt.h"
#include "vbluez-gatt.register.h"

static volatile bool keep_running = true;
static void handle_signal(int sig) { (void)sig; keep_running = false; }

static const uint8_t MOCK_REPORT_MAP[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0xC0 };
static const uint8_t MOCK_REF_DESC[]   = { 0x01, 0x01 }; /* Report ID 1, Input Report */

static const char *FLAGS_READ[]        = { "read", NULL };
static const char *FLAGS_READ_NOTIFY[] = { "read", "notify", NULL };

int setup_profile(vbluez_t *vbluez)
{
   vbluez_profile *profile = vbluez_profile_make(
        "vbluez-test","vbluez", "B6:13:21:54:4F:F6", true
    );
    if (!profile) return -ENOMEM;
    
    profile->advertisement = vbluez_dbus_advertisement_make(
        nullptr,
        nullptr,
        nullptr,
        "/com/vbluez/adv0", // advertisement path
        "/org/bluez/hci0",  // Bluetooth Device Adapter path
        "peripheral", // Type
        "Virtual Controller", // local name
        APPEARANCE_GAMEPAD,
        false
    );

    profile->service_info = vbluez_service_info_make(
        "Demo",
        "GATT-v2",
        "12345-BT-PLUS",
        "HW-Rev3",
        "FW-sd-dbus-0.9",
        "SW-Linux-Core"
    );
    // Application A
    profile->application = vbluez_gatt_application_make(
        1, nullptr, "/com/vbluez/test", nullptr, nullptr, 0, nullptr);
    // Service A
    vbluez_gatt_service *service0 = vbluez_gatt_service_make(
        2, GATT_SERVICE_HID_UUID, "/com/vbluez/test/service0",
        nullptr, nullptr, 0, vbluez_gatt_service_vtable);
    profile->application->services[0] = service0;

    // Characteristic A: Read-Only Report Map (No descriptors needed)
    vbluez_gatt_characteristic *char0 = vbluez_gatt_characteristic_make(
        0, GATT_CHAR_REPORT_MAP_UUID,
        "/com/vbluez/test/service0/char0",
        FLAGS_READ,
        (void *)MOCK_REPORT_MAP,
        sizeof(MOCK_REPORT_MAP),
        vbluez_gatt_read_characteristic_vtable);
    
    service0->characteristics[0] = char0;
    // Characteristic B: Input Data Streaming Report (Requires a downstream Descriptor Node)
    vbluez_gatt_characteristic *char1 = vbluez_gatt_characteristic_make(
        1, GATT_CHAR_REPORT_UUID,
        "/com/vbluez/test/service0/char1",
        FLAGS_READ_NOTIFY,
        nullptr, 
        0,
        vbluez_gatt_notification_characteristic_vtable);

    service0->characteristics[1] = char1;
    vbluez_gatt_descriptor *desc0 = vbluez_gatt_descriptor_make(
        GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
        "/com/vbluez/test/service0/char1/desc0",
        FLAGS_READ,
        (void *)MOCK_REF_DESC,
        sizeof(MOCK_REF_DESC),
        vbluez_gatt_descriptor_vtable
    );
    char1->descriptors[0] = desc0;
    // Attach Profile to vbluez Context
    return vbluez_add_profile(vbluez, profile);
}

int main(void)
{
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);

    _cleanup_vbluez_ vbluez_t *vbluez;
    vbluez_new(vbluez);
    if (!vbluez) return EXIT_FAILURE;

    if (setup_profile(vbluez) != 0) {
        return EXIT_FAILURE;
    }

    /* Register objects on System D-Bus and start advertising */
    if (vbluez_init(vbluez) != 0) {
        return EXIT_FAILURE;
    }

    /* Process D-Bus events */
    while (keep_running) {
        int r = sd_bus_process(vbluez->internal.bus, NULL);
        if (r < 0) break;
        if (r > 0) continue;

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


## Licenses and Dependencies

`libvbluez` is under the LGPL-2.1-only [see LICENSE](./LICENSE); 

[source](./source) / [include](./include) files should be marked with `SPDX-License-Identifier` with the correct license used. 

### Maros and Tests

The following Licensed under BSD-3-Clause to allow ease of use in projects

* [./include/macros.h](./include/macros.h) Licensed under BSD-3-Clause
* [./source/vbluez-test.c](./source/vbluez-test.c) Licensed under BSD-3-Clause
* [./source/service/vbluez-dbus-helper.test.c](./source/service/vbluez-dbus-helper.test.c) Licensed under BSD-3-Clause