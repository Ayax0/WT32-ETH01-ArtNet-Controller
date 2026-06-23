#include <PacketStatusLed.h>

PacketStatusLed::PacketStatusLed(uint8_t pin, uint8_t onLevel, uint8_t offLevel, uint16_t pulseMs)
    : pin(pin), onLevel(onLevel), offLevel(offLevel), pulseMs(pulseMs),
      offAtMs(0), locateToggleMs(0), active(false), locateState(false), mode(LedMode::Normal)
{
}

void PacketStatusLed::begin()
{
    pinMode(pin, OUTPUT);
    digitalWrite(pin, offLevel);
    active = false;
    offAtMs = 0;
    mode = LedMode::Normal;
}

void PacketStatusLed::setMode(LedMode newMode)
{
    mode = newMode;
    active = false;

    if (mode == LedMode::Locate)
    {
        locateToggleMs = millis();
        locateState = true;
        digitalWrite(pin, onLevel);
    }
    else
    {
        digitalWrite(pin, offLevel);
    }
}

void PacketStatusLed::trigger()
{
    if (mode != LedMode::Normal)
        return;

    digitalWrite(pin, onLevel);
    offAtMs = millis() + pulseMs;
    active = true;
}

void PacketStatusLed::update()
{
    if (mode == LedMode::Locate)
    {
        const uint32_t now = millis();
        if ((now - locateToggleMs) >= LOCATE_INTERVAL_MS)
        {
            locateToggleMs = now;
            locateState = !locateState;
            digitalWrite(pin, locateState ? onLevel : offLevel);
        }
        return;
    }

    if (mode == LedMode::Mute)
        return;

    // Normal mode: turn off after pulse duration
    if (!active)
        return;

    if (static_cast<int32_t>(millis() - offAtMs) >= 0)
    {
        digitalWrite(pin, offLevel);
        active = false;
    }
}
