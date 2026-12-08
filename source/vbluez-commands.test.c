/**
 * SPDX-License-Identifier: BSD-3-Clause
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#include <assert.h>
#include <stdbool.h>
#include <string.h>
#include "macros.h"
#include "vbluez-commands.h"


static void test_parse_bluetooth_id(void)
{
    /* Valid interfaces */
    assert(vbluez_parse_bluetooth_id("hci0") == 0);
    assert(vbluez_parse_bluetooth_id("hci1") == 1);
    assert(vbluez_parse_bluetooth_id("hci12") == 12);

    /* Invalid interfaces */
    assert(vbluez_parse_bluetooth_id(nullptr) == -1);
    assert(vbluez_parse_bluetooth_id("eth0") == -2);
    assert(vbluez_parse_bluetooth_id("hci") == -3);
    assert(vbluez_parse_bluetooth_id("hci-1") == -3);
    assert(vbluez_parse_bluetooth_id("hci0a") == -4);
    assert(vbluez_parse_bluetooth_id("hci0 ") == -4);

    log_info("[PASS] test_parse_bluetooth_id\n");
}

static void test_is_valid_macaddress(void)
{
    /* Valid formats (colon and hyphen) */
    assert(vbluez_is_valid_macaddress("02:11:22:33:44:55") == true);
    assert(vbluez_is_valid_macaddress("AA-BB-CC-DD-EE-FF") == true);
    assert(vbluez_is_valid_macaddress("aa:bb:cc:dd:ee:ff") == true);

    /* Invalid formats */
    assert(vbluez_is_valid_macaddress(nullptr) == false);
    assert(vbluez_is_valid_macaddress("") == false);
    assert(vbluez_is_valid_macaddress("02:11:22:33:44") == false);        /* Too short */
    assert(vbluez_is_valid_macaddress("02:11:22:33:44:55:66") == false);  /* Too long */
    assert(vbluez_is_valid_macaddress("02:11-22:33:44:55") == false);     /* Mixed delimiters */
    assert(vbluez_is_valid_macaddress("02.11.22.33.44.55") == false);     /* Unsupported delimiter */
    assert(vbluez_is_valid_macaddress("02:11:22:33:44:ZZ") == false);     /* Non-hex char */

    log_info("[PASS] test_is_valid_macaddress\n");
}

static void test_laa_generation_and_validation(void)
{
    mac_t random_mac;
    for (int i = 0; i < 50; i++) {
        assert(vbluez_macaddress_locally_administered_address(random_mac) == 0);
        /* Bit 1 (0x02) must be 1 (Locally Administered), Bit 0 (0x01) must be 0 (Unicast) */
        assert((random_mac[5] & 0x02) == 0x02);
        assert((random_mac[5] & 0x01) == 0x00);
        assert(vbluez_macaddress_valid_locally_administered_address(random_mac) == true);
    }

    /* Explicit bit checks */
    mac_t universal_unicast = {0x00, 0x11, 0x22, 0x33, 0x44, 0x55};
    assert(vbluez_macaddress_valid_locally_administered_address(universal_unicast) == false);

    mac_t local_multicast = {0x03, 0x11, 0x22, 0x33, 0x44, 0x55};
    assert(vbluez_macaddress_valid_locally_administered_address(local_multicast) == false);

    mac_t local_unicast = {0x06, 0x11, 0x22, 0x33, 0x44, 0x55};
    assert(vbluez_macaddress_valid_locally_administered_address(local_unicast) == true);

    log_info("[PASS] test_laa_generation_and_validation\n");
}

static void test_mac_string_roundtrip(void)
{
    const char *input_str = "02:AA:BB:CC:DD:EE";
    mac_t raw_mac;
    macaddress_t output_str;

    assert(vbluez_generate_mac(input_str, raw_mac) == 0);
    /* Verify BlueZ little-endian storage: last byte of string is at index 0 */
    assert(raw_mac[0] == 0xEE);
    assert(raw_mac[5] == 0x02);

    assert(vbluez_generate_macaddress(raw_mac, output_str) == 0);
    assert(strcmp(input_str, output_str) == 0);

    log_info("[PASS] test_mac_string_roundtrip\n");
}

int main(void)
{
    test_parse_bluetooth_id();
    test_is_valid_macaddress();
    test_laa_generation_and_validation();
    test_mac_string_roundtrip();
    log_info("All command unit tests passed!\n");
    return 0;
}
