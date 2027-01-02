/* SPDX-License-Identifier: ISC */
#ifndef PLZ_CONTROLLER_STATUS_SWITCH2_H
#define PLZ_CONTROLLER_STATUS_SWITCH2_H
#include <stdbool.h>
#include <stdint.h>
#define PLZ_CONTROLLER_SLOTS 9u
#define PLZ_CONTROLLER_POLL_NS UINT64_C(1000000000)
typedef enum {PLZ_CTRL_UNREPORTED,PLZ_CTRL_NO_SAMPLE,PLZ_CTRL_DISCONNECTED,PLZ_CTRL_CONNECTED,PLZ_CTRL_CHANGED} PlzControllerState;
typedef enum {PLZ_CTRL_UNKNOWN,PLZ_CTRL_FULL,PLZ_CTRL_HANDHELD,PLZ_CTRL_DUAL,PLZ_CTRL_LEFT,PLZ_CTRL_RIGHT,PLZ_CTRL_GC,PLZ_CTRL_EXTERNAL,PLZ_CTRL_GENERIC} PlzControllerStyle;
typedef struct {bool known,charging;unsigned level;} PlzControllerPower;
typedef struct {PlzControllerState state;PlzControllerStyle style;uint32_t style_bits;bool wired,left_connected,right_connected,left_wired,right_wired;PlzControllerPower main,left,right;} PlzControllerSlot;
typedef struct {bool available,left_known,right_known;PlzControllerStyle style;uint64_t sample_number,buttons;int32_t lx,ly,rx,ry;} PlzControllerInput;
typedef struct {bool polled,available;uint64_t last_ns;PlzControllerSlot slot[PLZ_CONTROLLER_SLOTS];} PlzControllerStatus;
/* Call only on the app's input/render thread, after its existing HID initialization.
 * Reads existing shared memory only; never configures the pad or initiates pairing. */
void plz_controller_status_tick(PlzControllerStatus*,uint64_t now_ns,bool refresh);
/* Read one selected slot; no configuration, pairing or calibration changes. */
void plz_controller_input_read(PlzControllerInput*,unsigned slot);
const char*plz_controller_style_name(PlzControllerStyle);
const char*plz_controller_state_name(PlzControllerState);
#endif
