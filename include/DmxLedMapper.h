#pragma once

#include <Arduino.h>
#include <FastLED.h>

class DmxLedMapper
{
public:
    DmxLedMapper(CRGB *leds, uint16_t numLeds, uint8_t *dmxChannels, uint16_t dmxChannelCount);

    // Write DMX data at the given absolute channel offset into the buffer
    void writeChannels(uint16_t channelOffset, const uint8_t *data, uint16_t length);

    // Push the current buffer to the LED strip (called on ArtSync)
    void flush();

private:
    CRGB    *leds;
    uint16_t numLeds;
    uint8_t *dmxChannels;
    uint16_t dmxChannelCount;
};
