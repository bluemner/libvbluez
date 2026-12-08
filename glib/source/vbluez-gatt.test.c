#include <stdbool.h>
#include <stdio.h>
#include <signal.h>
#include <assert.h>
#include <string.h>
#include <wchar.h>
#include <locale.h>

#include "vbluez.h"
#include "vbluez-gatt.h"
#include "vbluez-hid.h"
#include "vbluez-gatt.register.h"
#include "vbluez-gatt.setup.h"


#define STREQUALS(s1, s2) (strcmp((s1), (s2)) == 0)
#ifdef NDEBUG
#define f_assert(cond, ...) ((void)0)
#else
#define f_assert(cond, ...)                                                \
    do                                                                     \
    {                                                                      \
        if (!(cond))                                                       \
        {                                                                  \
            fprintf(stderr, "Assertion failed: %s\nMessage: ", #cond);     \
            fprintf(stderr, __VA_ARGS__);                                  \
            fprintf(stderr, "\nFile: %s, Line: %d\n", __FILE__, __LINE__); \
            abort();                                                       \
        }                                                                  \
    } while (0)
#endif

void unpack(GVariant *value, const char *spacer, const char *format, void *out)
{
    assert(value != NULL && "Search Failed");
    printf("%s  └─ Variant Type: %s\n", spacer, g_variant_get_type_string(value));
    g_variant_get(value, format, out); // Get the string from the inner variant
    value = NULL;
}

typedef const gchar **(*Operation)(GVariant *value, gsize *length);

void variant_vector(GVariant *value, const char *spacer, const char *name, Operation fn)
{
    gsize length;
    // g_variant_get_strv returns a NULL-terminated array of strings
    // These strings are borrowed from the GVariant; do NOT free them individually.
    const gchar **flags = fn(value, &length);
    for (gsize i = 0; i < length; i++)
    {
        const wchar_t *x = (length - 1 == i) ? L"└─ " : L"├─ ";
        printf("%s   %ls", spacer, x);
        printf("%s[%lu]: %s\n", name, i, flags[i]);
    }
    // You must free the array container itself, but NOT the strings inside.
    g_free(flags);
}

static const char *SERVICES_UID[] = {GATT_SERVICE_HID_UUID, GATT_SERVICE_BATTERY_SERVICE_UUID, GATT_SERVICE_DEVICE_INFORMATION_UUID};

void test_search_service(bluez_gatt *config, const size_t service_id)
{

    bluez_gatt_service *service = config->application->services[service_id];
    printf("┬\n");
    printf("├ Search %s\n", service->info->path);
    printf("├ UUID\n");
    GVariant *value = search_dbus_object(
        config->dbus_objects,
        service->info->path,
        ORG_BLUEZ_GATT_SERVICE_1,
        "UUID");
    const char *str;
    unpack(value, "│", "&s", &str);
    f_assert(STREQUALS(str, SERVICES_UID[service_id]), "\n\tFailed: Check UUID \n\texpected: %s\n\tactual %s", SERVICES_UID[service_id], str);

    printf("├ Primary\n");
    value = search_dbus_object(
        config->dbus_objects,
        service->info->path,
        ORG_BLUEZ_GATT_SERVICE_1,
        "Primary");
    bool b;
    unpack(value, "│", "b", &b);
    assert(b && "\tFailed: Primary");

    printf("└ Characteristics\n");
    value = search_dbus_object(
        config->dbus_objects,
        service->info->path,
        ORG_BLUEZ_GATT_SERVICE_1,
        "Characteristics");

    variant_vector(value, "", "Characteristics", g_variant_get_objv);

    printf("✔️  Passed Service\n");
}

void test_search_char(bluez_gatt *config, const size_t service_id, const size_t char_id)
{

    bluez_gatt_characteristic *characteristic = config->application->services[service_id]->characteristics[char_id];
    printf("┬\n");
    printf("├ Search %s\n", characteristic->info->path);
    printf("├ UUID\n");
    GVariant *value = search_dbus_object(
        config->dbus_objects,
        characteristic->info->path,
        ORG_BLUEZ_GATT_CHARACTERISTIC_1,
        "UUID");
    const char *str;
    unpack(value, "│", "&s", &str);
    assert(STREQUALS(str, characteristic->info->uuid) && "\tFailed: Check UUID");

    printf("├ Service\n");
    value = search_dbus_object(
        config->dbus_objects,
        characteristic->info->path,
        ORG_BLUEZ_GATT_CHARACTERISTIC_1,
        "Service");
    unpack(value, "│", "o", &str);
    assert(STREQUALS(str, config->application->services[service_id]->info->path) && "\tFailed: Check Service");

    printf("├ Flags\n");
    value = search_dbus_object(
        config->dbus_objects,
        characteristic->info->path,
        ORG_BLUEZ_GATT_CHARACTERISTIC_1,
        "Flags");

    variant_vector(value, "│", "Flags", g_variant_get_strv);

    printf("└ Descriptors\n");
    value = search_dbus_object(
        config->dbus_objects,
        characteristic->info->path,
        ORG_BLUEZ_GATT_CHARACTERISTIC_1,
        "Descriptors");

    variant_vector(value, "", "Descriptors", g_variant_get_objv);
    printf("✔️  Passed Char\n");
}

void unref_variant_tree_recursive(GVariant *value) {
    if (value == NULL) return;
    if (g_variant_is_container(value)) {
        GVariantIter iter;
        GVariant *child;
        g_variant_iter_init(&iter, value);
        while ((child = g_variant_iter_next_value(&iter))) {
            unref_variant_tree_recursive(child);
        }
    }
    if(g_variant_is_floating(value))
    g_print("Unref %s %d\n", g_variant_get_type_string(value), g_variant_is_floating(value));
}


int main(int argc, char *argv[])
{
    setlocale(LC_ALL, "");
    bluez_gatt config;
    hid_device_t *device = new_hid_device();
    hid_device_t *last_device = new_hid_device();
    vbluez_service_info_t service_info;
    
    init_config(&config, "/com/bluetooth/test", device, last_device, &service_info, NULL);

    config.dbus_objects = create_managed_objects(&config);

    g_print("Type: %s\n", g_variant_get_type_string(config.dbus_objects));

    gchar *str = g_variant_print(config.dbus_objects, FALSE);
    g_print("Data: %s\n\n", str);
    g_free(str);
    printf("🧪 Testing\n");

    for (int service_id = 0; service_id < config.application->services_size; service_id++)
    {
        test_search_service(&config, service_id);
        for (int characteristic_id = 0; characteristic_id < config.application->services[service_id]->characteristics_size; characteristic_id++)
        {
            test_search_char(&config, service_id, characteristic_id);
        }
    }

    printf("size of hid: %ld - %ld - %ld\n", sizeof(HID_PROFILE_MAP), sizeof(HID_PROFILE_MAP) / sizeof(uint8_t), HID_PROFILE_MAP_SIZE);
     
    g_print("Delete config\n");
    delete_config(&config);
    delete_hid_device(device);
    delete_hid_device(last_device);
    printf("✔️  Passed Test ✔️ \n");
    return 0;
}
