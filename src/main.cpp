#include <Arduino.h>
#include <ETH.h>
#include <FastLED.h>
#include <AppConfig.h>
#include <ArtNetConfig.h>
#include <ArtNetReceiver.h>
#include <DmxLedMapper.h>

#define LED_PIN    4
#define LOCATE_PIN 5
#define LINK_PIN   17

constexpr uint16_t TOTAL_DMX_CHANNELS = Config::NUM_LEDS * 3;
constexpr uint16_t UNIVERSE_COUNT = (TOTAL_DMX_CHANNELS + 511) / 512;

CRGB leds[Config::NUM_LEDS];
uint8_t dmxChannels[TOTAL_DMX_CHANNELS];

ArtNetConfig artnetConfig;
DmxLedMapper dmxMapper(leds, Config::NUM_LEDS, dmxChannels, TOTAL_DMX_CHANNELS);
ArtNetReceiver artnet(Config::UDP_PORT, UNIVERSE_COUNT, &artnetConfig, &dmxMapper, LOCATE_PIN);

static volatile bool ethConnected = false;
static uint32_t linkBlinkMs = 0;
static bool linkBlinkState = false;

void onEthEvent(WiFiEvent_t event)
{
    switch (event)
    {
    case ARDUINO_EVENT_ETH_GOT_IP:
        Serial.print("Ethernet verbunden, IP: ");
        Serial.println(ETH.localIP());
        ethConnected = true;
        digitalWrite(LINK_PIN, HIGH);
        artnet.announce();
        break;
    case ARDUINO_EVENT_ETH_DISCONNECTED:
        Serial.println("Ethernet getrennt");
        ethConnected = false;
        break;
    default:
        break;
    }
}

void setup()
{
    Serial.begin(115200);
    delay(200);

    artnetConfig.begin();

    pinMode(LINK_PIN, OUTPUT);
    digitalWrite(LINK_PIN, HIGH);

    WiFi.onEvent(onEthEvent);
    ETH.begin();

    Serial.print("Warte auf Ethernet");
    while (!ethConnected)
    {
        delay(500);
        Serial.print(".");
    }
    Serial.println();
    digitalWrite(LINK_PIN, HIGH);

    artnet.begin();

    Serial.print("UDP lauscht auf Port ");
    Serial.println(Config::UDP_PORT);
    Serial.print("ArtNet Universum: ");
    Serial.println(artnetConfig.getFullUniverse());

    FastLED.addLeds<WS2812B, LED_PIN, GRB>(leds, Config::NUM_LEDS);
    FastLED.setBrightness(Config::BRIGHTNESS);
    FastLED.clear(true);
}

void loop()
{
    if (!ethConnected)
    {
        const uint32_t now = millis();
        if (now - linkBlinkMs >= 500)
        {
            linkBlinkMs = now;
            linkBlinkState = !linkBlinkState;
            digitalWrite(LINK_PIN, linkBlinkState ? LOW : HIGH);
        }
    }

    artnet.poll();
}
