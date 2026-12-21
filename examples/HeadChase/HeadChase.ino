#include <DOPLED.h>

#define LED_PIN 2
#define NUM_LEDS 25    // Number of addresses in the string
#define ADDRESS_BITS 5 // Address bits that cover all addresses (5 bits = 0-31)

DOPLED myString(LED_PIN);

// Background colors, made of whole channels.
// DOPLED::CHANNEL_WHITE is left out: it is only for RGBW LEDs, and the
// white head is hard to see on a white background.
const uint8_t colors[] = {
    DOPLED::CHANNEL_RED,
    DOPLED::CHANNEL_GREEN,
    DOPLED::CHANNEL_BLUE,
    DOPLED::CHANNEL_RED | DOPLED::CHANNEL_GREEN, // Yellow
    DOPLED::CHANNEL_RED | DOPLED::CHANNEL_BLUE,  // Purple
};

void setup() {
    myString.begin();
    myString.fillChannels(0);
}

void loop() {
    // Move a white pixel through the string, changing the background color every pass
    for (uint8_t c = 0; c < sizeof(colors); c++) {
        for (uint8_t i = 0; i < NUM_LEDS; i++) {
            myString.fillChannelsWithHead(colors[c], i, ADDRESS_BITS);
            delay(50);
        }
    }
}
