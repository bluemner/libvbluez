#ifndef __LIB_V_BLUEZ_HID_PROFILE___
#define __LIB_V_BLUEZ_HID_PROFILE___

#include <stdint.h>
#include <stdlib.h>
#include <gio/gio.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <dirent.h>
#include <fcntl.h>
#include <unistd.h>
#include <linux/input.h>
#include <linux/limits.h>


/* --- Button Bitmasks --- */
#define VBLUEZ_BTN_1      (1 << 0)
#define VBLUEZ_BTN_2      (1 << 1)
#define VBLUEZ_BTN_3      (1 << 2)
#define VBLUEZ_BTN_4      (1 << 3)
#define VBLUEZ_BTN_5      (1 << 4)
#define VBLUEZ_BTN_6      (1 << 5)
#define VBLUEZ_BTN_7      (1 << 6)
#define VBLUEZ_BTN_8      (1 << 7)
#define VBLUEZ_BTN_9      (1 << 8)
#define VBLUEZ_BTN_10     (1 << 9)
#define VBLUEZ_BTN_11     (1 << 10)
#define VBLUEZ_BTN_12     (1 << 11)

/* --- Hat Switch Values --- */
#define HAT_UP         0
#define HAT_UP_RIGHT   1
#define HAT_RIGHT      2
#define HAT_DOWN_RIGHT 3
#define HAT_DOWN       4
#define HAT_DOWN_LEFT  5
#define HAT_LEFT       6
#define HAT_UP_LEFT    7
#define HAT_RELEASE    8



static const uint8_t HID_INFO[4] = {
    0x11, // HID 1.11
    0x01, //
    0x00, // Country code
    0x02
};
static const size_t HID_INFO_SIZE = 4;


static const uint8_t HID_PNP_ID_X_INPUT[7] = {
    0x01,       // Source: USB Implementer's Forum (0x01 = Bluetooth SIG, 0x02 = USB Forum)
    0x5E, 0x04, // Vendor ID (0x045E - Microsoft) in Little-Endian
    0x8E, 0x02, // Product ID (0x028E - Xbox 360 Controller) in Little-Endian
    0x00, 0x01  // Product Version (v1.0.0) in Little-Endian
};

static const uint8_t HID_PNP_ID_CUSTOM[7]= {
    0x01, 
    0xDE, //
    0x28, 
    0x01, // VID
    0x00, 
    0x01, // Version
    0x00
};
static const uint8_t HID_PNP_ID[7] = {
    0x01,       // Source: USB Implementer's Forum (0x01 = Bluetooth SIG, 0x02 = USB Forum)
    0x5E, 0x04, // Vendor ID (0x045E - Microsoft) in Little-Endian
    0x8E, 0x02, // Product ID (0x028E - Xbox 360 Controller) in Little-Endian
    0x00, 0x01  // Product Version (v1.0.0) in Little-Endian
};


static const size_t HID_PNP_ID_SIZE = 7;

/**
 * HID Profile
 * 
 * Report 0x01	Input	Gamepad (Buttons/Axes)	          
 * Report 0x02	Input	Haptic/PID Feedback (Status)	 
 * Report 0x02	Output	Rumble/Actuators	             
 * Report 0x03	Input	Battery/Power Status (HID-style)  
 * Report 0x04	Input	Keyboard (Keys/Modifiers)	      
 * Report 0x05	Input	Mouse (Buttons/Movement)	      
 * Report 0x06	Input	Consumer Control (Media keys)	 
 */
static const uint8_t HID_PROFILE_MAP[] = {
    0x05, 0x01,        // Usage Page (Generic Desktop Ctrls)
    0x09, 0x05,        // Usage (Game Pad)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x01,        //   Report ID (1)

    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x16, 0x00, 0x80,  //     Logical Minimum (-32768)
    0x26, 0xFF, 0x7F,  //     Logical Maximum (32767)
    0x95, 0x02,        //     Report Count (2)
    0x75, 0x10,        //     Report Size (16)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection

    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    0x09, 0x33,        //     Usage (Rx)
    0x09, 0x34,        //     Usage (Ry)
    0x16, 0x00, 0x80,  //     Logical Minimum (-32768)
    0x26, 0xFF, 0x7F,  //     Logical Maximum (32767)
    0x95, 0x02,        //     Report Count (2)
    0x75, 0x10,        //     Report Size (16)
    0x81, 0x02,        //     Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              //   End Collection

    0x05, 0x01,        //   Usage Page (Generic Desktop Ctrls)
    0x09, 0x32,        //   Usage (Z)
    0x09, 0x35,        //   Usage (Rz)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x02,        //   Report Count (2)
    0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    
    0x09, 0x39,        //   Usage (Hat switch)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x07,        //   Logical Maximum (7)
    0x35, 0x00,        //   Physical Minimum (0)
    0x46, 0x3B, 0x01,  //   Physical Maximum (315)
    0x65, 0x14,        //   Unit (English Rotation, Degrees)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x05, 0x09,        //   Usage Page (Button)
    0x19, 0x01,        //   Usage Minimum (0x01)
    0x29, 0x10,        //   Usage Maximum (0x10)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1)
    0x95, 0x10,        //   Report Count (16)
    0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
 // OLD PADDING        // using full 16 bits  
 // 0x75, 0x01,        //   Report Size (1)
 // 0x95, 0x04,        //   Report Count (4)
 // 0x81, 0x01,        //   Input (Const,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)

    0x05, 0x0F,        //   Usage Page (PID Page)
    0x09, 0x21,        //   Usage (0x21)
    0x85, 0x02,        //   Report ID (2)
    0xA1, 0x02,        //   Collection (Logical)
    0x09, 0x97,        //     Usage (0x97)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x75, 0x04,        //     Report Size (4)
    0x95, 0x01,        //     Report Count (1)
    0x91, 0x02,        //     Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x00,        //     Logical Maximum (0)
    0x75, 0x04,        //     Report Size (4)
    0x95, 0x01,        //     Report Count (1)
    0x91, 0x03,        //     Output (Const,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x09, 0x70,        //     Usage (0x70)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x64,        //     Logical Maximum (100)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x04,        //     Report Count (4)
    0x91, 0x02,        //     Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x09, 0x50,        //     Usage (0x50)
    0x66, 0x01, 0x10,  //     Unit (System: SI Linear, Time: Seconds)
    0x55, 0x0E,        //     Unit Exponent (-2)
    0x15, 0x00,        //     Logical Minimum (0)
    0x26, 0xFF, 0x00,  //     Logical Maximum (255)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x91, 0x02,        //     Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x09, 0xA7,        //     Usage (0xA7)
    0x15, 0x00,        //     Logical Minimum (0)
    0x26, 0xFF, 0x00,  //     Logical Maximum (255)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x91, 0x02,        //     Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0x65, 0x00,        //     Unit (None)
    0x55, 0x00,        //     Unit Exponent (0)
    0x09, 0x7C,        //     Usage (0x7C)
    0x15, 0x00,        //     Logical Minimum (0)
    0x26, 0xFF, 0x00,  //     Logical Maximum (255)
    0x75, 0x08,        //     Report Size (8)
    0x95, 0x01,        //     Report Count (1)
    0x91, 0x02,        //     Output (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position,Non-volatile)
    0xC0,              //   End Collection
    0x85, 0x03,        //   Report ID (3)
    0x05, 0x06,        //   Usage Page (Generic Dev Ctrls)
    0x09, 0x20,        //   Usage (Battery Strength)
    0x15, 0x00,        //   Logical Minimum (0)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x01,        //   Report Count (1)
    0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              // End Collection

    0x05, 0x01,        // Usage Page (Generic Desktop Ctrls)
    0x09, 0x06,        // Usage (Keyboard)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x04,        //   Report ID (4)
    0x05, 0x07,        //   Usage Page (Kbrd/Keypad)
    0x19, 0xE0,        //   Usage Minimum (0xE0)
    0x29, 0xE7,        //   Usage Maximum (0xE7)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x75, 0x01,        //   Report Size (1) PADDING
    0x95, 0x08,        //   Report Count (8)
    0x81, 0x02,        //   Input (Data,Var,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x81, 0x01,        //   Input (Const,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0x19, 0x00,        //   Usage Minimum (0x00)
    0x2A, 0xFF, 0x00,  //   Usage Maximum (255)
    0x26, 0xFF, 0x00,  //   Logical Maximum (255)
    0x75, 0x08,        //   Report Size (8)
    0x95, 0x06,        //   Report Count (6)
    0x81, 0x00,        //   Input (Data,Array,Abs,No Wrap,Linear,Preferred State,No Null Position)
    0xC0,              // End Collection
    
    0x05, 0x01,        // Usage Page (Generic Desktop Ctrls)
    0x09, 0x02,        // Usage (Mouse)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x05,        //   Report ID (5)
    0x09, 0x01,        //   Usage (Pointer)
    0xA1, 0x00,        //   Collection (Physical)
    0x05, 0x09,        //     Usage Page (Button)
    0x19, 0x01,        //     Usage Minimum (0x01)
    0x29, 0x05,        //     Usage Maximum (0x05)
    0x15, 0x00,        //     Logical Minimum (0)
    0x25, 0x01,        //     Logical Maximum (1)
    0x95, 0x05,        //     Report Count (5)
    0x75, 0x01,        //     Report Size (1)
    0x81, 0x02,        //     Input (Data,Var,Abs)
    0x95, 0x01,        //     Report Count (1)
    0x75, 0x03,        //     Report Size (3 bits of padding to hit 8 bits total)
    0x81, 0x03,        //     Input (Const,Var,Abs)
    0x05, 0x01,        //     Usage Page (Generic Desktop Ctrls)
    0x09, 0x30,        //     Usage (X)
    0x09, 0x31,        //     Usage (Y)
    0x16, 0x01, 0x80,  //     Logical Minimum (-32767)
    0x26, 0xFF, 0x7F,  //     Logical Maximum (32767)
    0x75, 0x10,        //     Report Size (16)
    0x95, 0x02,        //     Report Count (2)
    0x81, 0x06,        //     Input (Data,Var,Rel)
    0x09, 0x38,        //     Usage (Wheel)
    0x15, 0x81,        //     Logical Minimum (-127)
    0x25, 0x7F,        //     Logical Maximum (127)
    0x75, 0x08,        //     Report Size (8) 
    0x95, 0x01,        //     Report Count (1)
    0x81, 0x06,        //     Input (Data,Var,Rel)
    0x05, 0x0C,        //     Usage Page (Consumer)
    0x0A, 0x38, 0x02,  //     Usage (AC Pan)
    0x95, 0x01,        //     Report Count (1)
    0x81, 0x06,        //     Input (Data,Var,Rel)
    0xC0,              //   End Collection
    0xC0,               // End Collection

    0x05, 0x0C,        // Usage Page (Consumer)
    0x09, 0x01,        // Usage (Consumer Control)
    0xA1, 0x01,        // Collection (Application)
    0x85, 0x06,        //   Report ID (6)
    0x15, 0x00,        //   Logical Minimum (0)
    0x25, 0x01,        //   Logical Maximum (1)
    0x05, 0x0C,        //   Usage Page (Consumer)
    0x09, 0xE2,        //   Usage (Mute)
    0x09, 0xE9,        //   Usage (Volume Increment)
    0x09, 0xEA,        //   Usage (Volume Decrement)
    0x09, 0xCD,        //   Usage (Play/Pause)
    0x09, 0xB5,        //   Usage (Scan Next Track)
    0x09, 0xB6,        //   Usage (Scan Previous Track)
    0x09, 0x6F,        //   Usage (Brightness Increment)
    0x09, 0x70,        //   Usage (Brightness Decrement)
    0x95, 0x08,        //   Report Count (8 bits)
    0x75, 0x01,        //   Report Size (1 bit)
    0x81, 0x42,        //   Input (Data,Var,Abs,Null State)
    0xC0,              // End Collection

};

static const size_t HID_PROFILE_MAP_SIZE = sizeof(HID_PROFILE_MAP);


static const uint8_t HID_REPORT_GAMEPAD[] = {
    0x01, // REPORT ID(0x01)
    0x01, // REPORT INPUT(0x01)
};

static const size_t HID_REPORT_GAMEPAD_SIZE = sizeof(HID_REPORT_GAMEPAD);

static const uint8_t HID_REPORT_RUMBLE_IN[] = {
    0x02,  // REPORT ID (0x02)
    0x01,  // REPORT INPUT (0x01)
};
static const size_t HID_REPORT_RUMBLE_IN_SIZE = sizeof(HID_REPORT_RUMBLE_IN);

static const uint8_t HID_REPORT_RUMBLE_OUT[] = {
    0x02,  // REPORT ID (0x02)
    0x02,  // REPORT OUTPUT (0x02)
};
static const size_t HID_REPORT_RUMBLE_OUT_SIZE = sizeof(HID_REPORT_RUMBLE_OUT);

static const uint8_t HID_REPORT_BATTERY[] = {
    0x03,  // REPORT ID (0x03)
    0x01,  // REPORT INPUT(0x01)
};
static const size_t HID_REPORT_BATTERY_SIZE = sizeof(HID_REPORT_BATTERY);


static const uint8_t HID_REPORT_KEYBOARD[] = {
    0x04,  // REPORT ID (0x04)
    0x01,  // REPORT INPUT(0x01)
};
static const size_t HID_REPORT_KEYBOARD_SIZE = sizeof(HID_REPORT_KEYBOARD);


static const uint8_t HID_REPORT_MOUSE[] = {
    0x05,  // REPORT ID (0x04)
    0x01,  // REPORT INPUT(0x01)
};
static const size_t HID_REPORT_MOUSE_SIZE = sizeof(HID_REPORT_MOUSE);


static const uint8_t HID_REPORT_CONSUMER_CONTROL[] = {
    0x06,  // REPORT ID (0x04)
    0x01,  // REPORT INPUT(0x01)
};
static const size_t HID_REPORT_CONSUMER_CONTROL_SIZE = sizeof(HID_REPORT_CONSUMER_CONTROL);




typedef enum {
    HAT_NORTH      = 0,
    HAT_NORTH_EAST = 1,
    HAT_EAST       = 2,
    HAT_SOUTH_EAST = 3,
    HAT_SOUTH      = 4,
    HAT_SOUTH_WEST = 5,
    HAT_WEST       = 6,
    HAT_NORTH_WEST = 7,
    HAT_RELEASED   = 8
} HatDirection_t;


// typedef enum {
//     HID_CONTROLLER_BUTTON_A      = 0,
//     HID_CONTROLLER_BUTTON_B, 
//     HID_CONTROLLER_BUTTON_X ,   
//     HID_CONTROLLER_BUTTON_Y ,
//     HID_CONTROLLER_BUTTON_LB ,    
//     HID_CONTROLLER_BUTTON_RB,
//     HID_CONTROLLER_BUTTON_Select,
//     HID_CONTROLLER_BUTTON_Start,
//     HID_CONTROLLER_BUTTON_L3,
//     HID_CONTROLLER_BUTTON_R3,
// } HatDirection_t;

#pragma pack(push, 1)
/**
 * HID Gamepad Input Report (ID 0x01)
 * Total Size: 13 Bytes
 * +--------------+-----------------+-----------------+----------------------+
 * | Button Index | Xbox Equivalent | PS Equivalent   | Typical Use          |
 * +--------------+-----------------+-----------------+----------------------+
 * | Button 1     | A               | Cross (X)       | Confirm / Jump       |
 * | Button 2     | B               | Circle          | Cancel / Special     |
 * | Button 3     | X               | Square          | Primary Attack       |
 * | Button 4     | Y               | Triangle        | Secondary Action     |
 * | Button 5     | LB              | L1              | Left Bumper          |
 * | Button 6     | RB              | R1              | Right Bumper         |
 * | Button 7     | Select / Back   | Share / Create  | Map / Navigation     |
 * | Button 8     | Start           | Options         | Pause / Menu         |
 * | Button 9     | L3              | L3              | Left Stick Click     |
 * | Button 10    | R3              | R3              | Right Stick Click    |
 * | Button 11    | Home / Guide    | PS Button       | System / Home        |
 * | Button 12    | Extra           | Touchpad Click  | Miscellaneous        |
 * | Button 13    | Share / Capture | Mute            | Extra / Media        |
 * | Button 14    | Paddle 1        | Paddle 1        | Custom Macro         |
 * | Button 15    | Paddle 2        | Paddle 2        | Custom Macro         |
 * | Button 16    | Paddle 3        | Paddle 3        | Custom Macro         |
 * +--------------+-----------------+-----------------+----------------------+
 */

     //uint8_t report_id;    // Report ID (0x01)

    // Byte 1-2: Buttons (11 bits used, 5 bits padding)
    // union {
    //     struct {
    //         uint16_t button_01     : 1; // A 
    //         uint16_t button_02     : 1; // B 
    //         uint16_t button_03     : 1; // X
    //         uint16_t button_04     : 1; // Y
    //         uint16_t button_05     : 1; // LB
    //         uint16_t button_06     : 1; // RB
    //         uint16_t button_07     : 1; // Select
    //         uint16_t button_08     : 1; // start
        
    //         uint16_t button_09     : 1; // L3
    //         uint16_t button_10     : 1; // R3
    //         uint16_t button_11     : 1; // Home
    //         uint16_t button_12     : 1; // Touchpad click
    //         uint16_t button_13     : 1; 
    //         uint16_t button_14     : 1;
    //         uint16_t button_15     : 1;
    //         uint16_t button_16     : 1;
    //     };
    //     uint16_t buttons;
    // };
typedef struct {

    
    // uint16_t reserved  : 4; // Padding (Report Count 4, Size 1)

    // Bytes 3-10: Analog Sticks (16-bit signed, -32768 to 32767)
    int16_t x;            // Left Stick X
    int16_t y;            // Left Stick Y
    
    int16_t rx;           // Right Stick X
    int16_t ry;           // Right Stick Y

    // Bytes 11-12: Triggers/Throttle (8-bit unsigned, 0 to 255)
    uint8_t z;            // Z-axis (often Left Trigger)
    uint8_t rz;           // Rz-axis (often Right Trigger)

    // Byte 13: Hat Switch
    // Values: 0=N, 1=NE, 2=E, 3=SE, 4=S, 5=SW, 6=W, 7=NW, 8=Release
  
    uint8_t hat_switch;
    uint16_t buttons;

    
} GamepadReport_t;


typedef struct {
    // uint8_t report_id;     // 0x02
    uint8_t enable   : 4;  // Usage 0x97
    uint8_t padding  : 4;
    uint8_t motor_strengths[4]; // Usage 0x70 (4 actuators, 0-100)
    uint8_t duration;      // Usage 0x50 (0-255)
    uint8_t offset;        // Usage 0xA7
    uint8_t periodic;      // Usage 0x7C
} HapticOutputReport_t;

typedef struct {
    //uint8_t report_id;     // 0x03
    uint8_t battery;       // 0 to 100
} BatteryReport_t;


typedef struct {
    // uint8_t report_id;    // 0x04
    
    // union {
    // struct {
    //     uint8_t leftCtrl   : 1; // Bit 0
    //     uint8_t leftShift  : 1; // Bit 1
    //     uint8_t leftAlt    : 1; // Bit 2
    //     uint8_t leftGUI    : 1; // Bit 3 (Windows/Cmd | Super key)
    //     uint8_t rightCtrl  : 1; // Bit 4
    //     uint8_t rightShift : 1; // Bit 5
    //     uint8_t rightAlt   : 1; // Bit 6
    //     uint8_t rightGUI   : 1; // Bit 7
    // };
    // u_int8_t modifiers;
    // };
    uint8_t modifiers;
    uint8_t reserved;    // Padding byte
    uint8_t keycodes[6]; // Standard 6-key rollover
} KeyboardReport_t;

// Report ID 0x05: Mouse
typedef struct {
    // uint8_t report_id;    // 0x05
    struct {
        uint8_t left       : 1; // Bit 0
        uint8_t right      : 1; // Bit 1
        uint8_t middle     : 1; // Bit 2
        uint8_t back       : 1; // Bit 3
        uint8_t forward    : 1; // Bit 4
        uint8_t padding    : 3; // Bits 5-7 (Reserved)
    } buttons;
    int16_t  x;          // Relative X
    int16_t  y;          // Relative Y
    int8_t  wheel;       // Vertical Scroll
    int8_t  pan;         // Horizontal Scroll
} MouseReport_t;

// Report ID 0x06: Consumer Control
typedef struct ConsumerReport{
    // uint8_t report_id;    // 0x06
    // uint8_t buttons;
    uint8_t mute       : 1; // Bit 0
    uint8_t volUp      : 1; // Bit 1
    uint8_t volDown    : 1; // Bit 2
    uint8_t playPause  : 1; // Bit 3
    uint8_t nextTrack  : 1; // Bit 4
    uint8_t prevTrack  : 1; // Bit 5
    uint8_t brightUp   : 1; // Bit 6
    uint8_t brightDown : 1; // Bit 7

} ConsumerReport_t;

typedef struct hid_device{

    GamepadReport_t* gamepad;     
    HapticOutputReport_t* haptic;
    BatteryReport_t* battery;
    KeyboardReport_t* keyboard;
    MouseReport_t* mouse;
    ConsumerReport_t* consumer;
} hid_device_t;

union HIDData {
    hid_device_t device;
    uint8_t raw[sizeof(hid_device_t)];
};
#pragma pack(pop)

typedef enum HID_KEYBOARD_MODIFIER{
    HID_MODIFIER_LEFT_CTRL =0   , // Bit 0
    HID_MODIFIER_LEFT_SHIFT  , // Bit 1
    HID_MODIFIER_LEFT_ALT    , // Bit 2
    HID_MODIFIER_LEFT_GUI    , // Bit 3 (Windows/Cmd | Super key)
    HID_MODIFIER_RIGHT_CTRL  , // Bit 4
    HID_MODIFIER_RIGHT_SHIFT , // Bit 5
    HID_MODIFIER_RIGHT_ALT   , // Bit 6
    HID_MODIFIER_RIGHT_GUI   , // Bit 7
} HID_KEYBOARD_MODIFIER;


static const size_t GamepadReportSize = 13;
static const size_t HapticOutputSize = 9;
static const size_t BatteryReportSize = 1;
static const size_t KeyboardReportSize = 8;
static const size_t MouseReportSize = 5;
static const size_t ConsumerReportSize = 1;

static const size_t GamepadReport_t_Size = sizeof(GamepadReport_t);
static const size_t HapticOutputReport_t_Size = sizeof(HapticOutputReport_t);
static const size_t BatteryReport_t_Size = sizeof(BatteryReport_t);
static const size_t KeyboardReport_t_Size = sizeof(KeyboardReport_t);
static const size_t MouseReport_t_Size = sizeof(MouseReport_t);
static const size_t ConsumerReport_t_Size = sizeof(ConsumerReport_t);


#define HID_REPORT_SET(btn, idx) (btn |= (1u << (idx)))
#define HID_REPORT_CLR(btn, idx) (btn &= ~(1u << (idx)))
#define HID_REPORT_TGL(btn, idx) (btn ^= (1u << (idx)))
#define HID_REPORT_GET(btn, idx) ((btn >> (idx)) & 1u)


#define HID_GAMEPAD_REPORT_SET_BUTTON(ptr, idx) ((ptr)->buttons |= (1u << (idx)))
#define HID_GAMEPAD_REPORT_CLR_BUTTON(ptr, idx) ((ptr)->buttons &= ~(1u << (idx)))
#define HID_GAMEPAD_REPORT_TGL_BUTTON(ptr, idx)  ((ptr)->buttons ^= (1u << (idx)))
#define HID_GAMEPAD_REPORT_GET_BUTTON(ptr, idx) (((ptr)->buttons >> (idx)) & 1u)

uint8_t get_hat_value(bool u, bool d, bool l, bool r);

hid_device_t *new_hid_device();
void delete_hid_device(hid_device_t *device);

int mouse_forwording(hid_device_t *device, bool *running);

#endif