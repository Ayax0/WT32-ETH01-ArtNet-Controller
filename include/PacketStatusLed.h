#pragma once

#include <Arduino.h>

enum class LedMode : uint8_t
{
    Normal, // blinks on relevant packet receipt
    Mute,   // always off
    Locate  // rapid flash to identify node (AcLedLocate)
};

class PacketStatusLed
{
public:
    PacketStatusLed(uint8_t pin, uint8_t onLevel, uint8_t offLevel, uint16_t pulseMs);

    void begin();
    void trigger();
    void update();
    void setMode(LedMode newMode);
    LedMode getMode() const { return mode; }

private:
    static constexpr uint16_t LOCATE_INTERVAL_MS = 100;

    uint8_t  pin;
    uint8_t  onLevel;
    uint8_t  offLevel;
    uint16_t pulseMs;
    uint32_t offAtMs;
    uint32_t locateToggleMs;
    bool     active;
    bool     locateState;
    LedMode  mode;
};
