#ifndef __LIB_V_BLUEZ_COMMANDS_H__
#define __LIB_V_BLUEZ_COMMANDS_H__

#include <stdbool.h>
#include <bluetooth/bluetooth.h>
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>


// btmgmt -i hci0 power off
// btmgmt -i hci0 public-addr XX:XX:XX:XX:XX:XX
// btmgmt -i hci0 power on

#ifndef MAC_ADDRESS_SIZE
#define MAC_ADDRESS_SIZE 18
#endif
typedef char macaddress_t[MAC_ADDRESS_SIZE]; // macaddress in format XX:XX:XX:XX:XX:XX

#ifndef MAC_ADDRESS_64_SIZE
// macaddress in format XX:XX:XX:FF:FE:XX:XX:XX
#define MAC_ADDRESS_64_SIZE 24
#endif

#ifndef MAC_T_SIZE
#define MAC_T_SIZE 6
#endif

typedef uint8_t mac_t[MAC_T_SIZE]; // Array of mac in Little Endian format


/**
 * Generates a 6-byte Locally Administered Address (LAA).
 * 
 * Valid values where x can be any hex value
 *      x2-xx-xx-xx-xx-xx
 *      x6-xx-xx-xx-xx-xx
 *      xA-xx-xx-xx-xx-xx
 *      xE-xx-xx-xx-xx-xx
 * @param[in] mac Pointer to an array of at least 6 bytes.
 * @return 0 on success 
 */
int vbluez_macaddress_locally_administered_address(mac_t mac);

/**
 * Check if Mac Address is locally administered
 * 
 * @param[in] mac Pointer to an array of at least 6 bytes.
 */
bool vbluez_macaddress_valid_locally_administered_address(const mac_t mac);

/**
 * Validates if a given string is a properly formatted MAC address.
 * Standard formats: "XX:XX:XX:XX:XX:XX" or "XX-XX-XX-XX-XX-XX"
 *
 * @param[in] macaddress The string to validate.
 * @return true if valid, false otherwise.
 */
bool vbluez_is_valid_macaddress(const macaddress_t macaddress );


/**
 * Generate a macaddress string from mac
 * @param[in] mac Pointer to an array of at least 6 bytes.
 * @param[out] macaddress String ac address
 */
int vbluez_generate_macaddress(const mac_t mac, macaddress_t macaddress);

/**
 * Generate a mac_t array form char
 * @param[in] macaddress  String ac address 
 * @param[out] mac Pointer to an array of at least 6 bytes.
 */
int vbluez_generate_mac(const macaddress_t macaddress, mac_t mac);


/**
 * Check if device is online
 * @param[in] device_id number id 
 */
bool vbluez_is_bluetooth_online(const int device_id);

/**
 * Return the `device_id` number from hci### format
 * 
 * @example `hci0` will return `0` 
 * 
 * @param[in] interface name of bluetooth interface to power off should be in format: hci####
 * @returns `N >= 0` Success Device id  `N < 0` is an error state
 */
int vbluez_parse_bluetooth_id(const char *interface);

/**
 * Check if bluetooth interface is online
 * 
 *   This is an alias for calling
 *   ```c
 *      int device_id vbluez_parse_bluetooth_id(interface);
 *      if (device_id < 0) {
 *          fprintf(stderr,"Error interface %s\n", interface);
 *          return device_id;
 *       }
 *       return vbluez_is_bluetooth_online(device_id)? 0 : 1;
 *    ```
 * @param[in] interface name of bluetooth interface to power off should be in format: hci####
 * @return 0 True 1 False  N < 0 Error
 */
int vbluez_interface_is_bluetooth_online(const char *interface);

/**
 * Power off bluetooth interface
 * @param[in] interface name of bluetooth interface to power off
 */
int vbluez_power_off(const char *interface);

/**
 * Power on bluetooth interface
 * @param[in] interface name of bluetooth interface to power on
 */
int vbluez_power_on(const char *interface);

/**
 * Change the macaddress on vbluez
 * 
 * 
 * @param[in] interface name of bluetooth interface to change macaddress
 * @param[in] macaddress that the interface will be change to
 */
int vbluez_change_macaddress(const char *interface, const macaddress_t macaddress);


/** 
 * Get System current MAC Address
 * @param[out] mac address
 */
int vbluez_current_mac(mac_t mac);

/** 
 * Get System current MAC Address
 * @param[out] macaddress
 */
int vbluez_current_macaddress(macaddress_t macaddress);


/**
 * Save current macaddress to file
 * @param[in] macaddress to save to file
 * @param[in] filename name or path of file to save macaddress into
 */
void vbluez_save_address(const macaddress_t macaddress, const char* filename);

#endif