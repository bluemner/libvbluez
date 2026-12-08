/**
 * SPDX-License-Identifier: LGPL-2.1-only
 * Copyright (c) 2026 Brandon Bluemner <dev@brandonbluemner.com>
 */
#include "vbluez-commands.h"
#include "macros.h"
#include <ctype.h>
#include <sys/random.h>
#include <errno.h>
#include <stdio.h>
#include <unistd.h>
#include <poll.h>
#include <libgen.h>

#include <systemd/sd-bus.h>
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
#include <sys/stat.h>
#include <dirent.h>


#include <bluetooth/bluetooth.h>
#include <bluetooth/hci.h>
#include <bluetooth/hci_lib.h>


// BlueZ stores MAC addresses in reverse order (Little Endian).
static inline void vbluez_convert_to_mac_t(const bdaddr_t* source, mac_t destination){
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
   // BlueZ stores MAC addresses in reverse order (Little Endian).
   int parsed = snprintf(macaddress,
             MAC_ADDRESS_SIZE,
             "%02X:%02X:%02X:%02X:%02X:%02X",
             mac[5], mac[4], mac[3], mac[2], mac[1], mac[0]);

    if (parsed != MAC_ADDRESS_SIZE-1 ){
        return 1;
    }
    return 0;
}

int vbluez_generate_mac(const macaddress_t macaddress, mac_t mac){

    bdaddr_t temp;
    int result = str2ba(macaddress, &temp);
    if (result){
        return result;
    }
    vbluez_convert_to_mac_t(&temp, mac);
    return result;
}

bool vbluez_is_bluetooth_online(const int device_id) {
    struct hci_dev_info di;

    if (device_id < 0){
        log_error("Error device_id %d\n", device_id);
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



/*
Kernel Bluetooth MGMT protocol constants (from Linux net/bluetooth/mgmt.h)
*/
#define MGMT_OP_SET_POWERED         0x0005
#define MGMT_OP_SET_STATIC_ADDRESS  0x0029
#define MGMT_OP_SET_PUBLIC_ADDRESS  0x0039

#define MGMT_EV_CMD_COMPLETE        0x0001
#define MGMT_EV_CMD_STATUS          0x0002
#define MGMT_EV_INDEX_ADDED         0x0004
#define MGMT_EV_INDEX_REMOVED       0x0005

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

#define MGMT_CMD_TIMEOUT_MS 3000

#ifndef _close_dir_p_
#define _close_dir_p_
DEFINE_FREE_P_FN(DIR, closedir)
#endif

#ifndef PATH_MAX
#define PATH_MAX        4096
#endif
static char bin_folder[PATH_MAX] = VBLUEZ_RUNTIME_DIR;

__attribute__((constructor))
static void init_bin_folder(void)
{
    char exe_path[PATH_MAX];
    ssize_t len = readlink("/proc/self/exe", exe_path, sizeof(exe_path) - 1);
    if (len != -1) {
        exe_path[len] = '\0';
        char *dir = dirname(exe_path);
        strncpy(bin_folder, dir, sizeof(bin_folder) - 1);
        bin_folder[sizeof(bin_folder) - 1] = '\0';
    }
    log_debug("Set debug folder %s\n", bin_folder);
}

/* Sends a synchronous MGMT command and waits for its Command Complete/Status event */
static int send_management_command_command(int fd, uint16_t opcode, uint16_t index, const void *param, uint16_t param_len)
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
    uint64_t deadline = get_monotonic_time_ms() + MGMT_CMD_TIMEOUT_MS;

    /* Write the MGMT command with poll() handling for EAGAIN/EINTR */
    while (1) {
        uint64_t now = get_monotonic_time_ms();
        if (now >= deadline) {
            return -ETIMEDOUT;
        }

        struct pollfd wpfd = {
            .fd     = fd,
            .events = POLLOUT,
        };

        int remaining_ms = (int)(deadline - now);
        int pr = poll(&wpfd, 1, remaining_ms);
        if (pr < 0) {
            if (errno == EINTR) continue;
            return -errno;
        }
        if (pr == 0) {
            return -ETIMEDOUT;
        }
        if (wpfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            return -EIO;
        }

        ssize_t w = write(fd, buf, total_len);
        if (w < 0) {
            if (errno == EINTR || errno == EAGAIN) continue;
            return -errno;
        }
        if (w != (ssize_t)total_len) {
            return -EIO;
        }
        break;
    }

    /* Read events until we receive the completion/status for our opcode */
    while (1) {
        uint64_t now = get_monotonic_time_ms();
        if (now >= deadline) {
            return -ETIMEDOUT;
        }

        struct pollfd rpfd = {
            .fd     = fd,
            .events = POLLIN,
        };

        int remaining_ms = (int)(deadline - now);
        int pr = poll(&rpfd, 1, remaining_ms);
        if (pr < 0) {
            if (errno == EINTR) continue;
            return -errno;
        }
        if (pr == 0) {
            return -ETIMEDOUT;
        }
        if (rpfd.revents & (POLLERR | POLLHUP | POLLNVAL)) {
            return -EIO;
        }

        ssize_t n = read(fd, buf, sizeof(buf));
        if (n < 0) {
            if (errno == EINTR || errno == EAGAIN) continue;
            return -errno;
        }
        if (n < (ssize_t)sizeof(struct mgmt_hdr)) {
            continue;
        }

        struct mgmt_hdr *ev_hdr = (struct mgmt_hdr *)buf;
        uint16_t ev_code  = btohs(ev_hdr->opcode);
        uint16_t ev_index = btohs(ev_hdr->index);
    
        if (ev_index != index) continue;

        if (ev_code == MGMT_EV_CMD_COMPLETE &&
            n >= (ssize_t)(sizeof(struct mgmt_hdr) + sizeof(struct mgmt_ev_cmd_complete))) {
            struct mgmt_ev_cmd_complete *cc = (struct mgmt_ev_cmd_complete *)(buf + sizeof(struct mgmt_hdr));
            if (btohs(cc->opcode) == opcode) {
                if (cc->status != 0) {
                    log_error("MGMT_EV_CMD_COMPLETE opcode=0x%04x failed with status=0x%02x\n",
                              opcode, cc->status);
                    return -EIO;
                }
                log_debug("MGMT_EV_CMD_COMPLETE opcode=0x%04x passed with status=0x%02x\n",
                              opcode, cc->status);
                
                return 0;
            }
        } else if (ev_code == MGMT_EV_CMD_STATUS &&
                   n >= (ssize_t)(sizeof(struct mgmt_hdr) + sizeof(struct mgmt_ev_cmd_status))) {
            struct mgmt_ev_cmd_status *cs = (struct mgmt_ev_cmd_status *)(buf + sizeof(struct mgmt_hdr));
            if (btohs(cs->opcode) == opcode) {
                if (cs->status != 0) {
                    log_error("MGMT_EV_CMD_STATUS opcode=0x%04x failed with status=0x%02x\n",
                              opcode, cs->status);
                    return -EIO;
                }
                log_debug("MGMT_EV_CMD_STATUS opcode=0x%04x passed with status=0x%02x\n",
                              opcode, cs->status);
                return 0;
            }
        }
    }

}

static int wait_for_kernel_mac_reset(int fd, uint16_t device_id, const bdaddr_t *expected_bdaddr, int timeout_ms)
{
    struct pollfd pfd = { .fd = fd, .events = POLLIN };
    int elapsed = 0;
    const int step_ms = 50;

    while (elapsed < timeout_ms) {
        // 1. Check if HCI device is back and already reports the new BD_ADDR
        bdaddr_t cur;
        if (hci_devba(device_id, &cur) == 0 && bacmp(&cur, expected_bdaddr) == 0) {
            // Drain any pending MGMT events on fd so the next command starts clean
            uint8_t drain[512];
            while (poll(&pfd, 1, 0) > 0 && (pfd.revents & POLLIN)) {
                if (read(fd, drain, sizeof(drain)) <= 0) break;
            }
            return 0;
        }

        // 2. Otherwise wait for MGMT_EV_INDEX_ADDED on the MGMT socket
        int pr = poll(&pfd, 1, step_ms);
        if (pr > 0 && (pfd.revents & POLLIN)) {
            uint8_t buf[512];
            ssize_t n = read(fd, buf, sizeof(buf));
            if (n >= (ssize_t)sizeof(struct mgmt_hdr)) {
                struct mgmt_hdr *hdr = (struct mgmt_hdr *)buf;
                uint16_t ev = btohs(hdr->opcode);
                uint16_t idx = btohs(hdr->index);
                if (idx == device_id && ev == MGMT_EV_INDEX_ADDED) {
                    return 0;
                }
            }
        }
        elapsed += step_ms;
    }

    return -ETIMEDOUT;
}

static int mgmt_set_powered(int mgmt_fd, uint16_t dev_id, bool powered)
{
    uint8_t val = powered ? 1 : 0;
    return send_management_command_command(mgmt_fd, MGMT_OP_SET_POWERED, dev_id, &val, sizeof(val));
}

/* Opens a raw Bluetooth kernel MGMT control socket */
static int open_mgmt_socket(void)
{
    _close_fd_ int fd = socket(PF_BLUETOOTH, SOCK_RAW | SOCK_CLOEXEC, BTPROTO_HCI);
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
        return err;
    }

    return TAKE_FD(fd);
}


/* Builds "/run/vbluez/hci<device_id>.bin" safely */
static int build_backup_path(const int device_id, char *out_path, size_t size)
{
    if (bin_folder[0] == '\0') {
        return -ENOENT;
    }

    int n = snprintf(out_path, size, "%s/hci%d.bin", bin_folder, device_id);
    if (n < 0 || (size_t)n >= size) {
        return -ENAMETOOLONG;
    }
    return 0;
}

/**
 * Reads the saved 6-byte original bdaddr_t from disk
 * @param[in] device_id  device id
 * @param[out] bdaddr address to save to
 */
static int read_backup_bin(const int device_id, bdaddr_t *bdaddr)
{
    char path[PATH_MAX];
    int r = build_backup_path(device_id, path, sizeof(path));
    if (r < 0) {
        return r;
    }
    _cleanup_(fclose_p) FILE *fp = fopen(path, "rb");
    if (!fp) {
        return -errno;
    }

    if (fread(bdaddr, sizeof(*bdaddr), 1, fp) != 1) {
        return -EIO;
    }

    return 0;
}

/**
 * Writes the 6-byte original bdaddr_t to disk if no backup exists yet
 * @note can use xxd -e -g 8 /run/vbluez/hci0.bin
 *
 * @param[in] device_id  device id
 */
static int write_backup_bin(const int device_id, const bdaddr_t *bdaddr)
{
    char path[PATH_MAX];
    int r = build_backup_path(device_id, path, sizeof(path));
    if (r < 0) {
        return r;
    }

    /* Only skip if a valid 6-byte backup already exists */
    struct stat st;
    if (stat(path, &st) == 0 && st.st_size == sizeof(*bdaddr)) {
        return 0;
    }

    _cleanup_(fclose_p) FILE *fp = fopen(path, "wb");
    if (!fp) {
        return -errno;
    }
    if (fwrite(bdaddr, sizeof(*bdaddr), 1, fp) != 1) {
        unlink(path);
        log_error("Unable to save backup: hci%d\n", device_id);
        return -EIO;
    }

    if (fflush(fp) != 0 || fsync(fileno(fp)) != 0) {
        int err = errno;
        unlink(path);
        log_error("Unable to sync backup: hci%d\n", device_id);
        return -err;
    }
    return 0;
}


/* Applies a raw bdaddr_t to an adapter via MGMT (power off -> set address -> power on) */
static int apply_bdaddr_to_adapter(const int device_id, const bdaddr_t *bdaddr)
{
    _close_fd_ int fd = open_mgmt_socket();
    if (fd < 0) {
        return fd;
    }

    int r = 0;
    bool was_online = vbluez_is_bluetooth_online(device_id);

    if (was_online) {
        log_debug("Shutting down interface: hci%d\n", device_id);
        r = mgmt_set_powered(fd, (uint16_t)device_id, false);
        if (r < 0) {
            log_error("Failed to power off hci%d: %s\n", device_id, strerror(-r));
            return r;
        }
    }else{
        log_debug("Interface was offline: hic%d\n", device_id);
    }

    r = send_management_command_command(fd, MGMT_OP_SET_PUBLIC_ADDRESS, (uint16_t)device_id, bdaddr, sizeof(*bdaddr));
    if (r < 0) {
        log_error("Failed to set public address on hic%d: %s\n", device_id, strerror(-r));
    }else{
        log_debug("Mac now Address Set\n");
        wait_for_kernel_mac_reset(fd, (uint16_t)device_id, bdaddr, 2000);
    }


    if (was_online) {
        log_debug("Starting interface hci%d\n", device_id);
        int pr = mgmt_set_powered(fd, (uint16_t)device_id, true);
        if (pr < 0 && r == 0) {
            r = pr;
            log_error("Failed to power on hic%d: %s\n", device_id, strerror(-r));
        }
    }

    return r;
}

/* Callback for hci_for_each_dev() to back up a single adapter's MAC */
static int backup_adapter(const int device_id)
{
    bdaddr_t bdaddr;
    if (hci_devba(device_id, &bdaddr) < 0) {
        log_error("Failed to read MAC for hci%d: %s\n", device_id, strerror(errno));
        return 0;
    }
    macaddress_t addr_str;
    ba2str(&bdaddr, addr_str);
    char iface[16];
    snprintf(iface, sizeof(iface), "hci%d", device_id);
    log_info("Backing up MAC Address [%s] on interface [%s]\n", addr_str, iface);

    int r = write_backup_bin(device_id, &bdaddr);
    if (r < 0) {
        log_error("Failed to save original MAC for hci%d: %s\n", device_id, strerror(-r));
        return 0;
    }
    return 0;
}


int vbluez_power_off(const char *interface)
{
    int dev_id = vbluez_parse_bluetooth_id(interface);
    if (dev_id < 0) return -EINVAL;

    _close_fd_ int fd = open_mgmt_socket();
    if (fd < 0) return fd;

    int r = mgmt_set_powered(fd, (uint16_t)dev_id, false);
    return r;
}

int vbluez_power_on(const char *interface)
{
    int dev_id = vbluez_parse_bluetooth_id(interface);
    if (dev_id < 0) return -EINVAL;

    _close_fd_ int fd = open_mgmt_socket();
    if (fd < 0) return fd;

    int r = mgmt_set_powered(fd, (uint16_t)dev_id, true);
    return r;
}

int vbluez_change_macaddress(const int device_id, const macaddress_t macaddress)
{
    if (device_id < 0) {
        log_error("Error invalid device id %d\n", device_id);
        return -EINVAL;
    }

    bdaddr_t bdaddr;
    if (str2ba(macaddress, &bdaddr) < 0) {
        log_error("Error invalid MAC address %s\n", macaddress);
        return -EINVAL;
    }

    bdaddr_t old_bdaddr;
    if (hci_devba(device_id, &old_bdaddr) < 0) {
        return -EINVAL;
    }
    
    // MAC address is already set — skip power cycling and MGMT commands!
    if (bacmp(&bdaddr, &old_bdaddr) == 0) {
        return 0;
    }


    /* Capture original MAC before modifying (handles hot-plugged adapters) */
    backup_adapter(device_id);
    return apply_bdaddr_to_adapter(device_id, &bdaddr);
}

int vbluez_reset_macaddress(const int device_id)
{
    if (device_id < 0) {
        log_error("Error invalid device id: %d\n", device_id);
        return -EINVAL;
    }

    bdaddr_t original_bdaddr;
    int r = read_backup_bin(device_id, &original_bdaddr);
    if (r < 0)
    {
        log_error("No valid MAC backup for hci%d: %s\n", device_id, strerror(-r));
        return r;
    }
    // Check same address
    bdaddr_t current_bdaddr;
    if (hci_devba(device_id, &current_bdaddr) == 0 && bacmp(&current_bdaddr, &original_bdaddr) == 0)
    {
        return 0;
    }
    macaddress_t addr_str;
    ba2str(&original_bdaddr, addr_str);
    log_info("Restoring original MAC Address [%s] on interface [hci%d]\n", addr_str, device_id);
    return apply_bdaddr_to_adapter(device_id, &original_bdaddr);
}

int vbluez_current_mac(mac_t mac)
{
    int dev_id;
    bdaddr_t old_bdaddr;
    dev_id = hci_get_route(nullptr);
    if (dev_id < 0)
    {
        log_error("Error: No Bluetooth adapter found");
        return 1;
    }
    if (hci_devba(dev_id, &old_bdaddr) < 0)
    {
        log_error("Error: Could not read local MAC address");
        return 1;
    }
    vbluez_convert_to_mac_t(&old_bdaddr, mac);
    return 0;
}

int vbluez_current_macaddress(macaddress_t macaddress)
{

    mac_t mac;
    int r = vbluez_current_mac(mac);
    if(r>0) return r;
    vbluez_generate_macaddress(mac, macaddress);
    log_debug("Current MAC Address: %s\n", macaddress);
    return 0;
}

int vbluez_macaddress_from_string(const char* mac, macaddress_t macaddress)
{
    if (macaddress == nullptr || mac == nullptr) {
        return -EINVAL;
    }

    // Ensure the input string is exactly 17 characters ("XX:XX:XX:XX:XX:XX")
    size_t len = strnlen(mac, MAC_ADDRESS_SIZE);
    if (len != MAC_ADDRESS_SIZE - 1) {
        return -EINVAL;
    }

    // Copy into temporary buffer first so macaddress isn't corrupted on invalid input
    macaddress_t temp = {0};
    memcpy(temp, mac, MAC_ADDRESS_SIZE - 1);
    temp[MAC_ADDRESS_SIZE - 1] = '\0';

    if (!vbluez_is_valid_macaddress(temp)) {
        return -EINVAL;
    }

    memcpy(macaddress, temp, MAC_ADDRESS_SIZE);
    return 0;

}

void vbluez_save_address(const macaddress_t macaddress, const char* filename)
{
    // You can now save 'old_mac_str' to a file or use it to restore later
    _cleanup_(fclose_p) FILE *fp = fopen(filename, "w");
    if (fp)
    {
        fprintf(fp, "%s", macaddress);
        log_debug("Old MAC address saved to backup_mac.txt\n");
    }
}

#define SYS_CLASS_BLUETOOTH_DIR "/sys/class/bluetooth"

void vbluez_set_bin_folder(const char *path) {
    if (path != NULL) {
        strncpy(bin_folder, path, sizeof(bin_folder) - 1);
        bin_folder[sizeof(bin_folder) - 1] = '\0'; // Ensure null-termination
    }
}

int vbluez_backup_all_original_macs(void)
{
    if (mkdir(bin_folder, 0755) < 0 && errno != EEXIST) {
        log_error("Failed to create %s: %s\n", bin_folder, strerror(errno));
        return -errno;
    }

    _cleanup_(closedir_p) DIR *dir = opendir(SYS_CLASS_BLUETOOTH_DIR);
    if (!dir) {
        log_info("Bluetooth sysfs directory not found (%s); will back up on demand.\n",
                 strerror(errno));
        return 0;
    }

    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr) {
        int dev_id = vbluez_parse_bluetooth_id(entry->d_name);
        if (dev_id < 0) {
            continue;
        }
        backup_adapter(dev_id);
    }

    return 0;
}

void vbluez_restore_all_original_macs(void)
{
    _cleanup_(closedir_p) DIR *dir = opendir(bin_folder);
    if (!dir) return;
    
    struct dirent *entry;
    while ((entry = readdir(dir)) != nullptr) {
        int device_id = -1;
        char extra;
        if (sscanf(entry->d_name, "hci%d.bin%c", &device_id, &extra) == 1 && device_id >= 0) {
            vbluez_reset_macaddress(device_id);
        }
    }
}