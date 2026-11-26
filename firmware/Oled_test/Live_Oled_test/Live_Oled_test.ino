
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_INA219.h>

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64
#define OLED_ADDRESS 0x3C
#define OLED_RESET -1

Adafruit_SSD1306 display(
  SCREEN_WIDTH,
  SCREEN_HEIGHT,
  &Wire,
  OLED_RESET
);

Adafruit_INA219 ina219(0x40);

void setup() {
  Serial.begin(115200);
  Wire.begin();

  delay(500);

  // Initialize OLED
  if (!display.begin(SSD1306_SWITCHCAPVCC, OLED_ADDRESS)) {
    Serial.println("OLED initialization failed!");
    while (true) {
      delay(1000);
    }
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);
  display.setCursor(0, 10);
  display.println("ElectroLab X");
  display.setCursor(0, 30);
  display.println("Initializing...");
  display.display();

  // Initialize INA219
  if (!ina219.begin()) {
    Serial.println("INA219 initialization failed!");

    display.clearDisplay();
    display.setCursor(0, 10);
    display.println("INA219 ERROR!");
    display.display();

    while (true) {
      delay(1000);
    }
  }

  ina219.setCalibration_32V_2A();

  Serial.println("ElectroLab X");
  Serial.println("INA219 + OLED initialized!");
}

void loop() {
  // Read actual sensor values
  float busVoltage = ina219.getBusVoltage_V();
  float shuntVoltage = ina219.getShuntVoltage_mV();
  float current = ina219.getCurrent_mA();
  float power = ina219.getPower_mW();

  // Update OLED
  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println("ElectroLab X - LIVE");

  display.drawLine(0, 12, 127, 12, SSD1306_WHITE);

  display.setCursor(0, 17);
  display.print("Volt: ");
  display.print(busVoltage, 3);
  display.println(" V");

  display.setCursor(0, 27);
  display.print("Curr: ");
  display.print(current, 2);
  display.println(" mA");

  display.setCursor(0, 37);
  display.print("Power:");
  display.print(power, 1);
  display.println(" mW");

  display.setCursor(0, 47);
  display.print("Shunt:");
  display.print(shuntVoltage, 2);
  display.println(" mV");

  display.setCursor(0, 57);
  display.print("INA219 - REAL DATA");

  display.display();

  // Send readings to Serial Monitor
  Serial.print("Bus Voltage: ");
  Serial.print(busVoltage, 3);
  Serial.print(" V | Current: ");
  Serial.print(current, 2);
  Serial.print(" mA | Power: ");
  Serial.print(power, 2);
  Serial.println(" mW");

  delay(1000);
}
