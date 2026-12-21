#include <DOPLED.h>

#define LED_PIN 2
#define NUM_LEDS 25 // Number of addresses in the string

// ADDRESS_BITS sets how many address bits the comet uses (4 to 8).
// The LEDs only compare the lowest ADDRESS_BITS bits of their own address
// with the head position, so the comet repeats every 2^ADDRESS_BITS
// addresses, and its tail fades out over that same distance.
//
// Use the fewest bits that cover every address in the string:
//   up to 16 addresses: 4    up to 32: 5    up to 64: 6
//   up to 128: 7             up to 256: 8
//
// This string has 25 addresses (0-24), so 5 bits (0-31) is the right choice.
// - With 4 bits (0-15), addresses 16-24 repeat 0-8, so two comets are shown.
// - With 8 bits (0-255), the tail fades over 256 addresses, so on a short
//   string it barely fades and looks like a solid fill behind the head.
#define ADDRESS_BITS 5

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

// Move the comet along the whole string once.
// Reverse passes move towards address 0, with the tail on the higher addresses.
void pass(uint8_t color, bool whiteHead, bool reverse) {
    for (uint8_t i = 0; i < NUM_LEDS; i++) {
        const uint8_t head = reverse ? NUM_LEDS - 1 - i : i;
        myString.drawComet(color, head, ADDRESS_BITS, whiteHead, reverse);
        delay(50);
    }
}

void setup() {
    myString.begin();
}

void loop() {
    // For each color, bounce the comet there and back with a white head,
    // then there and back without one (the head shows the tail color at
    // full brightness instead).
    for (uint8_t c = 0; c < sizeof(colors); c++) {
        pass(colors[c], true, false);
        pass(colors[c], true, true);
        pass(colors[c], false, false);
        pass(colors[c], false, true);
    }
}
