#include <ArtNetConfig.h>
#include <EEPROM.h>

constexpr char ArtNetConfig::DEFAULT_SHORT_NAME[];
constexpr char ArtNetConfig::DEFAULT_LONG_NAME[];

void ArtNetConfig::begin()
{
    EEPROM.begin(EEPROM_SIZE);

    if (EEPROM.read(EEPROM_BASE) != EEPROM_MAGIC)
    {
        net      = DEFAULT_NET;
        subnet   = DEFAULT_SUBNET;
        universe = DEFAULT_UNIVERSE;
        strncpy(shortName, DEFAULT_SHORT_NAME, SHORT_NAME_LEN - 1);
        shortName[SHORT_NAME_LEN - 1] = '\0';
        strncpy(longName,  DEFAULT_LONG_NAME,  LONG_NAME_LEN  - 1);
        longName[LONG_NAME_LEN - 1] = '\0';
        return;
    }

    net      = EEPROM.read(EEPROM_BASE + 1) & 0x7F;
    subnet   = EEPROM.read(EEPROM_BASE + 2) & 0x0F;
    universe = EEPROM.read(EEPROM_BASE + 3) & 0x0F;

    for (uint8_t i = 0; i < SHORT_NAME_LEN; ++i)
        shortName[i] = static_cast<char>(EEPROM.read(EEPROM_BASE + 4 + i));
    shortName[SHORT_NAME_LEN - 1] = '\0';

    for (uint8_t i = 0; i < LONG_NAME_LEN; ++i)
        longName[i] = static_cast<char>(EEPROM.read(EEPROM_BASE + 4 + SHORT_NAME_LEN + i));
    longName[LONG_NAME_LEN - 1] = '\0';
}

void ArtNetConfig::save()
{
    EEPROM.begin(EEPROM_SIZE);
    EEPROM.write(EEPROM_BASE,     EEPROM_MAGIC);
    EEPROM.write(EEPROM_BASE + 1, net);
    EEPROM.write(EEPROM_BASE + 2, subnet);
    EEPROM.write(EEPROM_BASE + 3, universe);

    for (uint8_t i = 0; i < SHORT_NAME_LEN; ++i)
        EEPROM.write(EEPROM_BASE + 4 + i, static_cast<uint8_t>(shortName[i]));

    for (uint8_t i = 0; i < LONG_NAME_LEN; ++i)
        EEPROM.write(EEPROM_BASE + 4 + SHORT_NAME_LEN + i, static_cast<uint8_t>(longName[i]));

    EEPROM.commit();
}
