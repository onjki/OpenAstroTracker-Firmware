// Tests for TinyBee browser OTA header and size checks (src/core/TinyBeeOtaRules.cpp).

#include <gtest/gtest.h>

#include "core/TinyBeeOtaRules.hpp"

namespace ota = oat::core::tinybee_ota;

TEST(TinyBeeOtaRules, bin_extension_is_case_insensitive)
{
    EXPECT_TRUE(ota::hasBinExtension("oat-mks-tinybee-uart-app.bin"));
    EXPECT_TRUE(ota::hasBinExtension("firmware.BIN"));
    EXPECT_TRUE(ota::hasBinExtension("Image.Bin"));
    EXPECT_FALSE(ota::hasBinExtension("firmware.bin.txt"));
    EXPECT_FALSE(ota::hasBinExtension("firmware"));
    EXPECT_FALSE(ota::hasBinExtension(".bin"));
    EXPECT_FALSE(ota::hasBinExtension("a.bin.bak"));
    EXPECT_FALSE(ota::hasBinExtension(""));
    EXPECT_FALSE(ota::hasBinExtension(nullptr));
}

TEST(TinyBeeOtaRules, app_image_magic_is_0xe9)
{
    EXPECT_TRUE(ota::isEsp32AppImageMagic(0xE9));
    EXPECT_FALSE(ota::isEsp32AppImageMagic(0xFF));  // merged 0x0 images start with padding
    EXPECT_FALSE(ota::isEsp32AppImageMagic(0x00));
    EXPECT_FALSE(ota::isEsp32AppImageMagic(0xE8));
}

TEST(TinyBeeOtaRules, unknown_or_fitting_size_is_accepted)
{
    EXPECT_TRUE(ota::isUnknownSize(0));
    EXPECT_TRUE(ota::isUnknownSize(ota::UnknownImageSize));
    EXPECT_FALSE(ota::isUnknownSize(1024));

    EXPECT_TRUE(ota::sizeFitsPartition(ota::UnknownImageSize, ota::DefaultOtaSlotBytes));
    EXPECT_TRUE(ota::sizeFitsPartition(0, ota::DefaultOtaSlotBytes));
    EXPECT_TRUE(ota::sizeFitsPartition(ota::DefaultOtaSlotBytes, ota::DefaultOtaSlotBytes));
    EXPECT_FALSE(ota::sizeFitsPartition(ota::DefaultOtaSlotBytes + 1, ota::DefaultOtaSlotBytes));
    EXPECT_FALSE(ota::sizeFitsPartition(1024, 0));
}

TEST(TinyBeeOtaRules, start_rejects_missing_or_non_bin_names)
{
    EXPECT_EQ(ota::validateStart(nullptr, ota::UnknownImageSize, ota::DefaultOtaSlotBytes), ota::RejectReason::MissingFile);
    EXPECT_EQ(ota::validateStart("", ota::UnknownImageSize, ota::DefaultOtaSlotBytes), ota::RejectReason::MissingFile);
    EXPECT_EQ(ota::validateStart("notes.txt", ota::UnknownImageSize, ota::DefaultOtaSlotBytes), ota::RejectReason::BadExtension);
    EXPECT_EQ(ota::validateStart("app.bin", ota::UnknownImageSize, 0), ota::RejectReason::NoPartition);
    EXPECT_EQ(ota::validateStart("app.bin", ota::DefaultOtaSlotBytes + 8, ota::DefaultOtaSlotBytes), ota::RejectReason::TooLarge);
    EXPECT_EQ(ota::validateStart("app.bin", ota::UnknownImageSize, ota::DefaultOtaSlotBytes), ota::RejectReason::None);
    EXPECT_EQ(ota::validateStart("app.bin", 0, ota::DefaultOtaSlotBytes), ota::RejectReason::None);
}

TEST(TinyBeeOtaRules, first_chunk_requires_magic_and_nonzero_length)
{
    const uint8_t app[]    = {0xE9, 0x01, 0x02};
    const uint8_t merged[] = {0xFF, 0xFF, 0xFF};
    const uint8_t empty[]  = {0xE9};

    EXPECT_EQ(ota::validateFirstChunk(app, sizeof(app), ota::DefaultOtaSlotBytes), ota::RejectReason::None);
    EXPECT_EQ(ota::validateFirstChunk(merged, sizeof(merged), ota::DefaultOtaSlotBytes), ota::RejectReason::BadMagic);
    EXPECT_EQ(ota::validateFirstChunk(empty, 0, ota::DefaultOtaSlotBytes), ota::RejectReason::Empty);
    EXPECT_EQ(ota::validateFirstChunk(nullptr, 4, ota::DefaultOtaSlotBytes), ota::RejectReason::Empty);
    EXPECT_EQ(ota::validateFirstChunk(app, sizeof(app), 0), ota::RejectReason::NoPartition);
    EXPECT_EQ(ota::validateFirstChunk(app, sizeof(app), 2), ota::RejectReason::TooLarge);
}

TEST(TinyBeeOtaRules, finished_size_must_be_nonzero_and_fit)
{
    EXPECT_EQ(ota::validateFinished(0, ota::DefaultOtaSlotBytes), ota::RejectReason::Empty);
    EXPECT_EQ(ota::validateFinished(128, ota::DefaultOtaSlotBytes), ota::RejectReason::None);
    EXPECT_EQ(ota::validateProgress(ota::DefaultOtaSlotBytes + 1, ota::DefaultOtaSlotBytes), ota::RejectReason::TooLarge);
    EXPECT_EQ(ota::validateFinished(64, 0), ota::RejectReason::NoPartition);
}

TEST(TinyBeeOtaRules, reject_messages_are_actionable)
{
    EXPECT_STREQ(ota::rejectMessage(ota::RejectReason::BadMagic),
                 "Not an ESP32 application image. Upload oat-mks-tinybee-uart-app.bin, not the merged 0x0 USB image.");
    EXPECT_STREQ(ota::rejectMessage(ota::RejectReason::BadExtension), "Firmware must be a .bin file. Upload oat-mks-tinybee-uart-app.bin.");
    EXPECT_STREQ(ota::rejectMessage(ota::RejectReason::Empty), "Firmware file is empty.");
    EXPECT_TRUE(ota::rejectMessage(ota::RejectReason::None)[0] != '\0');
}
