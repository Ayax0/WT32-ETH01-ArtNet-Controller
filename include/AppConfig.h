#pragma once

#include <Arduino.h>

namespace Config
{
  constexpr uint8_t BRIGHTNESS = 16;
  constexpr uint16_t NUM_LEDS  = 300;

  constexpr uint16_t UDP_PORT = 6454;

  constexpr const char *WIFI_SSID = "SMD";
  constexpr const char *WIFI_PASS = "smdsmdsmd";
} // namespace Config
