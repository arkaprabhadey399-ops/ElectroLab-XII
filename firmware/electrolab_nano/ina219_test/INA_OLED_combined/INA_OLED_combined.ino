
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_RESET -1
#define OLED_ADDRESS 0x3C

Adafruit_SSD1306 display(
    SCREEN_WIDTH,
    SCREEN_HEIGHT,
    &Wire,
    OLED_RESET
);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    delay(1000);

    Serial.println("ElectroLab X - OLED Test");

    if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
        Serial.println("OLED initialization failed!");
        while (true) {
            delay(1000);
        }
    }

    Serial.println("OLED initialized successfully!");

    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    display.setTextSize(2);
    display.setCursor(0, 0);
    display.println("ElectroLab");

    display.setCursor(0, 20);
    display.println("X");

    display.setTextSize(1);
    display.setCursor(0, 46);
    display.println("OLED Test: SUCCESS");

    display.display();
}

void loop() {
    // Display remains on.
}

