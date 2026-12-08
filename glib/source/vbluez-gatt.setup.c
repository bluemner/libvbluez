#include "vbluez-gatt.setup.h"
#include "vbluez-gatt.register.h"

const char *OBJECT_MANAGER_XML =
    "<node>"
    "    <interface name='org.freedesktop.DBus.ObjectManager'>"
    "        <method name='GetManagedObjects'>"
    "            <arg type='a{oa{sa{sv}}}' direction='out'/>"
    "        </method>"
    "    </interface>"
    "</node>";

const char *BLUEZ_GATT_REGISTER_READ_CHARACTERISTIC =
    "<node>"
    "  <interface name='org.bluez.GattCharacteristic1'>"
    "    <method name='ReadValue'>"
    "       <arg type='a{sv}' direction='in'/>"
    "       <arg type='ay' direction='out'/>"
    "    </method>"
    "    <property name='UUID' type='s' access='read' />"
    "    <property name='Service' type='o' access='read' />"
    "    <property name='Flags' type='as' access='read' />"
    "    <property name='Descriptors' type='ao' access='read' />"
    "  </interface>"
    "  <interface name='org.freedesktop.DBus.Properties'>"
    "    <method name='Get'>"
    "      <arg type='s' direction='in' />"
    "      <arg type='s' direction='in' />"
    "      <arg type='v' direction='out' />"
    "    </method>"
    "    <method name='GetAll'>"
    "      <arg type='s' direction='in' />"
    "      <arg type='a{sv}' direction='out' />"
    "    </method>"
    "  </interface>"
    "</node>";

const char *BLUEZ_GATT_REGISTER_WRITE_CHARACTERISTIC =
    "<node>"
    "  <interface name='org.bluez.GattCharacteristic1'>"
    "    <method name='WriteValue'>"
    "      <arg type='ay' direction='in' />"
    "      <arg type='a{sv}' direction='in' />"
    "    </method>"
    "    <property name='UUID' type='s' access='read' />"
    "    <property name='Service' type='o' access='read' />"
    "    <property name='Flags' type='as' access='read' />"
    "    <property name='Descriptors' type='ao' access='read' />"
    "  </interface>"
    "  <interface name='org.freedesktop.DBus.Properties'>"
    "    <method name='Get'>"
    "      <arg type='s' direction='in' />"
    "      <arg type='s' direction='in' />"
    "      <arg type='v' direction='out' />"
    "    </method>"
    "    <method name='GetAll'>"
    "      <arg type='s' direction='in' />"
    "      <arg type='a{sv}' direction='out' />"
    "    </method>"
    "  </interface>"
    "</node>";

const char *BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC =
    "<node>"
    "    <interface name='org.bluez.GattCharacteristic1'>"
    "        <method name='ReadValue'>"
    "            <arg type='a{sv}' name='options' direction='in' />"
    "            <arg type='ay' name='value' direction='out' />"
    "        </method>"
    ""
    "        <!-- Legacy/Standard Notification Pathway -->"
    "        <method name='StartNotify' />"
    "        <method name='StopNotify' />"
    ""
    "        <property name='UUID' type='s' access='read' />"
    "        <property name='Service' type='o' access='read' />"
    "        <property name='Value' type='ay' access='read' />"
    "        <property name='Notifying' type='b' access='read' />"
    "        <property name='Flags' type='as' access='read' />"
    "    </interface>"
    "    <interface name='org.freedesktop.DBus.Properties'>"
    "        <method name='Get'>"
    "            <arg type='s' name='interface' direction='in' />"
    "            <arg type='s' name='property' direction='in' />"
    "            <arg type='v' name='value' direction='out' />"
    "        </method>"
    "        <method name='GetAll'>"
    "            <arg type='s' name='interface' direction='in' />"
    "            <arg type='a{sv}' name='props' direction='out' />"
    "        </method>"
    "    </interface>"
    "    <!-- Child descriptor node -->"
    "    <node name='desc0' />"
    "</node>";

const char *BLUEZ_GATT_REGISTER_ACQUIRE_NOTIFY_CHARACTERISTIC =
    "<node>"
    "    <interface name='org.bluez.GattCharacteristic1'>"
    "        <method name='ReadValue'>"
    "            <arg type='a{sv}' name='options' direction='in' />"
    "            <arg type='ay' name='value' direction='out' />"
    "        </method>"
    ""
    "        <!-- Legacy/Standard Notification Pathway -->"
    "        <method name='StartNotify' />"
    "        <method name='StopNotify' />"
    ""
    "        <!-- High-Speed/Low-Latency Socket Pathway -->"
    "        <method name='AcquireNotify'>"
    "          <arg name='options' type='a{sv}' direction='in'/>"
    "          <arg name='fd' type='h' direction='out'/>"
    "          <arg name='mtu' type='q' direction='out'/>"
    "        </method>"
    ""
    "        <property name='UUID' type='s' access='read' />"
    "        <property name='Service' type='o' access='read' />"
    "        <property name='Value' type='ay' access='read' />"
    "        <property name='Notifying' type='b' access='read' />"
    "        <property name='Flags' type='as' access='read' />"
    "    </interface>"
    "    <interface name='org.freedesktop.DBus.Properties'>"
    "        <method name='Get'>"
    "            <arg type='s' name='interface' direction='in' />"
    "            <arg type='s' name='property' direction='in' />"
    "            <arg type='v' name='value' direction='out' />"
    "        </method>"
    "        <method name='GetAll'>"
    "            <arg type='s' name='interface' direction='in' />"
    "            <arg type='a{sv}' name='props' direction='out' />"
    "        </method>"
    "    </interface>"
    "    <!-- Child descriptor node -->"
    "    <node name='desc0' />"
    "</node>";


   


const char *BLUEZ_GATT_HID_SERVICE_XML =
    "<node>"
    "    <interface name='org.bluez.GattService1'>"
    "        <property name='UUID' type='s' access='read' />"
    "        <property name='Primary' type='b' access='read' />"
    "        <property name='Characteristics' type='ao' access='read' />"
    "    </interface>"
    "    <interface name='org.freedesktop.DBus.Properties'>"
    "        <method name='Get'>"
    "            <arg type='s' direction='in' />"
    "            <arg type='s' direction='in' />"
    "            <arg type='v' direction='out' />"
    "        </method>"
    "        <method name='GetAll'>"
    "            <arg type='s' direction='in' />"
    "            <arg type='a{sv}' direction='out' />"
    "        </method>"
    "    </interface>"
    "    <node name='char0' />"
    "    <node name='char1' />"
    "    <node name='char2' />"
    "    <node name='char3' />"
    "    <node name='char4' />"
    "    <node name='char5' />"
    "    <node name='char6' />"
    "    <node name='char7' />"
    "    <node name='char8' />"
    "    <node name='char9' />"
    "</node>";

const char *BLUEZ_GATT_BATTERY_SERVICE_XML =
    "<node>"
    "    <interface name='org.bluez.GattService1'>"
    "        <property name='UUID' type='s' access='read' />"
    "        <property name='Primary' type='b' access='read' />"
    "        <property name='Characteristics' type='ao' access='read' />"
    "    </interface>"
    "    <interface name='org.freedesktop.DBus.Properties'>"
    "        <method name='Get'>"
    "            <arg type='s' name='interface_name' direction='in' />"
    "            <arg type='s' name='property_name' direction='in' />"
    "            <arg type='v' name='value' direction='out' />"
    "        </method>"
    "        <method name='GetAll'>"
    "            <arg type='s' name='interface_name' direction='in' />"
    "            <arg type='a{sv}' name='props' direction='out' />"
    "        </method>"
    "    </interface>"
    "    <!-- Child nodes allow D-Bus navigation -->"
    "    <node name='char0' />"
    "</node>";

const char *BLUEZ_GATT_DEVICE_INFORMATION_SERVICE_XML =
    "<node>"
    "    <interface name='org.bluez.GattService1'>"
    "        <property name='UUID' type='s' access='read' />"
    "        <property name='Primary' type='b' access='read' />"
    "        <property name='Characteristics' type='ao' access='read' />"
    "    </interface>"
    "    <interface name='org.freedesktop.DBus.Properties'>"
    "        <method name='Get'>"
    "            <arg type='s' direction='in' />"
    "            <arg type='s' direction='in' />"
    "            <arg type='v' direction='out' />"
    "        </method>"
    "        <method name='GetAll'>"
    "            <arg type='s' direction='in' />"
    "            <arg type='a{sv}' direction='out' />"
    "        </method>"
    "    </interface>"
    "    <node name='char0' />"
    "    <node name='char1' />"
    "    <node name='char2' />"
    "    <node name='char3' />"
    "    <node name='char4' />"
    "    <node name='char5' />"
    "</node>";

const char *BLUEZ_GATT_REGISTER_READ_DESCRIPTOR =
    "<node>"
    "    <interface name='org.bluez.GattDescriptor1'>"
    "        <method name='ReadValue'>"
    "            <arg type='a{sv}' direction='in'/>"
    "            <arg type='ay' direction='out'/>"
    "        </method>"
    "        <property name='UUID' type='s' access='read'/>"
    "        <property name='Characteristic' type='o' access='read'/>"
    "        <property name='Flags' type='as' access='read'/>"
    "    </interface>"
    "    <interface name='org.freedesktop.DBus.Properties'>"
    "        <method name='Get'>"
    "            <arg type='s' direction='in'/>"
    "            <arg type='s' direction='in'/>"
    "            <arg type='v' direction='out'/>"
    "        </method>"
    "        <method name='GetAll'>"
    "            <arg type='s' direction='in'/>"
    "            <arg type='a{sv}' direction='out'/>"
    "        </method>"
    "    </interface>"
    "</node>";

const char *GATT_FLAGS_NONE[1] = {NULL}; // NO FLAGS
const char *GATT_FLAGS_READ[2] = {"read", NULL};
const char *GATT_FLAGS_READ_NOTIFY[3] = {"read", "notify", NULL};
const char *GATT_FLAGS_WRITE_WITH_OUT_RESPONSE[2] = {"write-without-response", NULL};
const char *GATT_FLAGS_READ_WRITE[4] = {"read", "write", "write-without-response", NULL};



bluez_gatt_dbus_info *new_dbus_info(bluez_gatt_dbus_info *info);
bluez_gatt_notify_info *new_hid_report(bluez_gatt_notify_info *report);

bluez_gatt_descriptor **new_bluez_gatt_descriptors(bluez_gatt_dbus_info *info);
bluez_gatt_characteristic *new_bluez_gatt_characteristic(bluez_gatt_dbus_info *info);

bluez_gatt_service *new_service_hid(const char *path, const hid_device_t *device,const hid_device_t *last_device, GDBusConnection *connection);
bluez_gatt_service *new_service_battery(const char *path, BatteryReport_t *battery, BatteryReport_t *last_battery, GDBusConnection *connection);
bluez_gatt_service *new_service_info(const char *path, const vbluez_service_info_t *service_info);
bluez_gatt_application *new_application(const char *path, const hid_device_t *device,const hid_device_t *last_device, const vbluez_service_info_t *service_info, GDBusConnection *connection);

void delete_info(bluez_gatt_dbus_info *info);
void delete_hid_report(bluez_gatt_notify_info *report);
void delete_descriptor(bluez_gatt_descriptor *node);
void delete_characteristic(bluez_gatt_characteristic *node);
void delete_service(bluez_gatt_service *node);
void delete_application(bluez_gatt_application *node);


bluez_gatt_dbus_info *new_dbus_info(bluez_gatt_dbus_info *info)
{
    if (info == NULL)
        return NULL;
    bluez_gatt_dbus_info *ptr = g_new0(bluez_gatt_dbus_info, 1);
    memcpy(ptr, info, sizeof(bluez_gatt_dbus_info));
    return ptr;
}

bluez_gatt_notify_info *new_hid_report(bluez_gatt_notify_info *report)
{
    bluez_gatt_notify_info *ptr = g_new0(bluez_gatt_notify_info, 1);
    memcpy(ptr, report, sizeof(bluez_gatt_notify_info));
    ptr->last_send_time = g_get_monotonic_time() / 1000;
    return ptr;
}

bluez_gatt_descriptor **new_bluez_gatt_descriptors(bluez_gatt_dbus_info *info)
{
    bluez_gatt_descriptor **descriptors = g_new0(bluez_gatt_descriptor *, 1);
    bluez_gatt_descriptor *ptr = g_new0(bluez_gatt_descriptor, 1);
    descriptors[0] = ptr;
    ptr->info = new_dbus_info(info);
    ptr->info->on_method = on_read_value;
    ptr->info->on_method_data = ptr->info;
    return descriptors;
}

bluez_gatt_characteristic *new_bluez_gatt_characteristic(bluez_gatt_dbus_info *info)
{
    bluez_gatt_characteristic *ptr = g_new0(bluez_gatt_characteristic, 1);
    ptr->info = new_dbus_info(info);
    return ptr;
}

bluez_gatt_service *new_service_hid(const char *path, const hid_device_t *device, const hid_device_t *last_device, GDBusConnection *connection)
{

    bluez_gatt_service *service = g_new0(bluez_gatt_service, 1);
    bluez_gatt_characteristic *characteristic;
    const char *service_path = "service0";

    service->info = new_dbus_info(&(bluez_gatt_dbus_info){
        .uuid = GATT_SERVICE_HID_UUID,
        .path = g_strdup_printf("%s/%s", path, service_path), //"/com/steamdeck/btplus/service0",
        .bluez_interface = ORG_BLUEZ_GATT_SERVICE_1,
        .xml = BLUEZ_GATT_HID_SERVICE_XML,
        .bluez_object = 0,
        .dbus_properties = 0,
        .data = NULL,
        .data_size = NULL,
        .on_method = NULL,
        .on_method_data = NULL
    });

    service->characteristics_size = 10;
    service->characteristics = g_new0(bluez_gatt_characteristic *, service->characteristics_size);

    // service0/char0
    {
        service->characteristics[0] = new_bluez_gatt_characteristic(&((bluez_gatt_dbus_info){
            .path = (const char *)g_strdup_printf("%s/%s/char0", path, service_path), //"/com/steamdeck/btplus/service0/char0"
            .uuid = GATT_CHAR_HID_INFORMATION_UUID,
            .flags = GATT_FLAGS_READ,
            .xml = BLUEZ_GATT_REGISTER_READ_CHARACTERISTIC,
            .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_INFO,
            .data_size = &HID_INFO_SIZE,
            .on_method = on_read_value,
            .on_method_data = NULL,
        }));
        service->characteristics[0]->info->on_method_data = service->characteristics[0]->info;
    }

    // service0/char1
    {
        service->characteristics[1] = new_bluez_gatt_characteristic(&((bluez_gatt_dbus_info){
            .path = g_strdup_printf("%s/%s/char1", path, service_path), //"/com/steamdeck/btplus/service0/char1",
            .uuid = GATT_CHAR_REPORT_MAP_UUID,
            .flags = GATT_FLAGS_READ,
            .xml = BLUEZ_GATT_REGISTER_READ_CHARACTERISTIC,
            .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_PROFILE_MAP,
            .data_size = &HID_PROFILE_MAP_SIZE,
            .on_method = on_read_value,
            .on_method_data = NULL,
        }));
        service->characteristics[1]->info->on_method_data = service->characteristics[1]->info;
    }
    // service0/char2
    {
        service->characteristics[2] = new_bluez_gatt_characteristic(&((bluez_gatt_dbus_info){
            .path = g_strdup_printf("%s/%s/char2", path, service_path), //"/com/steamdeck/btplus/service0/char2",
            .uuid = GATT_CHAR_HID_CONTROL_POINT_UUID,
            .flags = GATT_FLAGS_WRITE_WITH_OUT_RESPONSE,
            .xml = BLUEZ_GATT_REGISTER_WRITE_CHARACTERISTIC,
            .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = on_write_value,
            .data_size = NULL
        }));
        service->characteristics[2]->info->on_method_data = service->characteristics[2]->info;
    }
    // service0/char3
    {
        service->characteristics[3] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char3", path, service_path), //"/com/steamdeck/btplus/service0/char3",
                .uuid = GATT_CHAR_REPORT_UUID,
                .flags = GATT_FLAGS_READ_NOTIFY,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
            }));
        characteristic = service->characteristics[3];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .uuid = GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
            .path = g_strdup_printf("%s/%s/char3/desc0", path, service_path), //"/com/steamdeck/btplus/service0/char3/desc0",
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_GAMEPAD,
            .data_size = &HID_REPORT_GAMEPAD_SIZE}));
        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = device->gamepad,
                .last_sent_report = last_device->gamepad,
                .report_rate = 1,
                .report_size = sizeof(GamepadReport_t),
                .path = characteristic->info->path,
                .connection = connection}));
        characteristic->info->on_method = on_notification;
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    // service0/char4
    {
        service->characteristics[4] = new_bluez_gatt_characteristic(&((bluez_gatt_dbus_info){
            .path = g_strdup_printf("%s/%s/char4", path, service_path), //"/com/steamdeck/btplus/service0/char4",
            .uuid = GATT_CHAR_REPORT_UUID,
            .flags = GATT_FLAGS_READ_NOTIFY,
            .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
            .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
            .bluez_object = 0,
            .dbus_properties = 0,
        }));
        characteristic = service->characteristics[4];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .uuid = GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
            .path = g_strdup_printf("%s/%s/char4/desc0", path, service_path), // "/com/steamdeck/btplus/service0/char4/desc0",
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_RUMBLE_IN,
            .data_size = &HID_REPORT_RUMBLE_IN_SIZE}));
        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = device->haptic,
                .last_sent_report = last_device->haptic,
                .report_rate = 100,
                .report_size = sizeof(HapticOutputReport_t),
                .path = characteristic->info->path,
                .connection = connection}));
        characteristic->info->on_method = on_notification;
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    // service0/char5
    {
        service->characteristics[5] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char5", path, service_path), // "/com/steamdeck/btplus/service0/char5",
                .uuid = GATT_CHAR_REPORT_UUID,
                .flags = GATT_FLAGS_READ_NOTIFY,
                .xml = BLUEZ_GATT_REGISTER_WRITE_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
            }));
        characteristic = service->characteristics[5];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .uuid = GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
            .path = g_strdup_printf("%s/%s/char5/desc0", path, service_path), // "/com/steamdeck/btplus/service0/char5/desc0",
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_RUMBLE_OUT,
            .data_size = &HID_REPORT_RUMBLE_OUT_SIZE}));
        
        
        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = device->haptic,
                .last_sent_report = last_device->haptic,
                .report_rate = 100,
                .report_size = sizeof(HapticOutputReport_t),
                .path = characteristic->info->path,
                .connection = connection}));
        
        
        characteristic->info->on_method = on_rumble; 
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    // service0/char6
    {
        service->characteristics[6] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char6", path, service_path), //"/com/steamdeck/btplus/service0/char6",
                .uuid = GATT_CHAR_REPORT_UUID,
                .flags = GATT_FLAGS_READ_NOTIFY,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
            }));

        characteristic = service->characteristics[6];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .uuid = GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
            .path = g_strdup_printf("%s/%s/char6/desc0", path, service_path), //"/com/steamdeck/btplus/service0/char6/desc0",
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_BATTERY,
            .data_size = &HID_REPORT_BATTERY_SIZE}));
        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = device->battery,
                .last_sent_report = last_device->battery,
                .report_size = sizeof(BatteryReport_t),
                .report_rate = 1000,
                .path = characteristic->info->path,
                .connection = connection}));
        characteristic->info->on_method = on_notification;
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    // service0/char7
    {
        service->characteristics[7] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char7", path, service_path), //"/com/steamdeck/btplus/service0/char7",
                .uuid = GATT_CHAR_REPORT_UUID,
                .flags = GATT_FLAGS_READ_NOTIFY,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
            }));
        characteristic = service->characteristics[7];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .path = g_strdup_printf("%s/%s/char7/desc0", path, service_path), //"/com/steamdeck/btplus/service0/char7/desc0",
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .uuid = GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
            .flags = GATT_FLAGS_READ_NOTIFY,
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_KEYBOARD,
            .data_size = &HID_REPORT_KEYBOARD_SIZE}));
        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = device->keyboard,
                .last_sent_report = last_device->keyboard,
                .report_size = sizeof(KeyboardReport_t),
                .report_rate = 10,
                .path = characteristic->info->path,
                .connection = connection}));
        characteristic->info->on_method = on_notification;
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    // service0/char8
    {
        service->characteristics[8] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char8", path, service_path), //"/com/steamdeck/btplus/service0/char8",
                .uuid = GATT_CHAR_REPORT_UUID,
                .flags = GATT_FLAGS_READ_NOTIFY,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
            }));
        characteristic = service->characteristics[8];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .uuid = GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .path = g_strdup_printf("%s/%s/char8/desc0", path, service_path), //"/com/steamdeck/btplus/service0/char8/desc0",
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_MOUSE,
            .data_size = &HID_REPORT_MOUSE_SIZE}));

        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = device->mouse,
                .last_sent_report = last_device->mouse,
                .report_size = sizeof(MouseReport_t),
                .report_rate = 0,
                .path = characteristic->info->path,
                .connection = connection}));
        characteristic->info->on_method = on_notification;
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    // service0/char9
    {
        service->characteristics[9] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char9", path, service_path), //"/com/steamdeck/btplus/service0/char9",
                .uuid = GATT_CHAR_REPORT_UUID,
                .flags = GATT_FLAGS_READ_NOTIFY,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
            }));
        characteristic = service->characteristics[9];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .uuid = GATT_DESCRIPTOR_REPORT_REFERENCE_UUID,
            .path = g_strdup_printf("%s/%s/char9/desc0", path, service_path), //"/com/steamdeck/btplus/service0/char9/desc0",
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_CONSUMER_CONTROL,
            .data_size = &HID_REPORT_CONSUMER_CONTROL_SIZE}));
        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = device->consumer,
                .last_sent_report = last_device->consumer,
                .report_size = sizeof(ConsumerReport_t),
                .report_rate = 10,
                .path = characteristic->info->path,
                .connection = connection}));
        characteristic->info->on_method = on_notification;
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    return service;
}

bluez_gatt_service *new_service_battery(const char *path, BatteryReport_t *battery, BatteryReport_t *last_battery, GDBusConnection *connection)
{
    bluez_gatt_service *service = g_new0(bluez_gatt_service, 1);
    bluez_gatt_characteristic *characteristic;
    const char *service_path = "service1";

    service->info = new_dbus_info(&(bluez_gatt_dbus_info){
        .uuid = GATT_SERVICE_BATTERY_SERVICE_UUID,
        .path = g_strdup_printf("%s/%s", path, service_path),
        .bluez_interface = ORG_BLUEZ_GATT_SERVICE_1,
        .xml = BLUEZ_GATT_BATTERY_SERVICE_XML,
        .bluez_object = 0,
        .dbus_properties = 0,
        .data = NULL,
        .data_size = NULL});

    service->characteristics_size = 1;
    service->characteristics = g_new0(bluez_gatt_characteristic *, service->characteristics_size);

    {
        service->characteristics[0] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char0", path, service_path), //"/com/steamdeck/btplus/service0/char3",
                .uuid = GATT_POWER_LEVEL,
                .flags = GATT_FLAGS_READ_NOTIFY,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
            }));
        characteristic = service->characteristics[0];
        characteristic->descriptors_size = 1;
        characteristic->descriptors = new_bluez_gatt_descriptors(&((bluez_gatt_dbus_info){
            .uuid = GATT_DESCRIPTOR_USER_DESCRIPTION,
            .path = g_strdup_printf("%s/%s/char1/desc0", path, service_path), //"/com/steamdeck/btplus/service0/char3/desc0",
            .xml = BLUEZ_GATT_REGISTER_READ_DESCRIPTOR,
            .bluez_interface = ORG_BLUEZ_GATT_DESCRIPTOR_1,
            .bluez_object = 0,
            .dbus_properties = 0,
            .data = HID_REPORT_BATTERY,
            .data_size = &HID_REPORT_BATTERY_SIZE}));
        characteristic->hid_report = new_hid_report(
            &((bluez_gatt_notify_info){
                .report = battery,
                .report_size = sizeof(BatteryReport_t),
                .report_rate = 1000,
                .last_sent_report = last_battery,
                .path = characteristic->info->path,
                .connection = connection}));
        characteristic->info->on_method = on_notification;
        characteristic->info->on_method_data = characteristic->hid_report;
    }
    return service;
}

bluez_gatt_service *new_service_info(const char *path, const vbluez_service_info_t *service_info)
{

    bluez_gatt_service *service = g_new0(bluez_gatt_service, 1);
    const char *service_path = "service2";

    service->info = new_dbus_info(&(bluez_gatt_dbus_info){
        .uuid = GATT_SERVICE_DEVICE_INFORMATION_UUID,
        .path = g_strdup_printf("%s/%s", path, service_path),
        .bluez_interface = ORG_BLUEZ_GATT_SERVICE_1,
        .xml = BLUEZ_GATT_DEVICE_INFORMATION_SERVICE_XML,
        .bluez_object = 0,
        .dbus_properties = 0});

    service->characteristics_size = 3;
    service->characteristics = g_new0(bluez_gatt_characteristic *, service->characteristics_size);

    {
        service->characteristics[0] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char0", path, service_path),
                .uuid = GATT_CHAR_MANUFACTURER_NAME_UUID,
                .flags = GATT_FLAGS_READ,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
                .service = service_info}));
    }
    {
        service->characteristics[1] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char1", path, service_path),
                .uuid = GATT_CHAR_MODEL_NUMBER_UUID,
                .flags = GATT_FLAGS_READ,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .bluez_object = 0,
                .dbus_properties = 0,
                .service = service_info}));
    }
    {
        service->characteristics[2] = new_bluez_gatt_characteristic(
            &((bluez_gatt_dbus_info){
                .path = g_strdup_printf("%s/%s/char2", path, service_path),
                .uuid = GATT_CHAR_PNP_ID_UUID,
                .flags = GATT_FLAGS_READ,
                .bluez_interface = ORG_BLUEZ_GATT_CHARACTERISTIC_1,
                .xml = BLUEZ_GATT_REGISTER_NOTIFY_CHARACTERISTIC,
                .bluez_object = 0,
                .dbus_properties = 0,
                .service = service_info,
                .data = HID_PNP_ID,
                .data_size = &HID_PNP_ID_SIZE
            }));
    }
    return service;
}

bluez_gatt_application *new_application(const char *path, const hid_device_t *device, const hid_device_t *last_device, const vbluez_service_info_t *service_info, GDBusConnection *connection)
{
    bluez_gatt_application *application = g_new0(bluez_gatt_application, 1);

    // const char * path = "/com/steamdeck/btplus";
    application->info = new_dbus_info(&(bluez_gatt_dbus_info){
        .path = g_strdup_printf("%s", path),
        .bluez_interface= NULL,
        .xml = OBJECT_MANAGER_XML,

    });
    g_debug("New application\n");
    application->services_size = 3;
    application->services = g_new0(bluez_gatt_service *, application->services_size);
    g_debug("\tService[0]\n");
    application->services[0] = new_service_hid(path, device, last_device, connection);
    g_debug("\tService[1]\n");
    application->services[1] = new_service_battery(path, device->battery, last_device->battery, connection);
    g_debug("\tService[2]\n");
    application->services[2] = new_service_info(path, service_info);
    g_debug("\tCompleted\n");
    return application;
}

void init_config(bluez_gatt *config, const char *path, const hid_device_t *device, const hid_device_t *last_device, const vbluez_service_info_t *service_info, GDBusConnection *connection)
{
    g_debug("⚪ Init config\n");
    config->connection =  connection;
    config->application = new_application(path, device, last_device, service_info, connection);
    g_print("🟢 Completed Init config\n");
}

void delete_info(bluez_gatt_dbus_info *info)
{
    g_debug("delete_info\n");
    if (info == NULL)
        return;
    g_free((char *)info->path); // Free the string first
    g_clear_pointer(&info, g_free);
}

void delete_hid_report(bluez_gatt_notify_info *report){
    g_debug("delete_hid_report\n");
    

    if (report == NULL)
        return;
    g_clear_pointer(&report, g_free);
}

void delete_descriptor(bluez_gatt_descriptor *node)
{
    g_debug("delete_descriptor\n");
    if (node == NULL)
        return;
    delete_info(node->info);
    g_clear_pointer(&node, g_free);
}

void delete_characteristic(bluez_gatt_characteristic *node)
{
    g_debug("delete_characteristic\n");
    if (node == NULL)
        return;
    delete_info(node->info);
    delete_hid_report(node->hid_report);
    for (size_t i = 0; i < node->descriptors_size; i++)
    {
        delete_descriptor(node->descriptors[i]);
    }
    g_free(node->descriptors);
    g_clear_pointer(&node, g_free);
}

void delete_service(bluez_gatt_service *node)
{
    g_debug("delete_service\n");
    if (node == NULL)
        return;
    delete_info(node->info);

    for (size_t i = 0; i < node->characteristics_size; i++)
    {
        delete_characteristic(node->characteristics[i]);
    }
    g_free(node->characteristics);
    g_clear_pointer(&node, g_free);
}

void delete_application(bluez_gatt_application *node)
{
    g_debug("delete_application\n");
    if (node == NULL)
        return;
    delete_info(node->info);
    for (size_t i = 0; i < node->services_size; i++)
    {
        delete_service(node->services[i]);
    }
    g_free(node->services);
    g_clear_pointer(&node, g_free);
}

void delete_config(bluez_gatt *config)
{
    g_debug("delete_config\n");
    if (config == NULL)
        return;
    delete_application(config->application);
    if (config->dbus_objects != NULL){
        g_variant_unref(config->dbus_objects);
    }
}
