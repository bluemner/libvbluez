/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#include <systemd/sd-bus.h>
#include "vbluez-commands.h"


/**
 * @param[in] bus systemd bus should be already open
 * @param[in] adapter_path /org/bluez/hci###
 * @param[in] timeout_ms timeout ms
 * 
 * @returns 0 on success, negative errno on failure (-ETIMEDOUT).
 */
int vbluez_wait_adapter_ready(sd_bus *bus, const char *adapter_path, int timeout_ms);

/**
 * Waits up to `timeout_ms` for `adapter_path` (e.g., "/org/bluez/hci0")
 * to reach `desired_powered` (true or false) in BlueZ.
 * @param[in] bus systemd bus should be already open
 * @param[in] adapter_path /org/bluez/hci###
 * @param[out] powered bool weather the device is powered or not
 *  @param[in] timeout_ms timeout ms
 * @returns 0 on success, negative errno on failure (-ETIMEDOUT).
 */
int vbluez_wait_adapter_powered(sd_bus *bus, const char *adapter_path, bool powered, uint64_t timeout_ms);

/**
 * change system macaddress
 * 
 * 
 * @brief You can run `btmgmt info` to get all interfaces on system
 * 
 * @param[in] bus systemd bus should be already open
 * @param[in] interface name of interface should be hci#### or bluez adapter path /org/bluez/hci###
 * @param[in] macaddress to value to set on the provided interface
 * 
 * @returns 0 on success, negative errno on failure (-EINVAL).
 */
int vbluez_dbus_set_macaddress(sd_bus *bus, const char *interface, const macaddress_t macaddress);

/**
 * change system macaddress back to default in EPROM
 * 
 * 
 * @brief You can run `btmgmt info` to get all interfaces on system
 * 
 * @param[in] bus systemd bus should be already open
 * @param[in] interface name of interface should be hci#### or bluez adapter path /org/bluez/hci###
 * 
 * @returns 0 on success, negative errno on failure (-EINVAL).
 */
int vbluez_dbus_reset_macaddress(sd_bus *bus, const char *interface);

/**
 * Watch if the vbluez dbus service is online.
 * 
 * @param[in] bus systemd bus should be already open
 * @param[out] slot dbus slot for the bus
 * @param[out] vbluez_is_online bool pointer for updated status
 * 
 * @returns 0 on success, negative errno on failure (-EINVAL).
 */
int vbluez_dbus_watch_service(sd_bus *bus, sd_bus_slot **slot, bool *vbluez_is_online);

/**
 * Generate mac address locally administered address 
 *
 * @param[in] bus systemd bus should be already open
 * @param[out] macaddress to store result in 
 */
int vbluez_dbus_generate_laa_macaddress(sd_bus *bus, macaddress_t macaddress);