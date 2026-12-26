/**
 * @brief Local hardware configuration for an OpenAstroTracker on the
 *        Makerbase MKS TinyBee V1.0 (ESP32-WROOM-32U).
 *
 * Copy this file to Configuration_local_mks_tinybee.hpp in the firmware root
 * (gitignored) or pass the values from the online configurator.
 * LocalConfiguration.hpp includes it automatically when
 * BOARD == BOARD_ESP32_MKS_TINYBEE.
 *
 * Hardware summary
 * ----------------
 *  MCU           : ESP32-WROOM-32U, 8 MB flash
 *  Board         : MKS TinyBee V1.0
 *  Stepper slot  : X  -> RA
 *  Stepper slot  : Y  -> DEC
 *  Stepper slot  : Z  -> AZ   (AutoPA)
 *  Stepper slot  : E0 -> ALT  (AutoPA)
 *  Drivers       : BTT EZ2209 V1.1 in TMC2209 UART mode
 *  UART pins     : RA GPIO17, DEC GPIO16, AZ GPIO18, ALT GPIO23 (each address 0)
 *  Optional E1   : Focus UART GPIO19 / EXP2 pin 1 IO19, address 0
 *                  (FOCUS_STEPPER_TYPE stays STEPPER_TYPE_NONE unless fitted)
 *  RA/DEC motors : STEPPERONLINE 17HM19-2004S (0.9 deg, 400 steps, 2.0 A)
 *  AZ/ALT motors : STEPPERONLINE 17ME15-1504S (0.9 deg, 400 steps, 1.5 A)
 *
 * Pin mapping lives in boards/ESP32_MKS_TINYBEE/pins_MKS_TINYBEE.hpp.
 * Wiring, DIP tables, Wi-Fi, and flashing notes: docs/MKS-TINYBEE.md
 */
#pragma once

// ── Board ─────────────────────────────────────────────────────────────────────
#define BOARD BOARD_ESP32_MKS_TINYBEE

// ── Hemisphere ────────────────────────────────────────────────────────────────
#define NORTHERN_HEMISPHERE 1

// ── Display (none) ────────────────────────────────────────────────────────────
#define DISPLAY_TYPE      DISPLAY_TYPE_NONE
#define INFO_DISPLAY_TYPE INFO_DISPLAY_TYPE_NONE

// ── Stepper motor types ───────────────────────────────────────────────────────
#define RA_STEPPER_TYPE    STEPPER_TYPE_ENABLED
#define DEC_STEPPER_TYPE   STEPPER_TYPE_ENABLED
#define AZ_STEPPER_TYPE    STEPPER_TYPE_ENABLED
#define ALT_STEPPER_TYPE   STEPPER_TYPE_ENABLED
#define FOCUS_STEPPER_TYPE STEPPER_TYPE_NONE

// ── Stepper driver types ──────────────────────────────────────────────────────
// BTT EZ2209 V1.1 leaves MS1/MS2 unconnected, so every driver is UART address 0.
// Each axis uses its own single-wire pin with a 4.7 kOhm pull-up to 3.3 V.
#define RA_DRIVER_TYPE  DRIVER_TYPE_TMC2209_UART
#define DEC_DRIVER_TYPE DRIVER_TYPE_TMC2209_UART
#define AZ_DRIVER_TYPE  DRIVER_TYPE_TMC2209_UART
#define ALT_DRIVER_TYPE DRIVER_TYPE_TMC2209_UART

#define RA_DRIVER_ADDRESS  0
#define DEC_DRIVER_ADDRESS 0
#define AZ_DRIVER_ADDRESS  0
#define ALT_DRIVER_ADDRESS 0

// ── Steps per revolution (0.9 deg motor = 400 full steps/rev) ─────────────────
#define RA_STEPPER_SPR  400
#define DEC_STEPPER_SPR 400
#define AZ_STEPPER_SPR  400
#define ALT_STEPPER_SPR 400

// ── Pulley tooth count (16T aluminium GT2) ────────────────────────────────────
#define RA_PULLEY_TEETH  16
#define DEC_PULLEY_TEETH 16
#define AZ_PULLEY_TEETH  16
#define ALT_PULLEY_TEETH 16

// ── UART microstepping (firmware sets these over UART) ───────────────────────
#define RA_SLEW_MICROSTEPPING     8
#define RA_TRACKING_MICROSTEPPING 256
#define DEC_SLEW_MICROSTEPPING    8
#define DEC_GUIDE_MICROSTEPPING   256
#define AZ_MICROSTEPPING          16
#define ALT_MICROSTEPPING         16

// ── Motor current ─────────────────────────────────────────────────────────────
// RMS ~= rating * (percent / 100) / 1.414
// RA/DEC: 2000 mA * 67% / 1.414 ~= 948 mA RMS
// AZ/ALT: 1500 mA * 62% / 1.414 ~= 658 mA RMS
#define RA_MOTOR_CURRENT_RATING       2000
#define RA_OPERATING_CURRENT_SETTING  67
#define DEC_MOTOR_CURRENT_RATING      2000
#define DEC_OPERATING_CURRENT_SETTING 67
#define AZ_MOTOR_CURRENT_RATING       1500
#define AZ_OPERATING_CURRENT_SETTING  62
#define ALT_MOTOR_CURRENT_RATING      1500
#define ALT_OPERATING_CURRENT_SETTING 62

// ── Motor direction ───────────────────────────────────────────────────────────
#define RA_INVERT_DIR  0
#define DEC_INVERT_DIR 1
#define AZ_INVERT_DIR  0
#define ALT_INVERT_DIR 0

// ── RA Hall sensor auto-home ──────────────────────────────────────────────────
// Hall sensor on the X- connector (GPIO33). Active LOW with the on-board pull-up.
#define USE_HALL_SENSOR_RA_AUTOHOME   1
#define RA_HOMING_SENSOR_PIN          33
#define RA_HOMING_SENSOR_ACTIVE_STATE LOW

// ── GPS uses GPIO16/17, which are DEC/RA UART on this build ───────────────────
#define USE_GPS 0

// ── Optional gyro on I2C (SDA GPIO21, SCL GPIO4 on EXP1) ──────────────────────
#define USE_GYRO_LEVEL 0

// ── Wi-Fi: try saved STA credentials, then fall back to AP OAT-TinyBee ────────
// Leave the station SSID empty. Save it later from the web UI; it is stored in NVS.
#define WIFI_ENABLED                    1
#define WIFI_MODE                       WIFI_MODE_ATTEMPT_INFRASTRUCTURE_FAIL_TO_AP
#define WIFI_HOSTNAME                   "OAT-TinyBee"
#define WIFI_INFRASTRUCTURE_MODE_SSID   ""
#define WIFI_INFRASTRUCTURE_MODE_WPAKEY ""
#define WIFI_AP_MODE_WPAKEY             "tinybee1"

#define TRACK_ON_BOOT 1
