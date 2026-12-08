#include "vbluez-hid.h"


hid_device_t *new_hid_device()
{
    hid_device_t* device = g_new0(hid_device_t, 1);

    device->gamepad = g_new0(GamepadReport_t,1);
    //device->gamepad->report_id = HID_REPORT_GAMEPAD[0];

    device->haptic = g_new0(HapticOutputReport_t,1);
    //device->haptic->report_id = HID_REPORT_RUMBLE_OUT[0];
    
    device->battery = g_new0(BatteryReport_t,1);
    //device->battery->report_id = HID_REPORT_BATTERY[0];
    device->battery->battery=100;
    
    device->keyboard = g_new0(KeyboardReport_t,1);
    device->keyboard->modifiers = 0;
    //device->keyboard->report_id = HID_REPORT_KEYBOARD[0];
    
    device->mouse = g_new0(MouseReport_t,1);
    //device->mouse->report_id = HID_REPORT_MOUSE[0];
    
    device->consumer = g_new0(ConsumerReport_t,1);
    device->consumer->mute = 0;
    //device->consumer->report_id = HID_REPORT_CONSUMER_CONTROL[0];
    return device;
}

void delete_hid_device(hid_device_t *device)
{   
    g_clear_pointer(&device->gamepad, g_free);
    g_clear_pointer(&device->haptic, g_free);
    g_clear_pointer(&device->battery, g_free);
    g_clear_pointer(&device->keyboard, g_free);
    g_clear_pointer(&device->mouse, g_free);
    g_clear_pointer(&device->consumer, g_free);
    g_clear_pointer(&device, g_free);
}

uint8_t get_hat_value(bool u, bool d, bool l, bool r) {
    // Safety: Ignore impossible opposites (Up+Down or Left+Right)
    if ((u && d) || (l && r)) return 8;

    uint8_t index = (r << 3) | (l << 2) | (d << 1) | u;
    static const uint8_t hat_map[16] = {
        8, 0, 4, 8, 6, 7, 5, 8, 
        2, 1, 3, 8, 8, 8, 8, 8 
    };
    return hat_map[index];
}


#define MAX_MICE 4
#define MAX_PATH_SIZE 4096

// Helper for bit checking
#define BITS_PER_LONG (8 * sizeof(long))
#define IS_BIT_SET(bit, array) ((array[(bit) / BITS_PER_LONG] >> ((bit) % BITS_PER_LONG)) & 1)

char** get_mouse_event_paths() {

    char** paths = calloc(MAX_MICE + 1, sizeof(char*));
    int count = 0;

    DIR *dp = opendir("/dev/input");
    if (!dp){
        printf("🚨 Cannot open /dev/input \n");
        return NULL;
    } 
    struct dirent *entry;
    while ((entry = readdir(dp)) && count < MAX_MICE) {
        if (strncmp(entry->d_name, "event", 5) == 0) {
            char temp_path[PATH_MAX];
            snprintf(temp_path, sizeof(temp_path), "/dev/input/%s", entry->d_name);
            int fd = open(temp_path, O_RDONLY);
            if (fd >= 0) {
                unsigned long rel_bits[((REL_MAX-1)/BITS_PER_LONG)+1] = {0};
                // Check if it has Relative X and Y (standard mouse behavior)
                if (ioctl(fd, EVIOCGBIT(EV_REL, sizeof(rel_bits)), rel_bits) >= 0) {
                    if (IS_BIT_SET(REL_X, rel_bits) && IS_BIT_SET(REL_Y, rel_bits)) {
                        paths[count] = strdup(temp_path);
                        count++;
                    }
                }
                close(fd);
            }
        }
    }
    printf("🖱️ Total devices [%d] /dev/input \n", count);
    closedir(dp);
    return paths;
}

// Don't forget to free the memory!
void free_mouse_paths(char** paths) {
    if (!paths) return;
    for (int i = 0; paths[i] != NULL; i++) {
        free(paths[i]);
    }
    free(paths);
}

void forward_device(char *path, bool *running, MouseReport_t *mouse) {
    struct input_event ev;
    int fd = open(path, O_RDONLY | O_NONBLOCK);
    
    if (fd < 0) {
        perror("Cannot open physical mouse");
        printf("🚨 Cannot open physical mouse %s\n", path);
        return;
    }
    printf("🖱️ Open mouse %s\n", path);
    // Optional: Hide physical mouse from OS so only virtual one moves
    // ioctl(fd, EVIOCGRAB, 1);
    while (*running) {
        ssize_t n = read(fd, &ev, sizeof(struct input_event));
        
        if (n < (ssize_t)sizeof(struct input_event)) {
            usleep(100); // Prevent 100% CPU usage
            continue;
        }

        switch (ev.type) {
            case EV_REL:
                switch (ev.code) {
                    case REL_X:      mouse->x = (int8_t)ev.value; break;
                    case REL_Y:      mouse->y = (int8_t)ev.value; break;
                    case REL_WHEEL:  mouse->wheel = (int8_t)ev.value; break;
                    case REL_HWHEEL: mouse->pan = (int8_t)ev.value; break;
                }
                break;

            case EV_KEY:
                switch (ev.code) {
                    // case BTN_LEFT:   mouse->buttons.left = (ev.value > 0); break;
                    // case BTN_RIGHT:  mouse->buttons.right = (ev.value > 0); break;
                }
                break;

            case EV_SYN:
                if (ev.code == SYN_REPORT) {
                    /* --- ACTION: Send 'device' to your Virtual HID Profile here --- */
                    // IMPORTANT: Reset relative deltas after sending 
                    // so they don't "stuck" move in the next report.
                    mouse->x = 0;
                    mouse->y = 0;
                    mouse->wheel = 0;
                    mouse->pan = 0;
                }
                break;
        }
    }

    // ioctl(fd, EVIOCGRAB, 0); 
    close(fd);
}

typedef struct MouseData{
    char *path;
    bool *running;
    MouseReport_t *mouse;
} MouseData_t;

static void background_worker_mouse(
    GTask *task, gpointer source_object, gpointer task_data, GCancellable *cancellable)
{
    // Retrieve your args from task_data
    MouseData_t *data = (MouseData_t*) task_data;
    forward_device(data->path, data->running, data->mouse);
    g_task_return_boolean(task, TRUE);
}

int mouse_forwording(hid_device_t *device, bool *running){
    char **mice = get_mouse_event_paths();
    if (mice == NULL) return -1;
    for (int i = 0; mice[i] != NULL; i++) {
        MouseData_t info = {
            .mouse = device->mouse,
            .path = mice[i],
            .running = running
        };
        printf("🖱️ Creating mouse thread %s\n", info.path);
        GTask *task = g_task_new(NULL, NULL, NULL, NULL);
        g_task_set_task_data(task, (gpointer)&info, NULL);
        g_task_run_in_thread(task, background_worker_mouse);
        g_object_unref(task);
    }
    free_mouse_paths(mice);
    return 0;
}
