# MKS TinyBee V1.0 wiring and flashing

OpenAstroTracker firmware support for the Makerbase **MKS TinyBee V1.0**
(ESP32-WROOM-32U) printer mainboard, including 4-axis AutoPA (RA, DEC, ALT, AZ).

| Item | Value |
|---|---|
| Board ID | `BOARD_ESP32_MKS_TINYBEE` (1003) |
| PlatformIO env | `mks_tinybee` |
| Pins file | `boards/ESP32_MKS_TINYBEE/pins_MKS_TINYBEE.hpp` |
| Example config | `Configuration_local_examples/Configuration_local_mks_tinybee.hpp` |

Pin mapping was checked against the Makerbase V1.0_003 schematic, Marlin
`pins_MKS_TINYBEE.h`, and the FluidNC TinyBee notes.

## Why a shift-register layer exists

The ESP32 does not have enough free GPIOs for five STEP/DIR/EN drivers plus
heaters and fans. TinyBee routes those outputs through three daisy-chained
74HC595 registers clocked from:

| Signal | 74HC595 pin | ESP32 GPIO |
|---|---|---|
| DATA (SER) | 14 | GPIO27 |
| BCK (SRCLK) | 11 | GPIO25 |
| WS / latch (RCLK) | 12 | GPIO26 |

Firmware keeps a 24-bit shadow word. Each `digitalWrite` of a virtual pin
updates one bit and clocks the whole word out. Updates run under a spinlock so
the RA/DEC/AZ/ALT timer ISRs cannot tear a transfer. Shift-out is bit-banged
from GPIO registers (a few microseconds per update). Tracking rates are hertz
and slewing is a few kilohertz, so this stays well clear of Wi-Fi and LX200
serial work. TinyBee builds always use `NEW_STEPPER_LIB` (hardware timers on
core 1).

Virtual pin numbers match Marlin (`128 + bit index`):

| Bit | Marlin pin | Signal |
|---|---|---|
| 0 | 128 | X_EN |
| 1 | 129 | X_STEP |
| 2 | 130 | X_DIR |
| 3 | 131 | Y_EN |
| 4 | 132 | Y_STEP |
| 5 | 133 | Y_DIR |
| 6 | 134 | Z_EN |
| 7 | 135 | Z_STEP |
| 8 | 136 | Z_DIR |
| 9 | 137 | E0_EN |
| 10 | 138 | E0_STEP |
| 11 | 139 | E0_DIR |
| 12 | 140 | E1_EN |
| 13 | 141 | E1_STEP |
| 14 | 142 | E1_DIR |
| 15 | 143 | not connected |
| 16-23 | 144-151 | heaters, fans, beeper, spare outputs (held LOW) |

## Slot to axis mapping

| OAT axis | TinyBee slot | STEP | DIR | EN |
|---|---|---|---|---|
| RA | X | 129 | 130 | 128 |
| DEC | Y | 132 | 133 | 131 |
| AZ (AutoPA) | Z | 135 | 136 | 134 |
| ALT (AutoPA) | E0 | 138 | 139 | 137 |
| Focuser (optional) | E1 | 141 | 142 | 140 |

On ESP32, ALT and the focuser share one hardware stepper timer. Enable the E1
focuser when ALT is unused, or accept that those two axes cannot pulse at the
same time. AutoPA uses ALT on E0 and leaves E1 free.

Z1 and Z2 motor sockets on this board share the single Z driver. Use one AZ
motor on either Z socket.

Plug the driver modules in the orientation marked on the silkscreen. Motor
coils go to the 4-pin motor headers beside each driver.

## Direct ESP32 GPIOs

| Function | GPIO | Notes |
|---|---|---|
| USB serial TX/RX | 1 / 3 | On-board USB-UART, Meade/LX200 at 19200 baud |
| X- | 33 | RA Hall / endstop, active LOW, pull-up |
| Y- | 32 | DEC Hall / endstop, active LOW, pull-up |
| Z- | 22 | Spare active-LOW input |
| MT_DET | 35 | Input only |
| USART2 TX/RX | 17 / 16 | RA / DEC TMC UART (GPS unused on this build) |
| EXP2 IO18 / IO23 | 18 / 23 | AZ / ALT TMC UART |
| EXP2 IO19 | 19 | Optional E1 / Focus TMC UART |
| I2C SDA/SCL | 21 / 4 | EXP1 LCD_EN / LCD_RS (gyro or SSD1306) |
| TH1 / TB / TH2 | 36 / 39 / 34 | Analog inputs; TH2 shares jumper J2 with SD_DET |
| 3D Touch | 2 | Output-capable only |

GPIO25/26/27 are reserved for the shift registers. Do not reuse them.

## Drivers and DIP switches

The documented TinyBee build uses BTT EZ2209 V1.1 modules on the EZ-Driver
Connector V1.0 in TMC2209 UART mode. STEP/DIR/EN still go through the 74HC595
chain. Current, microsteps, and stealthChop/spreadCycle are set over UART.

### UART wiring

BTT EZ2209 V1.0/V1.1 leaves `MS1_AD0` and `MS2_AD1` unconnected, so every
module is locked to UART address 0. Each axis therefore uses its own
single-wire half-duplex pin. Fit an external 4.7 kOhm pull-up from each UART
pin to +3.3 V. TinyBee stepper `VCC_IO` is +5 V, and the EZ2209 `PDN_UART`
pin has a 20 kOhm pulldown, so open-drain idle sits near 2.66 V. Firmware
routes `U2TXD` and `U2RXD` onto the active pin through the GPIO matrix, drives
each TMC datagram push-pull at 3.3 V, then releases the pad to open-drain
before the driver reply. UART runs only at boot and during on-demand probes.

| Axis | Slot | TinyBee | ESP32 | Address |
|---|---|---|---|---|
| RA | X | J3 pin 6 TX2 | GPIO17 | 0 |
| DEC | Y | J3 pin 8 RX2 | GPIO16 | 0 |
| AZ | Z | EXP2 pin 2 IO18 | GPIO18 | 0 |
| ALT | E0 | EXP2 pin 6 IO23 | GPIO23 | 0 |
| Focus (optional) | E1 | EXP2 pin 1 IO19 | GPIO19 | 0 |

The default local config leaves `FOCUS_STEPPER_TYPE` as `STEPPER_TYPE_NONE`.
Enable the focuser only when a fifth EZ2209 is fitted on E1. That driver still
needs the same 4.7 kOhm pull-up from GPIO19 to +3.3 V. On ESP32, ALT and the
focuser share one hardware stepper timer, so those two axes cannot pulse at
the same time.

On MKS TinyBee V1.0_003, GPIO18 is tied to GPIO14 and GPIO23 is tied to
GPIO13. Firmware holds GPIO13 and GPIO14 as inputs so they never drive those
UART lines.

`R_SENSE` is `0.110f` for the BTT EZ2209 V1.1.

A first test with only the X/RA driver plugged in is supported. Missing
drivers are probed with a short timeout, logged, and skipped. Boot continues
and STEP/DIR motion stays enabled.

### Motor currents

| Axis | Motor | Rating | UART RMS |
|---|---|---|---|
| RA / DEC | STEPPERONLINE 17HM19-2004S, 0.9 deg, 400 step | 2.0 A | about 950 mA |
| AZ / ALT | STEPPERONLINE 17ME15-1504S, 0.9 deg, 400 step | 1.5 A | about 650 mA |

Standalone STEP/DIR modules (TMC2209 standalone, A4988, DRV8825) still work
if the local config selects those driver types. In that case microstepping
comes from the DIP switches and current comes from the module potentiometer.

## Wi-Fi, web UI, and browser OTA

Wi-Fi credentials live in ESP32 NVS, so they do not need a rebuild. Power
saving is off (`WiFi.setSleep(false)`).

On boot the firmware tries any saved station SSID for a few seconds. If none
is saved, or the join fails, it starts the fallback AP:

| Item | Value |
|---|---|
| AP SSID | `OAT-TinyBee` |
| AP password | `tinybee1` |
| AP address | `http://192.168.4.1/` |
| mDNS | `http://oat-tinybee.local/` |

The single-page UI on port 80 is branded **STELLAR // TINYBEE**. It shows the
live log, UART driver status, Wi-Fi RSSI/IP, a command box (`:GVP#`, `PROBE`,
and the rest of the Meade set), and a firmware updater (`POST /update`). A
header **Night vision** toggle switches the page to deep red observatory
colours and remembers the choice in the browser. USB serial stays at 19200
baud for Meade/OAT, so `oat-rig` over USB is unchanged.

When the board is already on the station network, Wi-Fi credentials stay
collapsed behind the header Wi-Fi pill. In fallback AP mode the Wi-Fi card
opens automatically.

**Stop motion** in the header still sends `:MT0#` then `:Q#` if you want a
manual halt. A browser firmware update does not need that click: the UI and
firmware both check that the file is an ESP32 app `.bin` (first byte `0xE9`)
before tracking is stopped or flash is erased. A merged `0x0` USB image is
rejected and tracking continues. After a verified write the page waits for
the TinyBee to reboot and come back online.

After the first USB flash, later images can be uploaded as
`oat-mks-tinybee-uart-app.bin`.

## AutoPA

With `AZ_STEPPER_TYPE` and `ALT_STEPPER_TYPE` enabled, the existing Meade
AutoPA commands work over USB or Wi-Fi (`:MAL#` / `:MAR#`, `:MAU#` / `:MAD#`,
`:Xh#` home, and the rest of the AZ/ALT set). The default `mks_tinybee`
environment enables both axes.

## Build and flash (USB)

1. Install [PlatformIO](https://platformio.org/).
2. Copy `Configuration_local_examples/Configuration_local_mks_tinybee.hpp` to
   `Configuration_local_mks_tinybee.hpp` in the firmware root and edit motor,
   DIP, and invert settings.
3. Power the board from USB for flashing. Motor power (12-24 V) is required
   before the drivers will move anything.
4. Build and upload:

```shell
pio run -e mks_tinybee
pio run -e mks_tinybee -t upload
pio device monitor -b 19200
```

The USB-UART enumerates as a serial port. If upload does not start, bridge
EXP1 `IO0` to `GND` (BOOT) while tapping RESET, then release IO0.

A merged image can also be written at offset `0x0`:

```shell
esptool.py --chip esp32 --port /dev/ttyUSB0 write_flash 0x0 oat-mks-tinybee-uart-ota-merged.bin
```

That merged file contains the bootloader, the 8 MB dual-app OTA partition
table, `boot_app0`, and the application. Later updates use the browser
Firmware Update form and `oat-mks-tinybee-uart-app.bin`. The merged image is
for USB only; the updater rejects it because it does not start with the ESP32
app magic byte.

`:XGM#` reports `ESP32` as the hardware type. AUTO_AZ_ALT appears in the same
reply when both AutoPA axes are compiled in.

## Power

- USB alone will boot the ESP32 and run serial, but the stepper drivers need
  the 12-24 V input.
- Observe polarity on the DC input. The board has reverse-polarity protection,
  but a reversed high-current supply is still a bad idea.
- Common GND between the TinyBee, Hall sensors, and any external 5 V devices.
