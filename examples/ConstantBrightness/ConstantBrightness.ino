#include <DOPLED.h>

#define LED_PIN 2
#define NUM_LEDS 25 // Number of addresses in the string, cannot exceed 256 (8 bit address)

DOPLED myString(LED_PIN);

// Color currently shown by each address
uint8_t colors[NUM_LEDS][3];

uint16_t dot = 0;
uint16_t refresh = 0;
unsigned long lastMove = 0;

void setColor(uint16_t address, uint8_t r, uint8_t g, uint8_t b) {
    colors[address][0] = r;
    colors[address][1] = g;
    colors[address][2] = b;
    myString.writePixel(address, r, g, b);
}

void setup() {
    // Pad every packet so all packets dim the LEDs by the same amount
    myString.setConstantDuty(true);
    myString.begin();

    for (uint16_t i = 0; i < NUM_LEDS; i++) {
        colors[i][0] = 0;
        colors[i][1] = 0;
        colors[i][2] = 255;
    }
    myString.fillAll(0, 0, 255);
}

void loop() {
    // Move a white dot through a blue string once per second
    if (millis() - lastMove >= 1000) {
        lastMove = millis();
        setColor(dot, 0, 0, 255);
        dot = (dot + 1) % NUM_LEDS;
        setColor(dot, 255, 255, 255);
    }

    // Keep the line busy when nothing changes by re-sending the current colors.
    // Without this the LEDs would be brighter between updates than during them.
    myString.writePixel(refresh, colors[refresh][0], colors[refresh][1], colors[refresh][2]);
    refresh = (refresh + 1) % NUM_LEDS;
}
