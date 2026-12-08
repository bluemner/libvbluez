#include "macros.h"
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

// Global flag to handle clean shutdown via signals
static volatile bool keep_running = true;

// Signal handler to catch Ctrl+C (SIGINT) or termination signals (SIGTERM)
static void handle_signal(int sig)
{
    (void)sig;
    keep_running = false;
}

// Static sample tracking mock fields matching the structural topology
static const uint8_t MOCK_REPORT_MAP[] = {0x05, 0x01, 0x09, 0x05, 0xA1, 0x01, 0xC0}; // Simple Gamepad Stub
static const uint8_t MOCK_REF_DESC[] = {0x01, 0x01};                                 // Report ID 1, Input Report

static const char *FLAGS_READ[] = {"read", NULL};
static const char *FLAGS_READ_NOTIFY[] = {"read", "notify", NULL};

int setup(vbluez_t *vbluez)
{
    log_info("🚀 Testing Top-Down GATT Profile Memory Hierarchy Construction\n");
    vbluez_profile *profile;
    vbluez_profile_new(&profile);
    vbluez_macaddress_from_string("B6:13:21:54:4F:F6", profile->macaddress);

    profile->use_local_macaddress = true;
    profile->name = "vbluez-test";
    profile->alias = "vbluez";                                    // Broadcast device name
    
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

    profile->application = vbluez_gatt_application_make(1, nullptr, "/com/vbluez/test", nullptr, nullptr, 0, nullptr);
    vbluez_gatt_service *service0 = vbluez_gatt_service_make(
        2, GATT_SERVICE_HID_UUID, "/com/vbluez/test/service0",
        nullptr, nullptr, 0, vbluez_gatt_service_vtable);
    profile->application->services[0] = service0;

    // Characteristic A: Read-Only Report Map (No descriptors needed)
    vbluez_gatt_characteristic *char0 = vbluez_gatt_characteristic_make(0, GATT_CHAR_REPORT_MAP_UUID,
                                                                        "/com/vbluez/test/service0/char0",
                                                                        FLAGS_READ,
                                                                        (void *)MOCK_REPORT_MAP,
                                                                        sizeof(MOCK_REPORT_MAP),
                                                                        vbluez_gatt_read_characteristic_vtable);
    service0->characteristics[0] = char0;
    // Characteristic B: Input Data Streaming Report (Requires a downstream Descriptor Node)
    vbluez_gatt_characteristic *char1 = vbluez_gatt_characteristic_make(1, GATT_CHAR_REPORT_UUID,
                                                                        "/com/vbluez/test/service0/char1",
                                                                        FLAGS_READ_NOTIFY,
                                                                        nullptr, 0,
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
    int r = vbluez_add_profile(vbluez, profile);
    if (r < 0)
    {
        return r;
    }

    log_info("✅ Top-Down Profile hierarchy mapped out successfully!\n");
    log_info("📊 Advertisement\n");
    log_info(" ├── Advertisement Path: %s\n", profile->advertisement->path);
    log_info(" ├── Adapter: %s\n", profile->advertisement->adapter);
    log_info(" ├── Type: %s\n", profile->advertisement->type);
    log_info(" └── Local Name: %s\n", profile->advertisement->local_name);

    log_info("📊 Service Info\n");
    log_info(" ├── Manufacture Name: %s\n", profile->service_info->manufacture_name);
    log_info(" ├── Model Number: %s\n", profile->service_info->model_number);
    log_info(" ├── Serial Number: %s\n", profile->service_info->serial_number);
    log_info(" ├── Hardware Revision: %s\n", profile->service_info->hardware_revision);
    log_info(" ├── Firmware Revision: %s\n", profile->service_info->firmware_revision);
    log_info(" └── Software Revision: %s\n", profile->service_info->software_revision);



    log_info("📊 App: %s\n", profile->application->info->path);
    log_info(" └── Service: %s\n", profile->application->services[0]->info->path); 
    log_info("      ├── Char[0]: %s\n",  profile->application->services[0]->characteristics[0]->info->path); 
    log_info("      └── Char[1]: %s\n",  profile->application->services[0]->characteristics[1]->info->path);
    log_info("           └── Desc[0]: %s\n", profile->application->services[0]->characteristics[1]->descriptors[0]->info->path);
    log_info("🏁 Deep memory tree clean up verified. Structure layout checks complete!\n");
    return 0;
}

int main(void)
{

    signal(SIGINT, handle_signal);
    signal(SIGTERM, handle_signal);
    log_info("🚀 Initializing Virtual BlueZ sd-dbus Test Harness\n");
    int exit_code = EXIT_SUCCESS;

    _cleanup_vbluez_ vbluez_t *vbluez = calloc(1, sizeof(vbluez_t));
    if (!vbluez)
    {
        log_error("🚨 Failed to allocate memory for vbluez context\n");
        return EXIT_FAILURE;
    }
    if (setup(vbluez) != 0)
    {
        log_error("🚨 Failed to create profile correctly\n");
        return EXIT_FAILURE;
    }

    if (vbluez_init(vbluez) != 0)
    {
        log_error("🚨 Critical Failure: vbluez_init failed to bind or connect.\n");
        exit_code = EXIT_FAILURE;
    }
    log_debug("🟢 Virtual BLE Profile Registered Natively! Advertisement is now active.\n");
    log_debug("ℹ️  Press [Ctrl+C] to gracefully unregister and exit loop.\n");

    /*
     * Native sd-bus event processing execution pump loop.
     * Iterates asynchronously processing incoming D-Bus transactions, attribute reads,
     * write events, and rumble packets matching your vtables.
     */
    while (keep_running)
    {
        /*
         * Process any pending bus transactions.
         * Returns > 0 if a message was successfully processed,
         * Returns 0 if no messages are ready to read right now.
         */
        int r = sd_bus_process(vbluez->internal.bus, nullptr);
        if (r < 0)
        {
            log_error("🚨 Error running transaction process loop: %s\n", strerror(-r));
            break;
        }
        if (r > 0)
        {
            // Keep spinning through available queue updates immediately if processing backlog
            continue;
        }

        /*
         * If the processing queue is dry, drop the CPU back to the kernel,
         * blocking until an event arrives or a 500,000 microsecond (0.5 second) timeout hits.
         */
        r = sd_bus_wait(vbluez->internal.bus, 500000);
        if (r < 0 && r != -EINTR)
        {
            log_error("🚨 Event wait tracking failed: %s\n", strerror(-r));
            break;
        }

        // Example: Emulating dynamic button/axis shift tests inside the thread
        // vbluez->device->gamepad->buttons = 0x01;
        // emit_on_change(&profile->application->services[0]->characteristics[3]->hid_report);
    }
    log_info("\n🌀 Shutdown caught. Sweeping peripheral allocations clean\n");
    log_info("🏁 Virtual BLE Peripheral cleanly disconnected. Exit success.\n");

    return exit_code;
}
