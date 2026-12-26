#include "../Configuration.hpp"

#if defined(ESP32) && (BOARD == BOARD_ESP32_MKS_TINYBEE)

    #include "TinyBeeUart.hpp"

    #include <driver/gpio.h>
    #include <driver/uart.h>
    #include <esp_rom_gpio.h>
    #include <soc/gpio_pins.h>
    #include <soc/gpio_sig_map.h>
    #include <soc/gpio_struct.h>

namespace
{
constexpr uint32_t kBaud      = 57600;
constexpr uint8_t kTiedGpio13 = TINYBEE_UART_TIED_GPIO13;
constexpr uint8_t kTiedGpio14 = TINYBEE_UART_TIED_GPIO14;
constexpr uint8_t kTmcSync    = 0x05;
int8_t gActivePin             = -1;
bool gUartStarted             = false;
bool gTxPushPullActive        = false;
uint8_t gTxIndex              = 0;
uint8_t gExpectedLen          = 0;

void holdTiedPins()
{
    pinMode(kTiedGpio13, INPUT);
    pinMode(kTiedGpio14, INPUT);
}

void drainRx()
{
    while (Serial2.available() > 0)
    {
        Serial2.read();
    }
}

void setPadDriver(uint8_t pin, uint8_t openDrain)
{
    // Change only pad_driver. gpio_set_direction() would disconnect U2TXD.
    GPIO.pin[pin].pad_driver = openDrain;
}

void beginPushPullTx()
{
    if (gActivePin < 0)
    {
        return;
    }
    // TinyBee VCC_IO is +5 V. Open-drain idle is about 2.66 V, below the
    // EZ2209 HIGH threshold, so every transmitted 1 bit must be push-pull 3.3 V.
    setPadDriver(static_cast<uint8_t>(gActivePin), 0);
    gTxPushPullActive = true;
}

void finishPushPullTx()
{
    if (!gTxPushPullActive)
    {
        return;
    }

    // Default Serial2 TX buffer is FIFO-only. uart_write_bytes() returns once
    // the bytes are in the FIFO; uart_wait_tx_done() waits through the stop bit.
    // Serial2.flush() also waits on uart_ll_is_tx_idle(), including st_utx_out.
    uart_wait_tx_done(UART_NUM_2, pdMS_TO_TICKS(10));
    if (gActivePin >= 0)
    {
        setPadDriver(static_cast<uint8_t>(gActivePin), 1);
    }
    gTxPushPullActive = false;
    gTxIndex          = 0;
    gExpectedLen      = 0;
}

void noteTransmittedByte(uint8_t value)
{
    if (gTxIndex == 0)
    {
        if (value != kTmcSync)
        {
            finishPushPullTx();
            return;
        }
        gExpectedLen = 4;
        gTxIndex     = 1;
        return;
    }

    if (gTxIndex == 2)
    {
        gExpectedLen = ((value & 0x80) != 0) ? 8 : 4;
    }

    gTxIndex++;
    if (gTxIndex >= gExpectedLen)
    {
        finishPushPullTx();
    }
}

void releasePin(uint8_t pin)
{
    const gpio_num_t gpio = static_cast<gpio_num_t>(pin);
    // gpio_reset_pin selects GPIO IOMUX without the DPORT REG_WRITE assert that
    // PIN_FUNC_SELECT hits in this C++ translation unit.
    gpio_reset_pin(gpio);
    // INPUT disables the pad driver and restores SIG_GPIO_OUT_IDX, so the pin
    // stops driving the shared UART line.
    gpio_set_direction(gpio, GPIO_MODE_INPUT);
    gpio_set_pull_mode(gpio, GPIO_FLOATING);
    esp_rom_gpio_connect_out_signal(pin, SIG_GPIO_OUT_IDX, false, false);
}

void attachHalfDuplexPin(uint8_t pin)
{
    const gpio_num_t gpio = static_cast<gpio_num_t>(pin);

    // Bypass uart_set_pin()/IOMUX. Same-pin TX+RX makes uart_set_pin() attach TX
    // and then reconfigure RX on that pin, which disconnects U2TXD.
    gpio_reset_pin(gpio);
    gpio_set_level(gpio, 1);
    gpio_set_direction(gpio, GPIO_MODE_INPUT_OUTPUT_OD);
    // Internal pull-up sits in parallel with the external 4.7 kOhm pull-up.
    gpio_set_pull_mode(gpio, GPIO_PULLUP_ONLY);

    esp_rom_gpio_connect_out_signal(pin, U2TXD_OUT_IDX, false, false);
    esp_rom_gpio_connect_in_signal(pin, U2RXD_IN_IDX, false);

    // oen_sel=0 lets U2TXD own output-enable. Idle stays open-drain so the
    // EZ2209 can pull the line low for its reply.
    GPIO.func_out_sel_cfg[pin].oen_sel = 0;
    setPadDriver(pin, 1);
}

bool startSerial2()
{
    if (gUartStarted)
    {
        return true;
    }

    // Arduino-ESP32 2.x maps begin(..., -1, -1) onto default RX2/TX2 (GPIO16/17).
    Serial2.begin(kBaud, SERIAL_8N1, -1, -1);
    if (!Serial2)
    {
        return false;
    }
    Serial2.setTimeout(15);

    releasePin(TINYBEE_UART_DEC_PIN);
    releasePin(TINYBEE_UART_RA_PIN);
    esp_rom_gpio_connect_in_signal(GPIO_MATRIX_CONST_ONE_INPUT, U2RXD_IN_IDX, false);
    drainRx();

    gUartStarted = true;
    return true;
}
}  // namespace

TinyBeeHalfDuplexPort tinyBeeUartRA(TINYBEE_UART_RA_PIN);
TinyBeeHalfDuplexPort tinyBeeUartDEC(TINYBEE_UART_DEC_PIN);
TinyBeeHalfDuplexPort tinyBeeUartAZ(TINYBEE_UART_AZ_PIN);
TinyBeeHalfDuplexPort tinyBeeUartALT(TINYBEE_UART_ALT_PIN);
TinyBeeHalfDuplexPort tinyBeeUartFOCUS(TINYBEE_UART_FOCUS_PIN);

void tinyBeeHoldTiedUartPins()
{
    holdTiedPins();
}

TinyBeeHalfDuplexPort::TinyBeeHalfDuplexPort(uint8_t pin) : _pin(pin)
{
}

void TinyBeeHalfDuplexPort::begin()
{
    holdTiedPins();
    select();
    setTimeout(15);
}

void TinyBeeHalfDuplexPort::select()
{
    holdTiedPins();
    if (!startSerial2())
    {
        return;
    }
    if (gActivePin == static_cast<int8_t>(_pin))
    {
        return;
    }

    finishPushPullTx();
    Serial2.flush();
    drainRx();
    if (gActivePin >= 0)
    {
        releasePin(static_cast<uint8_t>(gActivePin));
    }

    attachHalfDuplexPin(_pin);
    gActivePin = static_cast<int8_t>(_pin);
    delayMicroseconds(100);
    drainRx();
}

int TinyBeeHalfDuplexPort::available()
{
    select();
    finishPushPullTx();
    return Serial2.available();
}

int TinyBeeHalfDuplexPort::read()
{
    select();
    finishPushPullTx();
    return Serial2.read();
}

int TinyBeeHalfDuplexPort::peek()
{
    select();
    finishPushPullTx();
    return Serial2.peek();
}

void TinyBeeHalfDuplexPort::flush()
{
    select();
    finishPushPullTx();
    Serial2.flush();
}

size_t TinyBeeHalfDuplexPort::write(uint8_t value)
{
    select();
    beginPushPullTx();
    const size_t written = Serial2.write(value);
    if (written == 1)
    {
        noteTransmittedByte(value);
    }
    else
    {
        finishPushPullTx();
    }
    return written;
}

size_t TinyBeeHalfDuplexPort::write(const uint8_t *buffer, size_t size)
{
    size_t written = 0;
    for (size_t i = 0; i < size; ++i)
    {
        if (write(buffer[i]) != 1)
        {
            break;
        }
        written++;
    }
    return written;
}

int TinyBeeHalfDuplexPort::availableForWrite()
{
    select();
    return Serial2.availableForWrite();
}

#endif
