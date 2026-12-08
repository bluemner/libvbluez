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
#include <signal.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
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

/* Helper to allocate and populate a GATT D-Bus node */
static vbluez_gatt_dbus_info *create_dbus_info_node(
    const char *uuid, const char *path, const char *interface,
    const char **flags, void *data, size_t size, const sd_bus_vtable *vtable)
{
    vbluez_gatt_dbus_info *info;
    if (vbluez_gatt_dbus_info_new(&info) < 0) {
        return NULL;
    }

    info->uuid            = uuid;
    info->path            = path;
    info->bluez_interface = interface;
    info->flags           = flags;
    info->data            = data;
    info->vtable          = vtable;
    *(size_t *)&info->data_size = size;
    return info;
}

int setup_profile(vbluez_t *vbluez)
{
    vbluez_profile *profile;
    vbluez_profile_new(&profile);

    /* 1. Configure Identity, MAC Address, and Advertisement */
    vbluez_macaddress_from_string("B6:13:21:54:4F:F6", profile->macaddress);
    profile->name  = "vbluez-test";
    profile->alias = "vbluez";

    profile->advertisement.adapter          = "/org/bluez/hci0";
    profile->advertisement.application_path = "/com/vbluez/test";
    profile->advertisement.path             = "/com/vbluez/adv0";
    profile->advertisement.local_name       = "Virtual Controller";
    profile->advertisement.appearance       = APPEARANCE_GAMEPAD;
    profile->advertisement.type             = "peripheral";

    /* 2. Configure Device Information Service (DIS) Metadata */
    profile->service_info.manufacture_name  = "Demo";
    profile->service_info.model_number      = "GATT-v2";
    profile->service_info.serial_number     = "12345-BT-PLUS";
    profile->service_info.hardware_revision = "HW-Rev3";
    profile->service_info.firmware_revision = "FW-sd-dbus-0.9";
    profile->service_info.software_revision = "SW-Linux-Core";

    /* 3. Build Top-Down GATT Tree: Application -> Service -> Characteristics -> Descriptor */
    profile->application = calloc(1, sizeof(vbluez_gatt_application));
    profile->application->info = create_dbus_info_node(
        NULL, "/com/vbluez/test", ORG_BLUEZ_GATT_APPLICATION_1,
        NULL, NULL, 0, NULL
    );

    profile->application->services_size = 1;
    profile->application->services = calloc(1, sizeof(vbluez_gatt_service *));

    vbluez_gatt_service *service0 = calloc(1, sizeof(vbluez_gatt_service));
    service0->info = create_dbus_info_node(
        GATT_SERVICE_HID_UUID, "/com/vbluez/test/service0", ORG_BLUEZ_GATT_SERVICE_1,
        NULL, NULL, 0, vbluez_gatt_service_vtable
    );
    profile->application->services[0] = service0;

    service0->characteristics_size = 2;
    service0->characteristics = calloc(2, sizeof(vbluez_gatt_characteristic *));

    /* Characteristic A: Read-Only HID Report Map */
    vbluez_gatt_characteristic *char0 = calloc(1, sizeof(vbluez_gatt_characteristic));
    char0->info = create_dbus_info_node(
        GATT_CHAR_REPORT_MAP_UUID, "/com/vbluez/test/service0/char0", ORG_BLUEZ_GATT_CHARACTERISTIC_1,
        FLAGS_READ, (void *)MOCK_REPORT_MAP, sizeof(MOCK_REPORT_MAP),
        vbluez_gatt_read_characteristic_vtable
    );
    service0->characteristics[0] = char0;

    /* Characteristic B: Input Report with Notify + Report Reference Descriptor */
    vbluez_gatt_characteristic *char1 = calloc(1, sizeof(vbluez_gatt_characteristic));
    char1->info = create_dbus_info_node(
        GATT_CHAR_REPORT_UUID, "/com/vbluez/test/service0/char1", ORG_BLUEZ_GATT_CHARACTERISTIC_1,
        FLAGS_READ_NOTIFY, NULL, 0,
        vbluez_gatt_notification_characteristic_vtable
    );
    service0->characteristics[1] = char1;

    char1->descriptors_size = 1;
    char1->descriptors = calloc(1, sizeof(vbluez_gatt_descriptor *));

    vbluez_gatt_descriptor *desc0 = calloc(1, sizeof(vbluez_gatt_descriptor));
    desc0->info = create_dbus_info_node(
        GATT_DESCRIPTOR_REPORT_REFERENCE_UUID, "/com/vbluez/test/service0/char1/desc0",
        ORG_BLUEZ_GATT_DESCRIPTOR_1, FLAGS_READ, (void *)MOCK_REF_DESC, sizeof(MOCK_REF_DESC),
        vbluez_gatt_descriptor_vtable
    );
    char1->descriptors[0] = desc0;

    /* 4. Attach Profile to vbluez Context */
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
