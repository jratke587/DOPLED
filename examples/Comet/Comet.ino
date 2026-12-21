#include <DOPLED.h>

#define LED_PIN 2
#define NUM_LEDS 25    // Number of addresses in the string
#define ADDRESS_BITS 5 // Fewest address bits that cover all addresses (5 bits = 0-31)

DOPLED myString(LED_PIN);

// Tail colors, made of whole channels.
// DOPLED::CHANNEL_WHITE is left out: it is only for RGBW LEDs, and the
// white head is hard to see on a white tail.
const uint8_t colors[] = {
    DOPLED::CHANNEL_RED,
    DOPLED::CHANNEL_GREEN,
    DOPLED::CHANNEL_BLUE,
    DOPLED::CHANNEL_RED | DOPLED::CHANNEL_GREEN, // Yellow
    DOPLED::CHANNEL_RED | DOPLED::CHANNEL_BLUE,  // Purple
};

void setup() {
    myString.begin();
}

void loop() {
    static uint8_t color = 0;
    static bool reverse = false; // Reverse passes move towards address 0

    // Move the comet along the string, then bounce back in the next color
    for (uint8_t i = 0; i < NUM_LEDS; i++) {
        const uint8_t head = reverse ? NUM_LEDS - 1 - i : i;
        myString.drawComet(colors[color], head, ADDRESS_BITS, true, reverse);
        delay(50);
    }
    reverse = !reverse;
    color = (color + 1) % sizeof(colors);
}
