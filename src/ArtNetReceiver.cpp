#include <ArtNetReceiver.h>
#include <ArtNetConfig.h>
#include <DmxLedMapper.h>
#include <ETH.h>

ArtNetReceiver::ArtNetReceiver(
    uint16_t port,
    uint16_t universeCount,
    ArtNetConfig *config,
    DmxLedMapper *mapper,
    int8_t locatePin,
    bool locateActiveLow) : port(port),
                            universeCount(universeCount),
                            config(config),
                            mapper(mapper),
                            locatePin(locatePin),
                            locateOnLevel(locateActiveLow ? LOW : HIGH),
                            locateOffLevel(locateActiveLow ? HIGH : LOW)
{
}

void ArtNetReceiver::begin()
{
    if (locatePin >= 0)
    {
        pinMode(locatePin, OUTPUT);
        digitalWrite(locatePin, locateOffLevel);
    }
    udp.begin(port);
    announce();
}

void ArtNetReceiver::announce()
{
    const IPAddress ip = ETH.localIP();
    sendArtPollReply(IPAddress(ip[0], ip[1], ip[2], 255));
}

void ArtNetReceiver::updateLocateLed()
{
    if (locatePin < 0)
        return;

    if (indicatorMode == IndicatorMode::Locate)
    {
        const uint32_t now = millis();
        if (now - locateToggleMs >= 100)
        {
            locateToggleMs = now;
            locateState = !locateState;
            digitalWrite(locatePin, locateState ? locateOnLevel : locateOffLevel);
        }
    }
    else
    {
        if (locateState)
        {
            locateState = false;
            digitalWrite(locatePin, locateOffLevel);
        }
    }
}

bool ArtNetReceiver::poll()
{
    updateLocateLed();

    const int packetSize = udp.parsePacket();
    if (packetSize <= 0)
        return false;

    senderIp = udp.remoteIP();

    const int len = udp.read(packetBuffer, sizeof(packetBuffer));
    if (len <= 0)
        return false;

    uint16_t opcode;
    if (!parseHeader(packetBuffer, static_cast<uint16_t>(len), opcode))
        return false;

    switch (opcode)
    {
    case OP_DMX:
        handleArtDmx(packetBuffer, len);
        return true;
    case OP_POLL:
        handleArtPoll(packetBuffer, len);
        return true;
    case OP_SYNC:
        handleArtSync(packetBuffer, len);
        return true;
    case OP_ADDRESS:
        handleArtAddress(packetBuffer, len);
        return true;
    default:
        return false;
    }
}

bool ArtNetReceiver::parseHeader(const uint8_t *packet, uint16_t size, uint16_t &opcode)
{
    if (size < 10)
        return false;
    if (memcmp(packet, "Art-Net", 7) != 0)
        return false;
    if (packet[7] != 0x00)
        return false;
    opcode = static_cast<uint16_t>(packet[8]) | (static_cast<uint16_t>(packet[9]) << 8);
    return true;
}

// ---- ArtDmx (0x5000) -------------------------------------------------------

void ArtNetReceiver::handleArtDmx(const uint8_t *packet, uint16_t size)
{
    if (size < 18)
        return;

    const uint16_t protVer = (static_cast<uint16_t>(packet[10]) << 8) | packet[11];
    if (protVer < 14)
        return;

    // Bytes 14-15: full 15-bit universe (little-endian)
    const uint16_t universe = static_cast<uint16_t>(packet[14]) | (static_cast<uint16_t>(packet[15]) << 8);
    const uint16_t baseUniverse = config->getFullUniverse();
    if (universe < baseUniverse || universe >= baseUniverse + universeCount)
        return;

    const uint16_t dmxLength = (static_cast<uint16_t>(packet[16]) << 8) | packet[17];
    if (dmxLength > 512 || size < static_cast<uint16_t>(18 + dmxLength))
        return;

    if (mapper == nullptr)
        return;

    const uint16_t universeIndex = universe - baseUniverse;
    const uint16_t channelOffset = universeIndex * 512;
    mapper->writeChannels(channelOffset, packet + 18, dmxLength);

    if (!syncMode)
    {
        // No ArtSync seen yet (or timed out): flush immediately
        mapper->flush();
    }
    else
    {
        // ArtSync mode: count DMX packets without a following ArtSync
        if (++dmxWithoutSync >= SYNC_TIMEOUT_PACKETS)
        {
            syncMode = false;
            dmxWithoutSync = 0;
            mapper->flush();
        }
    }
}

// ---- ArtPoll (0x2000) -------------------------------------------------------

void ArtNetReceiver::handleArtPoll(const uint8_t *packet, uint16_t size)
{
    if (size < 12)
        return;

    sendArtPollReply(senderIp);
}

// ---- ArtSync (0x5200) -------------------------------------------------------

void ArtNetReceiver::handleArtSync(const uint8_t *packet, uint16_t size)
{
    // ArtSync: 14 bytes minimum (header 10 + ProtVer 2 + Aux1 + Aux2)
    if (size < 14)
        return;

    syncMode = true;
    dmxWithoutSync = 0;

    if (mapper != nullptr)
        mapper->flush();
}

// ---- ArtAddress (0x6000) ----------------------------------------------------

void ArtNetReceiver::handleArtAddress(const uint8_t *packet, uint16_t size)
{
    // ArtAddress: 107 bytes minimum
    if (size < 107)
        return;

    const uint16_t protVer = (static_cast<uint16_t>(packet[10]) << 8) | packet[11];
    if (protVer < 14)
        return;

    bool changed = false;

    // Byte 12: NetSwitch (0x00-0x7F = set net, 0x7F = no change)
    const uint8_t netSwitch = packet[12];
    if (netSwitch != 0x7F)
    {
        config->setNet(netSwitch);
        changed = true;
    }

    // Byte 104: SubSwitch (0x00-0x0F = set subnet, 0x7F = no change)
    const uint8_t subSwitch = packet[104];
    if (subSwitch != 0x7F)
    {
        config->setSubnet(subSwitch);
        changed = true;
    }

    // Bytes 100-103: SwOut[0..3]; SwOut[0] sets output port universe (0x00-0x0F, 0x7F = no change)
    const uint8_t swOut0 = packet[100];
    if (swOut0 != 0x7F)
    {
        config->setUniverse(swOut0);
        changed = true;
    }

    // Bytes 14-31: ShortName (ignored if first byte is 0x00)
    if (packet[14] != 0x00)
    {
        config->setShortName(reinterpret_cast<const char *>(&packet[14]));
        changed = true;
    }

    // Bytes 32-95: LongName (ignored if first byte is 0x00)
    if (packet[32] != 0x00)
    {
        config->setLongName(reinterpret_cast<const char *>(&packet[32]));
        changed = true;
    }

    // Byte 106: Command — indicator mode control
    const uint8_t command = packet[106];
    switch (command)
    {
    case 0x02:
        indicatorMode = IndicatorMode::Normal;
        break;
    case 0x03:
        indicatorMode = IndicatorMode::Mute;
        break;
    case 0x04:
        indicatorMode = IndicatorMode::Locate;
        break;
    default:
        break;
    }

    if (changed)
    {
        config->save();
    }

    // Always reply so the controller sees the updated state
    sendArtPollReply(senderIp);
}

// ---- ArtPollReply (0x2100) --------------------------------------------------

void ArtNetReceiver::sendArtPollReply(IPAddress dest)
{
    // ArtPollReply is a fixed 239-byte broadcast packet
    uint8_t reply[239];
    memset(reply, 0, sizeof(reply));

    // ID + OpCode
    memcpy(reply, "Art-Net", 7);
    reply[7] = 0x00;
    reply[8] = 0x00; // OpCode 0x2100 (little-endian)
    reply[9] = 0x21;

    // IP address
    const IPAddress ip = ETH.localIP();
    reply[10] = ip[0];
    reply[11] = ip[1];
    reply[12] = ip[2];
    reply[13] = ip[3];

    // Port 6454 = 0x1936 (little-endian)
    reply[14] = 0x36;
    reply[15] = 0x19;

    // Firmware version (VersInfoH, VersInfoL)
    reply[16] = 0x00;
    reply[17] = 0x01;

    // NetSwitch, SubSwitch
    reply[18] = config->getNet();
    reply[19] = config->getSubnet();

    // OemHi, OemLo (0x00FF = generic product)
    reply[20] = 0x00;
    reply[21] = 0xFF;

    // Status1: bits 7:6 = indicator state, bit 5 = flash boot, bit 4 = addr from network
    uint8_t status1 = 0x30;
    switch (indicatorMode)
    {
    case IndicatorMode::Normal:
        status1 |= 0xC0;
        break;
    case IndicatorMode::Mute:
        status1 |= 0x80;
        break;
    case IndicatorMode::Locate:
        status1 |= 0x40;
        break;
    }
    reply[23] = status1;

    // EstaMan (little-endian, 0x0000 = not registered)
    reply[24] = 0x00;
    reply[25] = 0x00;

    // ShortName (18 bytes, null-terminated)
    strncpy(reinterpret_cast<char *>(&reply[26]), config->getShortName(), 17);

    // LongName (64 bytes, null-terminated)
    strncpy(reinterpret_cast<char *>(&reply[44]), config->getLongName(), 63);

    // NodeReport (64 bytes, null-terminated)
    snprintf(reinterpret_cast<char *>(&reply[108]), 64, "#0001 [0000] OK uni=%u", config->getFullUniverse());

    // NumPorts: how many universes we expose, capped at 4 (Art-Net limit per node)
    const uint8_t numPorts = static_cast<uint8_t>(universeCount < 4 ? universeCount : 4);
    reply[172] = 0x00;
    reply[173] = numPorts;

    for (uint8_t i = 0; i < numPorts; ++i)
    {
        reply[174 + i] = 0x80;                               // PortTypes[i]: output, DMX512
        reply[182 + i] = 0x80;                               // GoodOutputA[i]: data being transmitted
        reply[190 + i] = (config->getUniverse() + i) & 0x0F; // SwOut[i]
    }

    // Style: 0x00 = StNode
    reply[200] = 0x00;

    // MAC address
    uint8_t mac[6];
    ETH.macAddress(mac);
    memcpy(&reply[201], mac, 6);

    // BindIp = same as local IP
    reply[207] = ip[0];
    reply[208] = ip[1];
    reply[209] = ip[2];
    reply[210] = ip[3];

    // BindIndex: 1 = first port
    reply[211] = 0x01;

    // Status2: 0x08 = supports 15-bit port addressing (Art-Net 4)
    reply[212] = 0x08;

    udp.beginPacket(dest, 6454);
    udp.write(reply, sizeof(reply));
    udp.endPacket();
}
