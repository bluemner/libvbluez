#include "vbluez-commands.h"
#include "macros.h"
#include <ctype.h>
#include <sys/random.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <poll.h>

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

int vbluez_macaddress_locally_administered_address(mac_t mac)
{
    if (getrandom(mac, MAC_T_SIZE, 0) != MAC_T_SIZE) {
        return -errno;
    }
    // Modify the first octet to ensure it is an LAA and Unicast
    // Set bit 1 (U/L bit) to 1: mac[0] | 0x02
    // Clear bit 0 (I/G bit) to 0: mac[0] & 0xFE
    mac[5] = (mac[5] | 0x02) & 0xFE;
    return 0;
}

bool vbluez_macaddress_valid_locally_administered_address(const mac_t mac)
{
    // Mask 0x02 (binary 00000010) checks the Locally Administered Address (LAA) bit.
    // Mask 0x01 (binary 00000001) checks the Multicast bit.
    bool is_local = (mac[5] & 0x02) != 0;
    bool is_unicast = (mac[5] & 0x01) == 0;
    return is_local && is_unicast;
}

bool vbluez_is_valid_macaddress(const macaddress_t macaddress ) {
    if (macaddress == nullptr) {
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
   // BlueZ stores MAC addresses in reverse order (Little Endian).
   int parsed = snprintf(macaddress,
             MAC_ADDRESS_SIZE +1,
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
        log_error("Error device_id %d should be grater than 1 \n", device_id);
        return false;
    }

    // Fetch the device information using libbluetooth
    if (hci_devinfo(device_id, &di) < 0) {
        // Device doesn't exist or cannot be accessed
        return false; 
    }

    // Return true if the HCI_UP bit flag is active
    return hci_test_bit(HCI_UP, &di.flags);
}

int vbluez_parse_bluetooth_id(const char *interface) {
    if (interface == nullptr) {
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
        log_error("Error interface %s\n", interface);
        return device_id;
    }
    return vbluez_is_bluetooth_online(device_id)? 0 : 1;
}



/* Kernel Bluetooth MGMT protocol constants (from Linux net/bluetooth/mgmt.h) */
#define MGMT_OP_SET_POWERED         0x0005
#define MGMT_OP_SET_STATIC_ADDRESS  0x0029
#define MGMT_OP_SET_PUBLIC_ADDRESS  0x0039

#define MGMT_EV_CMD_COMPLETE        0x0001
#define MGMT_EV_CMD_STATUS          0x0002

#pragma pack(push, 1)
struct mgmt_hdr {
    uint16_t opcode;
    uint16_t index;
    uint16_t len;
};

struct mgmt_ev_cmd_complete {
    uint16_t opcode;
    uint8_t  status;
    uint8_t  data[];
};

struct mgmt_ev_cmd_status {
    uint16_t opcode;
    uint8_t  status;
};
#pragma pack(pop)

/* Opens a raw Bluetooth kernel MGMT control socket */
static int open_mgmt_socket(void)
{
    int fd = socket(PF_BLUETOOTH, SOCK_RAW | SOCK_CLOEXEC, BTPROTO_HCI);
    if (fd < 0) {
        perror("socket(BTPROTO_HCI)");
        return -errno;
    }

    struct sockaddr_hci addr = {
        .hci_family  = AF_BLUETOOTH,
        .hci_dev     = HCI_DEV_NONE,
        .hci_channel = HCI_CHANNEL_CONTROL,
    };

    if (bind(fd, (struct sockaddr *)&addr, sizeof(addr)) < 0) {
        int err = -errno;
        perror("bind(HCI_CHANNEL_CONTROL)");
        close(fd);
        return err;
    }

    return fd;
}


#define MGMT_CMD_TIMEOUT_MS 3000

/* Sends a synchronous MGMT command and waits for its Command Complete/Status event */
static int send_mgmt_command(int fd, uint16_t opcode, uint16_t index, const void *param, uint16_t param_len)
{
    uint8_t buf[512];
    if (sizeof(struct mgmt_hdr) + param_len > sizeof(buf)) {
        return -EMSGSIZE;
    }

    struct mgmt_hdr *hdr = (struct mgmt_hdr *)buf;
    hdr->opcode = htobs(opcode);
    hdr->index  = htobs(index);
    hdr->len    = htobs(param_len);

    if (param && param_len > 0) {
        memcpy(buf + sizeof(struct mgmt_hdr), param, param_len);
    }

    size_t total_len = sizeof(struct mgmt_hdr) + param_len;
    if (write(fd, buf, total_len) != (ssize_t)total_len) {
        return -errno;
    }

    uint64_t deadline = get_monotonic_time_ms() + MGMT_CMD_TIMEOUT_MS;

    /* Read events until we receive the completion/status for our opcode */
    while (1) {
        uint64_t now = get_monotonic_time_ms();
        if (now >= deadline) {
            return -ETIMEDOUT;
        }

        struct pollfd pfd = {
            .fd     = fd,
            .events = POLLIN,
        };

        int remaining_ms = (int)(deadline - now);
        int pr = poll(&pfd, 1, remaining_ms);
        if (pr < 0) {
            if (errno == EINTR) continue;
            return -errno;
        }
        if (pr == 0) {
            return -ETIMEDOUT;
        }
        if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            return -EIO;
        }

        ssize_t n = read(fd, buf, sizeof(buf));
        if (n < 0) {
            if (errno == EINTR) continue;
            return -errno;
        }
        if (n < (ssize_t)sizeof(struct mgmt_hdr)) {
            continue;
        }

        struct mgmt_hdr *ev_hdr = (struct mgmt_hdr *)buf;
        uint16_t ev_code  = btohs(ev_hdr->opcode);
        uint16_t ev_index = btohs(ev_hdr->index);

        if (ev_index != index) continue;

        if (ev_code == MGMT_EV_CMD_COMPLETE && n >= (ssize_t)(sizeof(struct mgmt_hdr) + sizeof(struct mgmt_ev_cmd_complete))) {
            struct mgmt_ev_cmd_complete *cc = (struct mgmt_ev_cmd_complete *)(buf + sizeof(struct mgmt_hdr));
            if (btohs(cc->opcode) == opcode) {
                return (cc->status == 0) ? 0 : -EIO; // Non-zero is MGMT_STATUS_* error code
            }
        } else if (ev_code == MGMT_EV_CMD_STATUS && n >= (ssize_t)(sizeof(struct mgmt_hdr) + sizeof(struct mgmt_ev_cmd_status))) {
            struct mgmt_ev_cmd_status *cs = (struct mgmt_ev_cmd_status *)(buf + sizeof(struct mgmt_hdr));
            if (btohs(cs->opcode) == opcode) {
                return (cs->status == 0) ? 0 : -EIO;
            }
        }
    }
}

static int mgmt_set_powered(int mgmt_fd, uint16_t dev_id, bool powered)
{
    uint8_t val = powered ? 1 : 0;
    return send_mgmt_command(mgmt_fd, MGMT_OP_SET_POWERED, dev_id, &val, sizeof(val));
}

int vbluez_power_off(const char *interface)
{
    int dev_id = vbluez_parse_bluetooth_id(interface);
    if (dev_id < 0) return -EINVAL;

    int fd = open_mgmt_socket();
    if (fd < 0) return fd;

    int r = mgmt_set_powered(fd, (uint16_t)dev_id, false);
    close(fd);
    return r;
}

int vbluez_power_on(const char *interface)
{
    int dev_id = vbluez_parse_bluetooth_id(interface);
    if (dev_id < 0) return -EINVAL;

    int fd = open_mgmt_socket();
    if (fd < 0) return fd;

    int r = mgmt_set_powered(fd, (uint16_t)dev_id, true);
    close(fd);
    return r;
}

int vbluez_change_macaddress(const char *interface, const macaddress_t macaddress)
{
    int dev_id = vbluez_parse_bluetooth_id(interface);
    if (dev_id < 0) {
        log_error("Error invalid interface %s\n", interface);
        return -EINVAL;
    }

    bdaddr_t bdaddr;
    if (str2ba(macaddress, &bdaddr) < 0) {
        log_error( "Error invalid MAC address %s\n", macaddress);
        return -EINVAL;
    }

    int fd = open_mgmt_socket();
    if (fd < 0) return fd;

    int r = 0;
    bool was_online = vbluez_is_bluetooth_online(dev_id);

    if (was_online) {
        r = mgmt_set_powered(fd, (uint16_t)dev_id, false);
        if (r < 0) {
            log_error("Failed to power off %s: %s\n", interface, strerror(-r));
            goto cleanup;
        }
    }

    /* bdaddr_t is already in little-endian byte order expected by the kernel */
    r = send_mgmt_command(fd, MGMT_OP_SET_PUBLIC_ADDRESS, (uint16_t)dev_id, &bdaddr, sizeof(bdaddr));
    if (r < 0) {
        log_error("Failed to set public address on %s: %s\n", interface, strerror(-r));
    }

    /* Always attempt to restore power if it was previously online */
    if (was_online) {
        int pr = mgmt_set_powered(fd, (uint16_t)dev_id, true);
        if (pr < 0 && r == 0) {
            r = pr;
        }
    }

cleanup:
    close(fd);
    return r;
}

int vbluez_current_mac(mac_t mac)
{
    int dev_id;
    bdaddr_t old_bdaddr;

    
    // 1. Get the ID of the first available Bluetooth adapter (usually hci0)
    dev_id = hci_get_route(nullptr);
    if (dev_id < 0)
    {
        log_error("Error: No Bluetooth adapter found");
        return 1;
    }
    //2. Read the current MAC address into the bdaddr_t struct
    if (hci_devba(dev_id, &old_bdaddr) < 0)
    {
        log_error("Error: Could not read local MAC address");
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
    // dev_id = hci_get_route(nullptr);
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

void vbluez_save_address(const macaddress_t macaddress, const char* filename)
{
    // You can now save 'old_mac_str' to a file or use it to restore later
    _cleanup_(fclose_p) FILE *f = fopen(filename, "w");
    if (f)
    {
        fprintf(f, "%s", macaddress);
        log_info("Old MAC address saved to backup_mac.txt\n");
    }
}