#include <DOPLED.h>

#define LED_PIN 2
#define NUM_LEDS 25 // Number of addresses in the string, cannot exceed 256 (8 bit address)

// RGBW LEDs with a 50us timebase (as used by tested RGBW strings)
DOPLED myString(LED_PIN, 50, DOPLED::RGBW);

void setup() {
    myString.begin();
    myString.fillAll(0, 0, 0, 0);
}

void loop() {
    // Cycle the whole string through red, green, blue and white
    myString.fillAll(255, 0, 0, 0);
    delay(1000);
    myString.fillAll(0, 255, 0, 0);
    delay(1000);
    myString.fillAll(0, 0, 255, 0);
    delay(1000);
    myString.fillAll(0, 0, 0, 255);
    delay(1000);

    // Mix the white channel with a color
    myString.fillAll(255, 0, 0, 128);
    delay(1000);

    // White dot moving through a blue string
    myString.fillAll(0, 0, 255, 0);
    for (uint16_t i = 0; i < NUM_LEDS; i++) {
        myString.writePixel(i, 0, 0, 0, 255);
        delay(100);
        myString.writePixel(i, 0, 0, 255, 0);
    }
}
