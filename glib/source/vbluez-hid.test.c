#include <assert.h>
#include <stdio.h>
#include "vbluez-hid.h"

// Verify sizes match your HID Descriptor byte counts
_Static_assert(sizeof(GamepadReport_t) == 13, "🚨 Gamepad report size mismatch");
_Static_assert(sizeof(HapticOutputReport_t) == 8, "🚨 Haptic report size mismatch");
_Static_assert(sizeof(BatteryReport_t) == 1, "🚨 Battery report size mismatch");
_Static_assert(sizeof(KeyboardReport_t) == 8, "🚨 Keyboard report size mismatch");
_Static_assert(sizeof(MouseReport_t) ==7, "🚨 Mouse report size mismatch");
_Static_assert(sizeof(ConsumerReport_t) == 1, "🚨 Consumer report size mismatch");
_Static_assert(sizeof(hid_device_t) == 48, "🚨 Total report size mismatch");



int main(){
    printf("✔️  Completeted test\n");
    return 0;
}