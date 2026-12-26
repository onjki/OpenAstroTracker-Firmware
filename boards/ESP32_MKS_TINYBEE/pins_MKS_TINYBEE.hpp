/**
 * @brief Pin configuration for the Makerbase MKS TinyBee V1.0 (ESP32-WROOM-32U).
 *
 * Hardware references:
 *   Schematic : https://github.com/makerbase-mks/MKS-TinyBee (V1.0_003)
 *   Marlin    : pins_MKS_TINYBEE.h
 *   FluidNC   : http://wiki.fluidnc.com/en/hardware/3rd-party/MKS_TinyBee
 *
 * Stepper STEP/DIR/EN signals are not ESP32 GPIOs. They are bits of a 24-bit
 * word clocked into three 74HC595 registers:
 *   DATA / SER  = GPIO27
 *   BCK  / SRCLK = GPIO25
 *   WS   / RCLK  = GPIO26
 *
 * Virtual pin numbers match Marlin (128 + shift-register bit). The expander
 * layer in src/TinyBeeExpander.cpp intercepts pinMode/digitalWrite for those
 * pins so AccelStepper and NEW_STEPPER_LIB keep using the usual pin API.
 *
 * Axis mapping (OAT axis -> TinyBee slot):
 *   X  -> RA
 *   Y  -> DEC
 *   Z  -> AZ   (AutoPA)
 *   E0 -> ALT  (AutoPA)
 *   E1 -> optional focuser
 *
 * BTT EZ2209 V1.1 leaves MS1/MS2 unconnected, so every driver is UART address 0.
 * Each axis therefore gets its own single-wire half-duplex pin, with an
 * external 4.7 kOhm pull-up to 3.3 V:
 *   RA    X   GPIO17  J3 pin 6 TX2
 *   DEC   Y   GPIO16  J3 pin 8 RX2
 *   AZ    Z   GPIO18  EXP2 pin 2 IO18  (GPIO14 is tied to GPIO18; keep GPIO14 INPUT)
 *   ALT   E0  GPIO23  EXP2 pin 6 IO23  (GPIO13 is tied to GPIO23; keep GPIO13 INPUT)
 *   FOCUS E1  GPIO19  EXP2 pin 1 IO19  (optional; focuser stays disabled by default)
 *
 * Direct ESP32 inputs useful for homing (active LOW, on-board pull-ups):
 *   X-     GPIO33  (RA Hall / endstop)
 *   Y-     GPIO32  (DEC Hall / endstop)
 *   Z-     GPIO22
 *   MT_DET GPIO35
 *
 * USB serial is USART0 (GPIO1 TX, GPIO3 RX) through the on-board USB-UART.
 */

#pragma once

#include "tinybee_shift.hpp"

// ── RA axis (X slot) ─────────────────────────────────────────────────────────
#ifndef RA_STEP_PIN
    #define RA_STEP_PIN tinybee::PIN_X_STEP
#endif
#ifndef RA_DIR_PIN
    #define RA_DIR_PIN tinybee::PIN_X_DIR
#endif
#ifndef RA_EN_PIN
    #define RA_EN_PIN tinybee::PIN_X_EN
#endif
#ifndef RA_DIAG_PIN
    #define RA_DIAG_PIN 33  // X- endstop, usable as RA Hall input
#endif

#ifndef TINYBEE_UART_RA_PIN
    #define TINYBEE_UART_RA_PIN 17
#endif
#ifndef TINYBEE_UART_DEC_PIN
    #define TINYBEE_UART_DEC_PIN 16
#endif
#ifndef TINYBEE_UART_AZ_PIN
    #define TINYBEE_UART_AZ_PIN 18
#endif
#ifndef TINYBEE_UART_ALT_PIN
    #define TINYBEE_UART_ALT_PIN 23
#endif
#ifndef TINYBEE_UART_FOCUS_PIN
    #define TINYBEE_UART_FOCUS_PIN 19
#endif
#ifndef TINYBEE_UART_TIED_GPIO13
    #define TINYBEE_UART_TIED_GPIO13 13
#endif
#ifndef TINYBEE_UART_TIED_GPIO14
    #define TINYBEE_UART_TIED_GPIO14 14
#endif
class TinyBeeHalfDuplexPort;
extern TinyBeeHalfDuplexPort tinyBeeUartRA;
extern TinyBeeHalfDuplexPort tinyBeeUartDEC;
extern TinyBeeHalfDuplexPort tinyBeeUartAZ;
extern TinyBeeHalfDuplexPort tinyBeeUartALT;
extern TinyBeeHalfDuplexPort tinyBeeUartFOCUS;

#ifndef RA_SERIAL_PORT
    #define RA_SERIAL_PORT tinyBeeUartRA
#endif
#ifndef RA_DRIVER_ADDRESS
    #define RA_DRIVER_ADDRESS 0
#endif

// ── DEC axis (Y slot) ────────────────────────────────────────────────────────
#ifndef DEC_STEP_PIN
    #define DEC_STEP_PIN tinybee::PIN_Y_STEP
#endif
#ifndef DEC_DIR_PIN
    #define DEC_DIR_PIN tinybee::PIN_Y_DIR
#endif
#ifndef DEC_EN_PIN
    #define DEC_EN_PIN tinybee::PIN_Y_EN
#endif
#ifndef DEC_DIAG_PIN
    #define DEC_DIAG_PIN 32  // Y- endstop, usable as DEC Hall input
#endif

#ifndef DEC_SERIAL_PORT
    #define DEC_SERIAL_PORT tinyBeeUartDEC
#endif
#ifndef DEC_DRIVER_ADDRESS
    #define DEC_DRIVER_ADDRESS 0
#endif

// ── AZ axis (Z slot, AutoPA) ─────────────────────────────────────────────────
#ifndef AZ_STEP_PIN
    #define AZ_STEP_PIN tinybee::PIN_Z_STEP
#endif
#ifndef AZ_DIR_PIN
    #define AZ_DIR_PIN tinybee::PIN_Z_DIR
#endif
#ifndef AZ_EN_PIN
    #define AZ_EN_PIN tinybee::PIN_Z_EN
#endif

#ifndef AZ_SERIAL_PORT
    #define AZ_SERIAL_PORT tinyBeeUartAZ
#endif
#ifndef AZ_DRIVER_ADDRESS
    #define AZ_DRIVER_ADDRESS 0
#endif

// ── ALT axis (E0 slot, AutoPA) ───────────────────────────────────────────────
#ifndef ALT_STEP_PIN
    #define ALT_STEP_PIN tinybee::PIN_E0_STEP
#endif
#ifndef ALT_DIR_PIN
    #define ALT_DIR_PIN tinybee::PIN_E0_DIR
#endif
#ifndef ALT_EN_PIN
    #define ALT_EN_PIN tinybee::PIN_E0_EN
#endif

#ifndef ALT_SERIAL_PORT
    #define ALT_SERIAL_PORT tinyBeeUartALT
#endif
#ifndef ALT_DRIVER_ADDRESS
    #define ALT_DRIVER_ADDRESS 0
#endif

// ── Optional focuser (E1 slot) ───────────────────────────────────────────────
#ifndef FOCUS_STEP_PIN
    #define FOCUS_STEP_PIN tinybee::PIN_E1_STEP
#endif
#ifndef FOCUS_DIR_PIN
    #define FOCUS_DIR_PIN tinybee::PIN_E1_DIR
#endif
#ifndef FOCUS_EN_PIN
    #define FOCUS_EN_PIN tinybee::PIN_E1_EN
#endif

#ifndef FOCUS_SERIAL_PORT
    #define FOCUS_SERIAL_PORT tinyBeeUartFOCUS
#endif
#ifndef FOCUS_DRIVER_ADDRESS
    #define FOCUS_DRIVER_ADDRESS 0
#endif

#define SW_SERIAL_UART 0

// Standalone TMC2209 cannot do 1/4 step. UART builds override microstepping
// in the local config; this default matches MS1=OFF, MS2=OFF.
#ifndef ALT_MICROSTEPPING
    #define ALT_MICROSTEPPING 8
#endif

// ── Homing / endstop GPIOs ───────────────────────────────────────────────────
#ifndef RA_HOMING_SENSOR_PIN
    #define RA_HOMING_SENSOR_PIN 33  // X-
#endif
#ifndef DEC_HOMING_SENSOR_PIN
    #define DEC_HOMING_SENSOR_PIN 32  // Y-
#endif
#ifndef TINYBEE_Z_STOP_PIN
    #define TINYBEE_Z_STOP_PIN 22
#endif
#ifndef TINYBEE_MT_DET_PIN
    #define TINYBEE_MT_DET_PIN 35
#endif

// ── GPS on USART2 (GPIO16/17 are DEC/RA UART on this build) ──────────────────
#ifndef GPS_SERIAL_PORT
    #define GPS_SERIAL_PORT Serial2
#endif
#ifndef GPS_SERIAL_TX_PIN
    #define GPS_SERIAL_TX_PIN 17
#endif
#ifndef GPS_SERIAL_RX_PIN
    #define GPS_SERIAL_RX_PIN 16
#endif

// ── I2C (gyro / SSD1306). EXP1: LCD_EN=GPIO21, LCD_RS=GPIO4 ──────────────────
#ifndef OAT_I2C_SDA_PIN
    #define OAT_I2C_SDA_PIN 21
#endif
#ifndef OAT_I2C_SCL_PIN
    #define OAT_I2C_SCL_PIN 4
#endif

// DISPLAY_TYPE_LCD_JOY_I2C_SSD1306 can use the thermistor inputs as analog pins
#ifndef LCD_KEY_SENSE_X_PIN
    #define LCD_KEY_SENSE_X_PIN 36  // TH1
#endif
#ifndef LCD_KEY_SENSE_Y_PIN
    #define LCD_KEY_SENSE_Y_PIN 39  // TB
#endif
#ifndef LCD_KEY_SENSE_PUSH_PIN
    #define LCD_KEY_SENSE_PUSH_PIN 34  // TH2, jumper J2 must not be SD_DET
#endif

// 74HC595 clock pins (occupied; do not reassign)
#define TINYBEE_SR_BCK_PIN  25
#define TINYBEE_SR_WS_PIN   26
#define TINYBEE_SR_DATA_PIN 27

#if DEBUG_SEPARATE_SERIAL == 1
    #ifndef DEBUG_SERIAL_PORT
        #error "There is no default separate serial port for the MKS TinyBee, please define DEBUG_SERIAL_PORT"
    #endif
#else
    #ifndef DEBUG_SERIAL_PORT
        #define DEBUG_SERIAL_PORT Serial
    #endif
#endif
