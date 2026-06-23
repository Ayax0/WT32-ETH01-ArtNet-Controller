# WT32-ETH01 ArtNet LED Controller

ArtNet DMX receiver for WS2815 LED strips, running on the WT32-ETH01 (ESP32 + LAN8720 Ethernet). No WiFi needed — all communication goes through the built-in Ethernet port.

## Features

- **Art-Net 4** with 15-bit port addressing
- **Multi-universe** support — automatically spans as many universes as the LED count requires
- **ArtSync** for frame-accurate output across universes
- **ArtAddress** for remote configuration of net/subnet/universe and node name
- **ArtPoll/ArtPollReply** for auto-discovery by lighting controllers
- **Locate mode** — LED3 (GPIO5) blinks rapidly when a controller sends AcLedLocate
- **Link status** — LED4 (GPIO17) blinks while Ethernet is disconnected
- **Auto-reconnect** — broadcasts ArtPollReply on every Ethernet reconnect
- **Persistent config** — net/subnet/universe and node name stored in EEPROM

## Hardware

| Function          | GPIO | Notes                       |
| ----------------- | ---- | --------------------------- |
| WS2815 Data       | 4    | LED strip data line         |
| Locate LED (LED3) | 5    | Green, active-low, on-board |
| Link LED (LED4)   | 17   | Green, active-low, on-board |
| Ethernet          | —    | LAN8720 PHY (on-board)      |

## Configuration

Edit [`include/AppConfig.h`](include/AppConfig.h):

```cpp
namespace Config
{
  constexpr uint8_t  BRIGHTNESS = 16;    // FastLED master brightness (0–255)
  constexpr uint16_t NUM_LEDS   = 300;   // Number of WS2815 LEDs
  constexpr uint16_t UDP_PORT   = 6454;  // ArtNet port (default 6454)
}
```

The number of DMX universes is calculated automatically from `NUM_LEDS`.

### ArtNet Settings

Net, subnet, universe, short name, and long name can be changed at runtime via **ArtAddress** packets from any Art-Net controller. Changes are saved to EEPROM and persist across reboots.

Defaults: Net 0, Subnet 0, Universe 0 (= full universe address `0:0:0`).

## Build & Flash

Requires [PlatformIO](https://platformio.org/).

```bash
# Build
pio run

# Upload
pio run --target upload

# Serial monitor
pio device monitor
```

### Upload via Serial

The WT32-ETH01 has no on-board USB-to-serial. Connect a USB-UART adapter:

| Adapter | WT32-ETH01 |
| ------- | ---------- |
| TX      | RX (GPIO3) |
| RX      | TX (GPIO1) |
| GND     | GND        |

To enter flash mode: hold **IO0** low, then press **EN** (reset).

## LED Behavior

| LED  | GPIO | Connected | Disconnected   | Locate Active  |
| ---- | ---- | --------- | -------------- | -------------- |
| LED3 | 5    | Off       | Off            | Blinks rapidly |
| LED4 | 17   | Off       | Blinks (500ms) | —              |

## Protocol Details

- Supports ArtDmx, ArtPoll, ArtPollReply, ArtSync, ArtAddress
- ArtSync mode: buffers DMX data until ArtSync arrives, then flushes all at once
- Sync timeout: after 50 ArtDmx packets without ArtSync, falls back to immediate output
- ArtPollReply reports MAC, IP, port config, firmware version, and indicator state

## Dependencies

- [FastLED](https://github.com/FastLED/FastLED) (installed automatically by PlatformIO)

## License

MIT
