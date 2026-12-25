#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include "TinyBeeLog.hpp"

    #include <Arduino.h>
    #include <stdarg.h>
    #include <stdio.h>
    #include <string.h>

namespace
{
constexpr size_t kLineMax   = 160;
constexpr size_t kLineCount = 48;

struct LogLine {
    uint32_t seq;
    char text[kLineMax];
};

LogLine g_lines[kLineCount];
uint32_t g_nextSeq = 1;
size_t g_count     = 0;
size_t g_head      = 0;

void appendLine(const char *line)
{
    if (line == nullptr)
    {
        return;
    }

    LogLine &slot = g_lines[g_head];
    slot.seq      = g_nextSeq++;
    strncpy(slot.text, line, kLineMax - 1);
    slot.text[kLineMax - 1] = '\0';
    // Drop CR so a pasted serial line cannot break the web console.
    for (char *p = slot.text; *p != '\0'; ++p)
    {
        if (*p == '\r')
        {
            *p = ' ';
        }
    }

    g_head = (g_head + 1) % kLineCount;
    if (g_count < kLineCount)
    {
        g_count++;
    }
}

void formatAndAppend(const char *fmt, va_list args)
{
    char buf[kLineMax];
    vsnprintf(buf, sizeof(buf), fmt, args);
    buf[sizeof(buf) - 1] = '\0';
    appendLine(buf);
}
}  // namespace

void tinyBeeLog(const char *line)
{
    appendLine(line);
}

void tinyBeeLogf(const char *fmt, ...)
{
    va_list args;
    va_start(args, fmt);
    formatAndAppend(fmt, args);
    va_end(args);
}

void tinyBeeLogBoot(const char *line)
{
    appendLine(line);
    if (line != nullptr)
    {
        Serial.println(line);
    }
}

void tinyBeeLogBootf(const char *fmt, ...)
{
    char buf[kLineMax];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    buf[sizeof(buf) - 1] = '\0';
    tinyBeeLogBoot(buf);
}

uint32_t tinyBeeLogNewestSeq()
{
    return g_nextSeq - 1;
}

uint32_t tinyBeeLogCopySince(uint32_t fromSeq, char *out, size_t outSize)
{
    if (out == nullptr || outSize == 0)
    {
        return fromSeq;
    }
    out[0] = '\0';
    if (g_count == 0)
    {
        return fromSeq;
    }

    const size_t start = (g_head + kLineCount - g_count) % kLineCount;
    size_t used        = 0;
    uint32_t newest    = fromSeq;
    for (size_t i = 0; i < g_count; ++i)
    {
        const LogLine &slot = g_lines[(start + i) % kLineCount];
        if (slot.seq <= fromSeq)
        {
            continue;
        }
        const size_t len = strlen(slot.text);
        if (used + len + 2 >= outSize)
        {
            break;
        }
        memcpy(out + used, slot.text, len);
        used += len;
        out[used++] = '\n';
        out[used]   = '\0';
        newest      = slot.seq;
    }
    return newest;
}

#endif
