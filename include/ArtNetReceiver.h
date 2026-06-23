#pragma once

#include <Arduino.h>
#include <ETH.h>
#include <IPAddress.h>

enum class IndicatorMode : uint8_t { Normal, Mute, Locate };

class ArtNetConfig;
class DmxLedMapper;

class ArtNetReceiver
{
public:
    ArtNetReceiver(uint16_t port, uint16_t universeCount, ArtNetConfig *config, DmxLedMapper *mapper,
                   int8_t locatePin = -1, bool locateActiveLow = true);

    void begin();
    void announce();
    bool poll();

private:
    static constexpr uint16_t ARTNET_MAX_PACKET_SIZE = 530;

    static constexpr uint16_t OP_POLL = 0x2000;
    static constexpr uint16_t OP_POLL_REPLY = 0x2100;
    static constexpr uint16_t OP_DMX = 0x5000;
    static constexpr uint16_t OP_SYNC = 0x5200;
    static constexpr uint16_t OP_ADDRESS = 0x6000;

    // Returns false if the packet is not a valid Art-Net header
    bool parseHeader(const uint8_t *packet, uint16_t size, uint16_t &opcode);

    void handleArtDmx(const uint8_t *packet, uint16_t size);
    void handleArtPoll(const uint8_t *packet, uint16_t size);
    void handleArtSync(const uint8_t *packet, uint16_t size);
    void handleArtAddress(const uint8_t *packet, uint16_t size);
    void sendArtPollReply(IPAddress dest);

    // After the first ArtSync, only flush on ArtSync. If more than
    // SYNC_TIMEOUT_PACKETS ArtDmx packets arrive without a following ArtSync,
    // fall back to immediate-flush mode.
    static constexpr uint16_t SYNC_TIMEOUT_PACKETS = 50;
    bool syncMode = false;
    uint16_t dmxWithoutSync = 0;

    uint16_t port;
    uint16_t universeCount;
    ArtNetConfig *config;
    DmxLedMapper *mapper;
    IndicatorMode indicatorMode = IndicatorMode::Normal;
    int8_t locatePin;
    uint8_t locateOnLevel;
    uint8_t locateOffLevel;
    uint32_t locateToggleMs = 0;
    bool locateState = false;
    void updateLocateLed();
    WiFiUDP udp;
    IPAddress senderIp;
    uint8_t packetBuffer[ARTNET_MAX_PACKET_SIZE];
};
