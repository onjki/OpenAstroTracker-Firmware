/**
 * @file tinybee_shift.hpp
 * @brief Hardware-independent 74HC595 bit packing for the MKS TinyBee V1.0.
 *
 * The TinyBee drives five stepper slots through three daisy-chained 74HC595
 * shift registers. Virtual pin numbers follow Marlin's pins_MKS_TINYBEE.h
 * (pin 128 + bit index) and the Makerbase V1.0_003 schematic:
 *
 *   bit  0  pin 128  X_EN
 *   bit  1  pin 129  X_STEP
 *   bit  2  pin 130  X_DIR
 *   bit  3  pin 131  Y_EN
 *   bit  4  pin 132  Y_STEP
 *   bit  5  pin 133  Y_DIR
 *   bit  6  pin 134  Z_EN
 *   bit  7  pin 135  Z_STEP
 *   bit  8  pin 136  Z_DIR
 *   bit  9  pin 137  E0_EN
 *   bit 10  pin 138  E0_STEP
 *   bit 11  pin 139  E0_DIR
 *   bit 12  pin 140  E1_EN
 *   bit 13  pin 141  E1_STEP
 *   bit 14  pin 142  E1_DIR
 *   bit 15  pin 143  (not connected)
 *   bit 16  pin 144  H-BED
 *   bit 17  pin 145  H-E0
 *   bit 18  pin 146  H-E1
 *   bit 19  pin 147  FAN1
 *   bit 20  pin 148  FAN2
 *   bit 21  pin 149  BEEPER
 *   bit 22  pin 150  OUT-Q150
 *   bit 23  pin 151  OUT-Q151
 *
 * This header has no Arduino dependency so native unit tests can cover the
 * mapping and the MSBFIRST byte order used when clocking the chain.
 */

#pragma once

#include <stdint.h>

namespace tinybee
{

constexpr uint8_t PIN_BASE  = 128;
constexpr uint8_t PIN_COUNT = 24;
constexpr uint8_t PIN_LAST  = static_cast<uint8_t>(PIN_BASE + PIN_COUNT - 1);

constexpr uint8_t BIT_X_EN    = 0;
constexpr uint8_t BIT_X_STEP  = 1;
constexpr uint8_t BIT_X_DIR   = 2;
constexpr uint8_t BIT_Y_EN    = 3;
constexpr uint8_t BIT_Y_STEP  = 4;
constexpr uint8_t BIT_Y_DIR   = 5;
constexpr uint8_t BIT_Z_EN    = 6;
constexpr uint8_t BIT_Z_STEP  = 7;
constexpr uint8_t BIT_Z_DIR   = 8;
constexpr uint8_t BIT_E0_EN   = 9;
constexpr uint8_t BIT_E0_STEP = 10;
constexpr uint8_t BIT_E0_DIR  = 11;
constexpr uint8_t BIT_E1_EN   = 12;
constexpr uint8_t BIT_E1_STEP = 13;
constexpr uint8_t BIT_E1_DIR  = 14;

constexpr uint8_t PIN_X_EN    = static_cast<uint8_t>(PIN_BASE + BIT_X_EN);
constexpr uint8_t PIN_X_STEP  = static_cast<uint8_t>(PIN_BASE + BIT_X_STEP);
constexpr uint8_t PIN_X_DIR   = static_cast<uint8_t>(PIN_BASE + BIT_X_DIR);
constexpr uint8_t PIN_Y_EN    = static_cast<uint8_t>(PIN_BASE + BIT_Y_EN);
constexpr uint8_t PIN_Y_STEP  = static_cast<uint8_t>(PIN_BASE + BIT_Y_STEP);
constexpr uint8_t PIN_Y_DIR   = static_cast<uint8_t>(PIN_BASE + BIT_Y_DIR);
constexpr uint8_t PIN_Z_EN    = static_cast<uint8_t>(PIN_BASE + BIT_Z_EN);
constexpr uint8_t PIN_Z_STEP  = static_cast<uint8_t>(PIN_BASE + BIT_Z_STEP);
constexpr uint8_t PIN_Z_DIR   = static_cast<uint8_t>(PIN_BASE + BIT_Z_DIR);
constexpr uint8_t PIN_E0_EN   = static_cast<uint8_t>(PIN_BASE + BIT_E0_EN);
constexpr uint8_t PIN_E0_STEP = static_cast<uint8_t>(PIN_BASE + BIT_E0_STEP);
constexpr uint8_t PIN_E0_DIR  = static_cast<uint8_t>(PIN_BASE + BIT_E0_DIR);
constexpr uint8_t PIN_E1_EN   = static_cast<uint8_t>(PIN_BASE + BIT_E1_EN);
constexpr uint8_t PIN_E1_STEP = static_cast<uint8_t>(PIN_BASE + BIT_E1_STEP);
constexpr uint8_t PIN_E1_DIR  = static_cast<uint8_t>(PIN_BASE + BIT_E1_DIR);

// Enable lines of all five driver slots. Active LOW at the driver, so the
// power-on firmware state holds every EN bit HIGH (drivers disabled).
constexpr uint32_t ENABLE_BIT_MASK = (1UL << BIT_X_EN) | (1UL << BIT_Y_EN) | (1UL << BIT_Z_EN) | (1UL << BIT_E0_EN) | (1UL << BIT_E1_EN);

constexpr uint32_t INITIAL_STATE = ENABLE_BIT_MASK;

inline bool isExpanderPin(uint8_t pin)
{
    return (pin >= PIN_BASE) && (pin <= PIN_LAST);
}

inline uint8_t bitIndex(uint8_t pin)
{
    return static_cast<uint8_t>(pin - PIN_BASE);
}

inline uint32_t withBit(uint32_t state, uint8_t bit, bool high)
{
    const uint32_t mask = (1UL << bit);
    if (high)
    {
        return state | mask;
    }
    return state & ~mask;
}

inline bool bitIsHigh(uint32_t state, uint8_t bit)
{
    return (state & (1UL << bit)) != 0;
}

/**
 * Pack a 24-bit expander word into three bytes for an MSBFIRST shift.
 *
 * The first register in the chain (U1, X/Y/Z_STEP) is the last to be clocked,
 * so byte 0 holds bits 23-16, byte 1 holds bits 15-8, and byte 2 holds bits 7-0.
 * After 24 clocks, bit 0 sits on U1 QA (X_EN), matching the schematic.
 */
inline void packShiftBytes(uint32_t state, uint8_t out[3])
{
    out[0] = static_cast<uint8_t>((state >> 16) & 0xFFu);
    out[1] = static_cast<uint8_t>((state >> 8) & 0xFFu);
    out[2] = static_cast<uint8_t>(state & 0xFFu);
}

/**
 * Software model of three daisy-chained 74HC595 devices.
 * Bytes are clocked MSBFIRST in packShiftBytes() order. Returns the 24-bit
 * word where bit 0 is U1 QA.
 */
inline uint32_t simulateShiftMsbfirst(const uint8_t bytes[3])
{
    uint32_t chain = 0;
    for (int byteIndex = 0; byteIndex < 3; ++byteIndex)
    {
        for (int bit = 7; bit >= 0; --bit)
        {
            chain = (chain << 1) | ((bytes[byteIndex] >> bit) & 0x01u);
        }
    }
    return chain & 0x00FFFFFFu;
}

}  // namespace tinybee
