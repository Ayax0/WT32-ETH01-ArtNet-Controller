#include <DmxLedMapper.h>

DmxLedMapper::DmxLedMapper(CRGB *leds, uint16_t numLeds, uint8_t *dmxChannels, uint16_t dmxChannelCount)
    : leds(leds), numLeds(numLeds), dmxChannels(dmxChannels), dmxChannelCount(dmxChannelCount)
{
    memset(dmxChannels, 0, dmxChannelCount);
}

void DmxLedMapper::writeChannels(uint16_t channelOffset, const uint8_t *data, uint16_t length)
{
    if (channelOffset >= dmxChannelCount)
        return;

    uint16_t copyLen = length;
    if (static_cast<uint32_t>(channelOffset) + copyLen > dmxChannelCount)
        copyLen = dmxChannelCount - channelOffset;

    memcpy(&dmxChannels[channelOffset], data, copyLen);
}

void DmxLedMapper::flush()
{
    for (uint16_t i = 0; i < numLeds; i++)
    {
        const uint16_t ch = i * 3;
        leds[i] = CRGB(dmxChannels[ch], dmxChannels[ch + 1], dmxChannels[ch + 2]);
    }
    FastLED.show();
}
