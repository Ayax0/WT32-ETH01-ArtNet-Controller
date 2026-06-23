#pragma once

#include <Arduino.h>

class ArtNetConfig
{
public:
    static constexpr uint8_t  DEFAULT_NET      = 0;
    static constexpr uint8_t  DEFAULT_SUBNET   = 0;
    static constexpr uint8_t  DEFAULT_UNIVERSE = 0;
    static constexpr char     DEFAULT_SHORT_NAME[] = "WT32 ArtNet";
    static constexpr char     DEFAULT_LONG_NAME[]  = "WT32-ETH01 ArtNet LED Controller";

    static constexpr uint8_t  SHORT_NAME_LEN = 18;
    static constexpr uint8_t  LONG_NAME_LEN  = 64;

    void begin();
    void save();

    uint8_t  getNet()          const { return net; }
    uint8_t  getSubnet()       const { return subnet; }
    uint8_t  getUniverse()     const { return universe; }
    uint16_t getFullUniverse() const { return (static_cast<uint16_t>(net) << 8) | (static_cast<uint16_t>(subnet) << 4) | universe; }
    const char *getShortName() const { return shortName; }
    const char *getLongName()  const { return longName; }

    void setNet(uint8_t n)      { net      = n & 0x7F; }
    void setSubnet(uint8_t s)   { subnet   = s & 0x0F; }
    void setUniverse(uint8_t u) { universe = u & 0x0F; }
    void setShortName(const char *s) { strncpy(shortName, s, SHORT_NAME_LEN - 1); shortName[SHORT_NAME_LEN - 1] = '\0'; }
    void setLongName(const char *s)  { strncpy(longName,  s, LONG_NAME_LEN  - 1); longName[LONG_NAME_LEN  - 1] = '\0'; }

private:
    static constexpr uint8_t  EEPROM_MAGIC = 0xA5;
    static constexpr uint16_t EEPROM_BASE  = 0;
    static constexpr uint16_t EEPROM_SIZE  = 4 + SHORT_NAME_LEN + LONG_NAME_LEN;

    uint8_t net      = DEFAULT_NET;
    uint8_t subnet   = DEFAULT_SUBNET;
    uint8_t universe = DEFAULT_UNIVERSE;
    char    shortName[SHORT_NAME_LEN];
    char    longName[LONG_NAME_LEN];
};
