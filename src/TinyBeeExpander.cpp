#include "../Configuration.hpp"
#include "TinyBeeExpander.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include "../boards/ESP32_MKS_TINYBEE/tinybee_shift.hpp"

    #include <soc/gpio_struct.h>
    #include <xtensa/hal.h>

extern "C" void __real_pinMode(uint8_t pin, uint8_t mode);
extern "C" void __real_digitalWrite(uint8_t pin, uint8_t val);
extern "C" int __real_digitalRead(uint8_t pin);
extern "C" void __real___pinMode(uint8_t pin, uint8_t mode);
extern "C" void __real___digitalWrite(uint8_t pin, uint8_t val);
extern "C" int __real___digitalRead(uint8_t pin);

namespace tinybee
{
namespace
{
portMUX_TYPE gMux        = portMUX_INITIALIZER_UNLOCKED;
volatile uint32_t gState = INITIAL_STATE;
volatile bool gReady     = false;

// ~80 ns at 240 MHz. 74HC595 at 3.3 V is comfortable well below 10 MHz.
inline void IRAM_ATTR shortDelay()
{
    const uint32_t start = xthal_get_ccount();
    while ((xthal_get_ccount() - start) < 20u)
    {
    }
}

inline void IRAM_ATTR gpioHigh(uint8_t pin)
{
    GPIO.out_w1ts = (1UL << pin);
}

inline void IRAM_ATTR gpioLow(uint8_t pin)
{
    GPIO.out_w1tc = (1UL << pin);
}

// Clock 24 bits MSBFIRST: bit 23 first, bit 0 last, then rising-edge latch.
void IRAM_ATTR shiftOutState(uint32_t state)
{
    gpioLow(TINYBEE_SR_WS_PIN);

    for (int bit = 23; bit >= 0; --bit)
    {
        if ((state & (1UL << bit)) != 0)
        {
            gpioHigh(TINYBEE_SR_DATA_PIN);
        }
        else
        {
            gpioLow(TINYBEE_SR_DATA_PIN);
        }
        shortDelay();
        gpioHigh(TINYBEE_SR_BCK_PIN);
        shortDelay();
        gpioLow(TINYBEE_SR_BCK_PIN);
    }

    shortDelay();
    gpioHigh(TINYBEE_SR_WS_PIN);
    shortDelay();
    gpioLow(TINYBEE_SR_WS_PIN);
}

void IRAM_ATTR lock()
{
    if (xPortInIsrContext())
    {
        portENTER_CRITICAL_ISR(&gMux);
    }
    else
    {
        portENTER_CRITICAL(&gMux);
    }
}

void IRAM_ATTR unlock()
{
    if (xPortInIsrContext())
    {
        portEXIT_CRITICAL_ISR(&gMux);
    }
    else
    {
        portEXIT_CRITICAL(&gMux);
    }
}
}  // namespace

void begin()
{
    if (gReady)
    {
        return;
    }

    // Use the real GPIO API so the wrap cannot recurse during bring-up.
    __real___pinMode(TINYBEE_SR_BCK_PIN, OUTPUT);
    __real___pinMode(TINYBEE_SR_WS_PIN, OUTPUT);
    __real___pinMode(TINYBEE_SR_DATA_PIN, OUTPUT);
    // V1.0_003 ties GPIO14 to GPIO18 and GPIO13 to GPIO23. Keep both high-Z.
    __real___pinMode(13, INPUT);
    __real___pinMode(14, INPUT);
    __real___digitalWrite(TINYBEE_SR_BCK_PIN, LOW);
    __real___digitalWrite(TINYBEE_SR_WS_PIN, LOW);
    __real___digitalWrite(TINYBEE_SR_DATA_PIN, LOW);

    gState = INITIAL_STATE;
    shiftOutState(gState);
    gReady = true;
}

bool ready()
{
    return gReady;
}

void IRAM_ATTR writePin(uint8_t pin, uint8_t value)
{
    if (!isExpanderPin(pin))
    {
        return;
    }
    if (!gReady)
    {
        // begin() talks to the Arduino GPIO API and must stay off the ISR path.
        if (xPortInIsrContext())
        {
            return;
        }
        begin();
    }

    lock();
    gState = withBit(gState, bitIndex(pin), value != LOW);
    shiftOutState(gState);
    unlock();
}

int IRAM_ATTR readPin(uint8_t pin)
{
    if (!isExpanderPin(pin))
    {
        return LOW;
    }
    return bitIsHigh(gState, bitIndex(pin)) ? HIGH : LOW;
}

}  // namespace tinybee

static void handlePinMode(uint8_t pin, uint8_t mode, void (*realPinMode)(uint8_t, uint8_t))
{
    if (tinybee::isExpanderPin(pin))
    {
        tinybee::begin();
        (void) mode;
        return;
    }
    realPinMode(pin, mode);
}

static void IRAM_ATTR handleDigitalWrite(uint8_t pin, uint8_t val, void (*realDigitalWrite)(uint8_t, uint8_t))
{
    if (tinybee::isExpanderPin(pin))
    {
        tinybee::writePin(pin, val);
        return;
    }
    realDigitalWrite(pin, val);
}

static int IRAM_ATTR handleDigitalRead(uint8_t pin, int (*realDigitalRead)(uint8_t))
{
    if (tinybee::isExpanderPin(pin))
    {
        return tinybee::readPin(pin);
    }
    return realDigitalRead(pin);
}

extern "C" void __wrap_pinMode(uint8_t pin, uint8_t mode)
{
    handlePinMode(pin, mode, __real_pinMode);
}

extern "C" void IRAM_ATTR __wrap_digitalWrite(uint8_t pin, uint8_t val)
{
    handleDigitalWrite(pin, val, __real_digitalWrite);
}

extern "C" int IRAM_ATTR __wrap_digitalRead(uint8_t pin)
{
    return handleDigitalRead(pin, __real_digitalRead);
}

extern "C" void __wrap___pinMode(uint8_t pin, uint8_t mode)
{
    handlePinMode(pin, mode, __real___pinMode);
}

extern "C" void IRAM_ATTR __wrap___digitalWrite(uint8_t pin, uint8_t val)
{
    handleDigitalWrite(pin, val, __real___digitalWrite);
}

extern "C" int IRAM_ATTR __wrap___digitalRead(uint8_t pin)
{
    return handleDigitalRead(pin, __real___digitalRead);
}

#endif
