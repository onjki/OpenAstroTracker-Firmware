#include <gtest/gtest.h>
#include "boards/ESP32_MKS_TINYBEE/tinybee_shift.hpp"

using namespace tinybee;

TEST(TinyBeeShift, ExpanderPinRange)
{
    EXPECT_FALSE(isExpanderPin(33));
    EXPECT_FALSE(isExpanderPin(127));
    EXPECT_TRUE(isExpanderPin(128));
    EXPECT_TRUE(isExpanderPin(142));
    EXPECT_TRUE(isExpanderPin(151));
    EXPECT_FALSE(isExpanderPin(152));
}

TEST(TinyBeeShift, MarlinVirtualPinsMatchSchematicBits)
{
    EXPECT_EQ(PIN_X_EN, 128);
    EXPECT_EQ(PIN_X_STEP, 129);
    EXPECT_EQ(PIN_X_DIR, 130);
    EXPECT_EQ(PIN_Y_EN, 131);
    EXPECT_EQ(PIN_Y_STEP, 132);
    EXPECT_EQ(PIN_Y_DIR, 133);
    EXPECT_EQ(PIN_Z_EN, 134);
    EXPECT_EQ(PIN_Z_STEP, 135);
    EXPECT_EQ(PIN_Z_DIR, 136);
    EXPECT_EQ(PIN_E0_EN, 137);
    EXPECT_EQ(PIN_E0_STEP, 138);
    EXPECT_EQ(PIN_E0_DIR, 139);
    EXPECT_EQ(PIN_E1_EN, 140);
    EXPECT_EQ(PIN_E1_STEP, 141);
    EXPECT_EQ(PIN_E1_DIR, 142);

    EXPECT_EQ(bitIndex(PIN_X_EN), BIT_X_EN);
    EXPECT_EQ(bitIndex(PIN_Z_STEP), BIT_Z_STEP);
    EXPECT_EQ(bitIndex(PIN_E0_DIR), BIT_E0_DIR);
    EXPECT_EQ(bitIndex(PIN_E1_EN), BIT_E1_EN);
}

TEST(TinyBeeShift, AxisSlotMapping)
{
    // X=RA, Y=DEC, Z=AZ, E0=ALT, E1=focuser
    EXPECT_EQ(PIN_X_STEP, 129);
    EXPECT_EQ(PIN_Y_STEP, 132);
    EXPECT_EQ(PIN_Z_STEP, 135);
    EXPECT_EQ(PIN_E0_STEP, 138);
    EXPECT_EQ(PIN_E1_STEP, 141);
}

TEST(TinyBeeShift, InitialStateDisablesEveryDriver)
{
    EXPECT_TRUE(bitIsHigh(INITIAL_STATE, BIT_X_EN));
    EXPECT_TRUE(bitIsHigh(INITIAL_STATE, BIT_Y_EN));
    EXPECT_TRUE(bitIsHigh(INITIAL_STATE, BIT_Z_EN));
    EXPECT_TRUE(bitIsHigh(INITIAL_STATE, BIT_E0_EN));
    EXPECT_TRUE(bitIsHigh(INITIAL_STATE, BIT_E1_EN));
    EXPECT_FALSE(bitIsHigh(INITIAL_STATE, BIT_X_STEP));
    EXPECT_FALSE(bitIsHigh(INITIAL_STATE, BIT_E1_DIR));
}

TEST(TinyBeeShift, WithBitSetsAndClearsWithoutTouchingNeighbours)
{
    uint32_t state = INITIAL_STATE;
    state          = withBit(state, BIT_X_STEP, true);
    EXPECT_TRUE(bitIsHigh(state, BIT_X_STEP));
    EXPECT_TRUE(bitIsHigh(state, BIT_X_EN));
    EXPECT_FALSE(bitIsHigh(state, BIT_X_DIR));

    state = withBit(state, BIT_X_EN, false);
    EXPECT_FALSE(bitIsHigh(state, BIT_X_EN));
    EXPECT_TRUE(bitIsHigh(state, BIT_X_STEP));
}

TEST(TinyBeeShift, PackShiftBytesPutsBit0InLastByteLsb)
{
    uint8_t bytes[3] = {0, 0, 0};
    packShiftBytes(1UL << BIT_X_EN, bytes);
    EXPECT_EQ(bytes[0], 0);
    EXPECT_EQ(bytes[1], 0);
    EXPECT_EQ(bytes[2], 0x01);

    packShiftBytes(1UL << BIT_Z_DIR, bytes);
    EXPECT_EQ(bytes[0], 0);
    EXPECT_EQ(bytes[1], 0x01);  // bit 8
    EXPECT_EQ(bytes[2], 0);

    packShiftBytes(1UL << 23, bytes);
    EXPECT_EQ(bytes[0], 0x80);
    EXPECT_EQ(bytes[1], 0);
    EXPECT_EQ(bytes[2], 0);
}

TEST(TinyBeeShift, MsbfirstChainPlacesBit0OnFirstRegisterQa)
{
    uint32_t state = 0;
    state          = withBit(state, BIT_X_EN, true);
    state          = withBit(state, BIT_Y_STEP, true);
    state          = withBit(state, BIT_Z_DIR, true);
    state          = withBit(state, BIT_E0_EN, true);
    state          = withBit(state, BIT_E1_DIR, true);
    state          = withBit(state, 23, true);

    uint8_t bytes[3];
    packShiftBytes(state, bytes);
    const uint32_t latched = simulateShiftMsbfirst(bytes);

    EXPECT_EQ(latched, state);
    EXPECT_TRUE(bitIsHigh(latched, BIT_X_EN));
    EXPECT_TRUE(bitIsHigh(latched, BIT_Y_STEP));
    EXPECT_TRUE(bitIsHigh(latched, BIT_Z_DIR));
    EXPECT_TRUE(bitIsHigh(latched, BIT_E0_EN));
    EXPECT_TRUE(bitIsHigh(latched, BIT_E1_DIR));
    EXPECT_TRUE(bitIsHigh(latched, 23));
    EXPECT_FALSE(bitIsHigh(latched, BIT_X_STEP));
}

TEST(TinyBeeShift, FullEnableMaskRoundTrip)
{
    uint8_t bytes[3];
    packShiftBytes(INITIAL_STATE, bytes);
    EXPECT_EQ(simulateShiftMsbfirst(bytes), INITIAL_STATE);
}
