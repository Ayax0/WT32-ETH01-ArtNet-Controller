#include <Arduino.h>
#include <ESP8266WiFi.h>
#include <FastLED.h>
#include <AppConfig.h>
#include <ArtNetConfig.h>
#include <ArtNetReceiver.h>
#include <DmxLedMapper.h>
#include <PacketStatusLed.h>

#define LED_PIN D2

constexpr uint16_t TOTAL_DMX_CHANNELS = Config::NUM_LEDS * 3;
constexpr uint16_t UNIVERSE_COUNT     = (TOTAL_DMX_CHANNELS + 511) / 512;

CRGB    leds[Config::NUM_LEDS];
uint8_t dmxChannels[TOTAL_DMX_CHANNELS];

ArtNetConfig    artnetConfig;
DmxLedMapper    dmxMapper(leds, Config::NUM_LEDS, dmxChannels, TOTAL_DMX_CHANNELS);
PacketStatusLed statusLed(LED_BUILTIN, LOW, HIGH, 40);
ArtNetReceiver  artnet(Config::UDP_PORT, UNIVERSE_COUNT, &artnetConfig, &dmxMapper, &statusLed);

void setup()
{
    Serial.begin(115200);
    delay(200);

    artnetConfig.begin();

    WiFi.mode(WIFI_STA);
    WiFi.begin(Config::WIFI_SSID, Config::WIFI_PASS);

    Serial.print("Verbinde mit WLAN");
    while (WiFi.status() != WL_CONNECTED)
    {
        delay(500);
        Serial.print(".");
    }

    Serial.println();
    Serial.print("Verbunden, IP: ");
    Serial.println(WiFi.localIP());

    statusLed.begin();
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
    artnet.poll();
}
