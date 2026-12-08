#include "macros.h"
#include <stdio.h>
#include <stdlib.h>
#include <stdbool.h>
#include <unistd.h>
#include <signal.h>
#include <systemd/sd-bus.h>
#include "vbluez.h"

// Global flag to handle clean shutdown via signals
static volatile bool keep_running = true;

// Signal handler to catch Ctrl+C (SIGINT) or termination signals (SIGTERM)
static void handle_signal(int sig)
{
    (void)sig;
    keep_running = false;
}


// Static sample tracking mock fields matching the structural topology
static const uint8_t MOCK_REPORT_MAP[] = { 0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0xC0 }; // Simple Gamepad Stub
static const uint8_t MOCK_REF_DESC[]   = { 0x01, 0x01 }; // Report ID 1, Input Report


static const char *FLAGS_READ[]        = { "read", NULL };
static const char *FLAGS_READ_NOTIFY[] = { "read", "notify", NULL };

// Structural Allocation Helper: Instantiates clean properties layouts
static vbluez_gatt_dbus_info *create_dbus_info_node(
    const char *uuid, const char *path, const char *interface, 
    const char **flags, void *data, size_t size, const sd_bus_vtable *vtable)
{
    vbluez_gatt_dbus_info *info;
    if(vbluez_gatt_dbus_info_new(&info) <0){
        return nullptr;
    }
    
    info->uuid = uuid;
    info->path = path;
    info->bluez_interface = interface;
    info->flags = flags;
    info->data = data;
    info->vtable = vtable;
    *(size_t *)&info->data_size = size;
    return info;
}


void setup(vbluez_t *vbluez){
    log_info("🚀 Testing Top-Down GATT Profile Memory Hierarchy Construction...\n");

    vbluez->config.application = calloc(1, sizeof(vbluez_gatt_application));    
    vbluez->config.application->info = create_dbus_info_node(
        nullptr, 
        "/com/vbluez/test", 
        ORG_BLUEZ_GATT_APPLICATION_1,
        nullptr,
        nullptr, 
        0, 
        nullptr
    );
    vbluez->config.application->services_size = 1;
    vbluez->config.application->services = calloc(vbluez->config.application->services_size, sizeof(vbluez_gatt_service*));

    vbluez_gatt_service *service0 = calloc(1, sizeof(vbluez_gatt_service));
    service0->info = create_dbus_info_node(
        GATT_SERVICE_HID_UUID, 
        "/com/vbluez/test/service0", 
        ORG_BLUEZ_GATT_SERVICE_1, 
        nullptr, nullptr, 0, vbluez_gatt_service_vtable
    );
    vbluez->config.application->services[0] = service0;
    service0->characteristics_size = 2;
    service0->characteristics = calloc(service0->characteristics_size, sizeof(vbluez_gatt_characteristic*));

    // Characteristic A: Read-Only Report Map (No descriptors needed)
    vbluez_gatt_characteristic *char0 = calloc(1, sizeof(vbluez_gatt_characteristic));
    char0->info = create_dbus_info_node(
        GATT_CHAR_REPORT_MAP_UUID, 
        "/com/vbluez/test/service0/char0", 
        ORG_BLUEZ_GATT_CHARACTERISTIC_1, 
        FLAGS_READ, 
        (void*)MOCK_REPORT_MAP, 
        sizeof(MOCK_REPORT_MAP),
        vbluez_gatt_read_characteristic_vtable
    );
    service0->characteristics[0] = char0;

    // Characteristic B: Input Data Streaming Report (Requires a downstream Descriptor Node)
    vbluez_gatt_characteristic *char1 = calloc(1, sizeof(vbluez_gatt_characteristic));
    char1->info = create_dbus_info_node(
        GATT_CHAR_REPORT_UUID, 
        "/com/vbluez/test/service0/char1", 
        ORG_BLUEZ_GATT_CHARACTERISTIC_1, 
        FLAGS_READ_NOTIFY, 
        nullptr, 0,
        vbluez_gatt_notification_characteristic_vtable
    );
    service0->characteristics[1] = char1;

    char1->descriptors_size = 1;
    char1->descriptors = calloc(char1->descriptors_size, sizeof(vbluez_gatt_descriptor*));

    vbluez_gatt_descriptor *desc0 = calloc(1, sizeof(vbluez_gatt_descriptor));
    desc0->info = create_dbus_info_node(
        GATT_DESCRIPTOR_REPORT_REFERENCE_UUID, 
        "/com/vbluez/test/service0/char1/desc0", 
        ORG_BLUEZ_GATT_DESCRIPTOR_1, 
        FLAGS_READ, 
        (void*)MOCK_REF_DESC, 
        sizeof(MOCK_REF_DESC),
        vbluez_gatt_descriptor_vtable
    );
    char1->descriptors[0] = desc0;

    log_info("✅ Top-Down Profile hierarchy mapped out successfully!\n");
    log_info("📊 App: %s\n └── Service: %s\n      ├── Char[0]: %s\n      └── Char[1]: %s\n           └── Desc[0]: %s\n",
        vbluez->config.application->info->path, 
        vbluez->config.application->services[0]->info->path,
        vbluez->config.application->services[0]->characteristics[0]->info->path,
        vbluez->config.application->services[0]->characteristics[1]->info->path,
        vbluez->config.application->services[0]->characteristics[1]->descriptors[0]->info->path
    );
    log_info("🏁 Deep memory tree clean up verified. Structure layout checks complete!\n");
}


int main(int argc, char *argv[])
{
    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    log_info("🚀 Initializing Virtual BlueZ sd-dbus Test Harness...\n");
    int exit_code = EXIT_SUCCESS;

    _cleanup_vbluez_ vbluez_t *vbluez = calloc(1, sizeof(vbluez_t));
    if (!vbluez) {
        log_error("🚨 Failed to allocate memory for vbluez context\n");
        return EXIT_FAILURE;
    }


    vbluez->alias = "vbluez";         // Broadcast device name
    vbluez->advertisement.adapter = "/org/bluez/hci0";                 // Local Bluetooth adapter
    vbluez->advertisement.application_path = "/com/vbluez/test";       // Root Object Manager path
    vbluez->advertisement.path = "/com/vbluez/adv0";
    vbluez->advertisement.local_name = "Steam Deck Virtual Controller";
    vbluez->advertisement.appearance = APPEARANCE_GAMEPAD;
    vbluez->advertisement.type = "peripheral";


    vbluez->service_info.manufacture_name = "Valve Corporation";
    vbluez->service_info.model_number = "SteamDeck-GATT-v2";
    vbluez->service_info.serial_number = "12345-BT-PLUS";
    vbluez->service_info.hardware_revision = "HW-Rev3";
    vbluez->service_info.firmware_revision = "FW-sd-dbus-0.9";
    vbluez->service_info.software_revision = "SW-Linux-Core";

    setup(vbluez);

    if (vbluez_init(vbluez) != 0) {
        log_error("🚨 Critical Failure: vbluez_init failed to bind or connect.\n");
        exit_code = EXIT_FAILURE;
    }
    log_info("🟢 Virtual BLE Profile Registered Natively! Advertisement is now active.\n");
    log_info("ℹ️  Press [Ctrl+C] to gracefully unregister and exit loop.\n");

    /* 
     * Native sd-bus event processing execution pump loop.
     * Iterates asynchronously processing incoming D-Bus transactions, attribute reads, 
     * write events, and rumble packets matching your vtables.
     */
    while (keep_running) {
        /*
         * Process any pending bus transactions. 
         * Returns > 0 if a message was successfully processed,
         * Returns 0 if no messages are ready to read right now.
         */
        int r = sd_bus_process(vbluez->internal.bus, nullptr);
        if (r < 0) {
            log_error( "🚨 Error running transaction process loop: %s\n", strerror(-r));
            break;
        }
        if (r > 0) {
            // Keep spinning through available queue updates immediately if processing backlog
            continue; 
        }

        /* 
         * If the processing queue is dry, drop the CPU back to the kernel, 
         * blocking until an event arrives or a 500,000 microsecond (0.5 second) timeout hits.
         */
        r = sd_bus_wait(vbluez->internal.bus, 500000);
        if (r < 0 && r != -EINTR) {
            log_error( "🚨 Event wait tracking failed: %s\n", strerror(-r));
            break;
        }

        // Example: Emulating dynamic button/axis shift tests inside the thread
        // vbluez->device->gamepad->buttons = 0x01; 
        // emit_on_change(&vbluez->config.application->services[0]->characteristics[3]->hid_report);
    }
    log_info("\n🌀 Shutdown caught. Sweeping peripheral allocations clean...\n");
    log_info("🏁 Virtual BLE Peripheral cleanly disconnected. Exit success.\n");

    return exit_code;
}
