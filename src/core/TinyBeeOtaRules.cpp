#include "TinyBeeOtaRules.hpp"

#include <string.h>

namespace oat
{
namespace core
{
namespace tinybee_ota
{
namespace
{
char toLowerAscii(char c)
{
    if (c >= 'A' && c <= 'Z')
    {
        return static_cast<char>(c - 'A' + 'a');
    }
    return c;
}
}  // namespace

bool hasBinExtension(const char *filename)
{
    if (filename == nullptr)
    {
        return false;
    }
    const size_t length = strlen(filename);
    if (length < 5)
    {
        return false;
    }
    const char *ext = filename + (length - 4);
    return ext[0] == '.' && toLowerAscii(ext[1]) == 'b' && toLowerAscii(ext[2]) == 'i' && toLowerAscii(ext[3]) == 'n';
}

bool isEsp32AppImageMagic(uint8_t firstByte)
{
    return firstByte == Esp32ImageMagic;
}

bool isUnknownSize(size_t size)
{
    return size == 0 || size == UnknownImageSize;
}

bool sizeFitsPartition(size_t size, size_t partitionSize)
{
    if (partitionSize == 0)
    {
        return false;
    }
    if (isUnknownSize(size))
    {
        return true;
    }
    return size <= partitionSize;
}

RejectReason validateStart(const char *filename, size_t declaredSize, size_t partitionSize)
{
    if (filename == nullptr || filename[0] == '\0')
    {
        return RejectReason::MissingFile;
    }
    if (!hasBinExtension(filename))
    {
        return RejectReason::BadExtension;
    }
    if (partitionSize == 0)
    {
        return RejectReason::NoPartition;
    }
    if (declaredSize != 0 && declaredSize != UnknownImageSize && declaredSize > partitionSize)
    {
        return RejectReason::TooLarge;
    }
    return RejectReason::None;
}

RejectReason validateFirstChunk(const uint8_t *data, size_t length, size_t partitionSize)
{
    if (partitionSize == 0)
    {
        return RejectReason::NoPartition;
    }
    if (data == nullptr || length == 0)
    {
        return RejectReason::Empty;
    }
    if (!isEsp32AppImageMagic(data[0]))
    {
        return RejectReason::BadMagic;
    }
    if (length > partitionSize)
    {
        return RejectReason::TooLarge;
    }
    return RejectReason::None;
}

RejectReason validateProgress(size_t bytesSoFar, size_t partitionSize)
{
    if (partitionSize == 0)
    {
        return RejectReason::NoPartition;
    }
    if (bytesSoFar == 0)
    {
        return RejectReason::Empty;
    }
    if (bytesSoFar > partitionSize)
    {
        return RejectReason::TooLarge;
    }
    return RejectReason::None;
}

RejectReason validateFinished(size_t totalSize, size_t partitionSize)
{
    return validateProgress(totalSize, partitionSize);
}

const char *rejectMessage(RejectReason reason)
{
    switch (reason)
    {
        case RejectReason::None:
            return "OK";
        case RejectReason::MissingFile:
            return "Choose an ESP32 application .bin file.";
        case RejectReason::BadExtension:
            return "Firmware must be a .bin file. Upload oat-mks-tinybee-uart-app.bin.";
        case RejectReason::Empty:
            return "Firmware file is empty.";
        case RejectReason::BadMagic:
            return "Not an ESP32 application image. Upload oat-mks-tinybee-uart-app.bin, not the merged 0x0 USB image.";
        case RejectReason::TooLarge:
            return "Firmware image is larger than the OTA app partition.";
        case RejectReason::NoPartition:
            return "No OTA app partition is available.";
    }
    return "Firmware image was rejected.";
}

}  // namespace tinybee_ota
}  // namespace core
}  // namespace oat
