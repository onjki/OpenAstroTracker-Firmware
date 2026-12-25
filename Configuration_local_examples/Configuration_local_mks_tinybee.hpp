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
 *  MCU           : ESP32-WROOM-32U
 *  Board         : MKS TinyBee V1.0
 *  Stepper slot  : X  -> RA
 *  Stepper slot  : Y  -> DEC
 *  Stepper slot  : Z  -> AZ   (AutoPA)
 *  Stepper slot  : E0 -> ALT  (AutoPA)
 *  Stepper slot  : E1 -> optional focuser (disabled below)
 *  Drivers       : TMC2209 / A4988 / DRV8825 in STEP/DIR, DIP microstepping
 *  RA homing     : Hall sensor on GPIO33 (X-)
 *
 * Pin mapping lives in boards/ESP32_MKS_TINYBEE/pins_MKS_TINYBEE.hpp.
 * Wiring, DIP tables, and flashing notes: docs/MKS-TINYBEE.md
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
// Standalone STEP/DIR. Switch to DRIVER_TYPE_TMC2209_UART only after the
// USART2 bodge described in docs/MKS-TINYBEE.md.
#define RA_DRIVER_TYPE  DRIVER_TYPE_TMC2209_STANDALONE
#define DEC_DRIVER_TYPE DRIVER_TYPE_TMC2209_STANDALONE
#define AZ_DRIVER_TYPE  DRIVER_TYPE_TMC2209_STANDALONE
#define ALT_DRIVER_TYPE DRIVER_TYPE_TMC2209_STANDALONE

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

// ── Microstepping (must match the DIP switches) ───────────────────────────────
// Standalone drivers cannot change microstepping at runtime, so RA tracking
// and DEC guiding use the same value as slewing.
// TMC2209: MS1=ON, MS2=ON, MS3=OFF -> 16 microsteps (interpolated to 256).
#define RA_SLEW_MICROSTEPPING  16
#define DEC_SLEW_MICROSTEPPING 16
#define AZ_MICROSTEPPING       16
#define ALT_MICROSTEPPING      16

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

// ── Optional GPS on USART2 (TX GPIO17, RX GPIO16) ─────────────────────────────
// Do not enable GPS and TMC UART at the same time: both use Serial2.
#define USE_GPS 0

// ── Optional gyro on I2C (SDA GPIO21, SCL GPIO4 on EXP1) ──────────────────────
#define USE_GYRO_LEVEL 0

// ── Wi-Fi (ESP32). Leave keys empty in a shared tree; OATControl can set them.
#define WIFI_ENABLED 0
#define WIFI_MODE    WIFI_MODE_DISABLED

#define TRACK_ON_BOOT 1
