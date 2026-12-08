#include "vbluez-commands.h"

inline void vbluez_mac_copy(const mac_t source, mac_t destination){
    for (int i = 0; i < MAC_T_SIZE; i++)
    {
        destination[i] = source[i];
    }
}

inline void vbluez_convert_to_mac_t(const bdaddr_t* source, mac_t destination){
    // BlueZ stores MAC addresses in reverse order (Little Endian).
    // for (int i = 0; i < 6; i++) {
    //     destination[i] = source->b[5 - i];
    // }
    for (int i = 0; i < MAC_T_SIZE; i++)
    {
        destination[i] = source->b[i];
    }
}

void vbluez_macaddress_locally_administered_address(mac_t mac)
{
    // Initialize random seed (do this once in main for better randomness)
    srand(time(NULL));
    // Fill all 6 bytes with random values
    for (int i = 0; i < MAC_T_SIZE; i++)
    {
        mac[i] = rand() % 256;
    }
    // Modify the first octet to ensure it is an LAA and Unicast
    // Set bit 1 (U/L bit) to 1: mac[0] | 0x02
    // Clear bit 0 (I/G bit) to 0: mac[0] & 0xFE
    mac[0] = (mac[0] | 0x02) & 0xFE;
}

bool vbluez_macaddress_valid_locally_administered_address(const mac_t mac)
{
    // Mask 0x02 (binary 00000010) checks the Locally Administered Address (LAA) bit.
    // Mask 0x01 (binary 00000001) checks the Multicast bit.
    bool is_local = (mac[0] & 0x02) != 0;
    bool is_unicast = (mac[0] & 0x01) == 0;
    return is_local && is_unicast;
}

bool vbluez_is_valid_macaddress(const macaddress_t macaddress ) {
    if (macaddress == NULL) {
        fprintf(stderr, "macaddress is null");
        return false;
    }  
    const char null_term = '\0';
    char delimiter = null_term;
    if (macaddress[MAC_ADDRESS_SIZE-1] != null_term){
        fprintf(stderr, "String should be null terminated.");
        return false; 
    }
    for (int i = 0; i < MAC_ADDRESS_SIZE -1; i++) {
        if (macaddress[i] == null_term) {
            fprintf(stderr, "mac address is short char");
            return false; // String is too short
        }

        // Handle delimiter positions: index 2, 5, 8, 11, 14
        if ((i + 1) % 3 == 0) {
            // Establish the delimiter type on the first encounter
            if (delimiter == null_term && (macaddress[i] == ':' || macaddress[i] == '-')) {
                delimiter = macaddress[i];
                continue;
            }
            if (macaddress[i] != delimiter) {
                return false; // Invalid or inconsistent delimiter
            }
            continue;
        } 

        // Handle hexadecimal digit positions
        if (!isxdigit((unsigned char)macaddress[i])) {
            return false; // Not a valid hex character
        }
    }

    return true;
}



int vbluez_generate_macaddress(const mac_t mac, macaddress_t macaddress)
{
//    int parsed = snprintf(macaddress,
//              19,
//              "%02X:%02X:%02X:%02X:%02X:%02X",
//              mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
   // // BlueZ stores MAC addresses in reverse order (Little Endian).
   int parsed = snprintf(macaddress,
             19,
             "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[5], mac[4], mac[3], mac[2], mac[1], mac[0]);


    if (parsed != MAC_ADDRESS_SIZE ){
        return 1;
    }
    return 0;
    //bdaddr_t bdaddr;
    //vbluez_mac_copy(mac, bdaddr.b);
    //return ba2str(&bdaddr, macaddress);
} 

int vbluez_generate_mac(const macaddress_t macaddress, mac_t mac){
   
    // unsigned int temp[6];
    // // Parse the string using the exact format specifiers
    // int parsed = sscanf(macaddress, "%02X:%02X:%02X:%02X:%02X:%02X",
    //                     &temp[0], &temp[1], &temp[2], 
    //                     &temp[3], &temp[4], &temp[5]);
    // if (parsed != MAC_T_SIZE) {
    //     return 1;
    // }

    bdaddr_t temp;
    int result = str2ba(macaddress, &temp);
    if (result){
        return result;
    }
    // for (int i = 0; i < MAC_T_SIZE; i++) {
    //     mac[i] = (uint8_t)temp.b[i];
    // }
    vbluez_convert_to_mac_t(&temp, mac);
    return result;
}

bool vbluez_is_bluetooth_online(const int device_id) {
    struct hci_dev_info di;

    if (device_id < 0){
        fprintf(stderr,"Error device_id %d should be grater than 1 \n", device_id);
        return false;
    }

    // Fetch the device information using lib bluetooth
    if (hci_devinfo(device_id, &di) < 0) {
        // Device doesn't exist or cannot be accessed
        return false; 
    }

    // Return true if the HCI_UP bit flag is active
    return hci_test_bit(HCI_UP, &di.flags);
}

int vbluez_parse_bluetooth_id(const char *interface) {
    if (interface == NULL) {
        return -1;
    }
    if (strncmp(interface, "hci", 3) != 0) {
        return -2;
    }
    if (!isdigit((unsigned char)interface[3])) {
        return -3;
    }

    int parsed_id = -1;
    char extra;
    int items_scanned = sscanf(interface + 3, "%d%c", &parsed_id, &extra);
    if (items_scanned == 1 && parsed_id >= 0) {
        return parsed_id;
    }

    return -4;
}
int vbluez_interface_is_bluetooth_online(const char *interface) {
    int device_id = vbluez_parse_bluetooth_id(interface);
    if (device_id < 0) {
        fprintf(stderr,"Error interface %s\n", interface);
        return device_id;
    }
    return vbluez_is_bluetooth_online(device_id)? 0 : 1;
}


int vbluez_power_off(const char *interface)
{
    char command[100];
    sprintf(command, "sudo btmgmt -i %s power off", interface);
    return system(command);
}

int vbluez_power_on(const char *interface)
{
    char command[100];
    sprintf(command, "sudo btmgmt -i %s power on", interface);
    return system(command);
}

int vbluez_change_macaddress(const char *interface, const macaddress_t macaddress)
{
    char command[100];    
    int device_id;
    device_id = vbluez_parse_bluetooth_id(interface);
    if (device_id < 0) {
        fprintf(stderr,"Error interface %s\n", interface);
        return 1;
    }
    if (vbluez_is_bluetooth_online(device_id)){
        if(vbluez_power_off(interface)){
            fprintf(stderr, "Failed to power off interface %s", interface);
            return 1;
        }
    }
    sprintf(command, "sudo btmgmt -i %s public-addr %s", interface, macaddress);
    log_debug("%s\n", command);
    if(system(command)){
        fprintf(stderr,"Error Changing interface %s\n", interface);
        return 1;
    }
    if (!vbluez_is_bluetooth_online(device_id)){
        vbluez_power_on(interface);
    }
    return 0;
}



int vbluez_current_mac(mac_t mac)
{
    int dev_id;
    bdaddr_t old_bdaddr;

    // 1. Get the ID of the first available Bluetooth adapter (usually hci0)
    dev_id = hci_get_route(NULL);
    if (dev_id < 0)
    {
        perror("Error: No Bluetooth adapter found");
        return 1;
    }
    //2. Read the current MAC address into the bdaddr_t struct
    if (hci_devba(dev_id, &old_bdaddr) < 0)
    {
        perror("Error: Could not read local MAC address");
        return 1;
    }
    // for (int i = 0; i < MAC_T_SIZE; i++)
    // {
    //     mac[i] = old_bdaddr.b[i];
    // }
    vbluez_convert_to_mac_t(&old_bdaddr, mac);
    return 0;
}




int vbluez_current_macaddress(macaddress_t macaddress)
{
    //bdaddr_t old_bdaddr;

    // // 1. Get the ID of the first available Bluetooth adapter (usually hci0)
    // dev_id = hci_get_route(NULL);
    // if (dev_id < 0)
    // {
    //     perror("Error: No Bluetooth adapter found");
    //     return 1;
    // }

    // // 2. Read the current MAC address into the bdaddr_t struct
    // if (hci_devba(dev_id, &old_bdaddr) < 0)
    // {
    //     perror("Error: Could not read local MAC address");
    //     return 1;
    // }
    mac_t mac;
    vbluez_current_mac(mac);

    // 3. Convert the raw bytes to a standard "XX:XX:XX:XX:XX:XX" string
    //ba2str(&old_bdaddr, macaddress);
    vbluez_generate_macaddress(mac, macaddress);
    debug_printf("Current MAC Address: %s\n", macaddress);
    return 0;
}




void vbluez_save_address(macaddress_t macaddress)
{
    // You can now save 'old_mac_str' to a file or use it to restore later
    FILE *f = fopen("backup_mac.txt", "w");
    if (f)
    {
        fprintf(f, "%s", macaddress);
        fclose(f);
        printf("Old MAC address saved to backup_mac.txt\n");
    }
}