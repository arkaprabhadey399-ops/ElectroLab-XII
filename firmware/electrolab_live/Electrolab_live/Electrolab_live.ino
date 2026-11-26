
#include <Arduino.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_INA219.h>

// -------------------------------
// ELECTROLAB X - LIVE FIRMWARE
// -------------------------------

#define OLED_WIDTH 128
#define OLED_HEIGHT 64
#define OLED_ADDRESS 0x3C
#define INA_ADDRESS 0x40
#define OLED_RESET -1

const unsigned long SAMPLE_INTERVAL_MS = 500;

Adafruit_SSD1306 display(
  OLED_WIDTH,
  OLED_HEIGHT,
  &Wire,
  OLED_RESET
);

Adafruit_INA219 ina219(INA_ADDRESS);

unsigned long lastSampleMs = 0;
unsigned long sequenceNumber = 0;

bool oledReady = false;
bool inaReady = false;

// -------------------------------
// DISPLAY ERROR
// -------------------------------

void showSensorError() {
  if (!oledReady) {
    return;
  }

  display.clearDisplay();
  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(F("ElectroLab X"));

  display.drawLine(
    0, 12, 127, 12, SSD1306_WHITE
  );

  display.setCursor(0, 24);
  display.println(F("INA219 ERROR"));

  display.setCursor(0, 40);
  display.println(F("Check sensor wiring"));

  display.display();
}

// -------------------------------
// SERIAL ERROR PACKET
// -------------------------------

void sendSensorError(unsigned long now) {
  Serial.print(
    F("{\"version\":1,\"kind\":\"error\",\"uptime_ms\":")
  );

  Serial.print(now);

  Serial.println(
    F(",\"code\":\"INA219_NOT_FOUND\"}")
  );
}

// -------------------------------
// OLED LIVE MEASUREMENTS
// -------------------------------

void updateOLED(
  float voltage,
  float current,
  float power,
  float shunt
) {
  if (!oledReady) {
    return;
  }

  display.clearDisplay();

  display.setTextColor(SSD1306_WHITE);
  display.setTextSize(1);

  display.setCursor(0, 0);
  display.println(F("ElectroLab X - LIVE"));

  display.drawLine(
    0, 12, 127, 12, SSD1306_WHITE
  );

  display.setCursor(0, 17);
  display.print(F("Bus V: "));
  display.print(voltage, 3);
  display.println(F(" V"));

  display.setCursor(0, 27);
  display.print(F("Current:"));
  display.print(current, 2);
  display.println(F(" mA"));

  display.setCursor(0, 37);
  display.print(F("Power:  "));
  display.print(power, 1);
  display.println(F(" mW"));

  display.setCursor(0, 47);
  display.print(F("Shunt:  "));
  display.print(shunt, 2);
  display.println(F(" mV"));

  display.setCursor(0, 57);
  display.println(F("SOURCE: REAL INA219"));

  display.display();
}

// -------------------------------
// JSON SERIAL TRANSMISSION
// -------------------------------

void sendJSON(
  unsigned long now,
  float voltage,
  float shunt,
  float current
) {
  Serial.print(
    F("{\"version\":1,\"kind\":\"sample\",\"seq\":")
  );

  Serial.print(sequenceNumber++);

  Serial.print(F(",\"uptime_ms\":"));
  Serial.print(now);

  Serial.print(F(",\"bus_voltage_v\":"));
  Serial.print(voltage, 3);

  Serial.print(F(",\"shunt_voltage_mv\":"));
  Serial.print(shunt, 3);

  Serial.print(F(",\"current_ma\":"));
  Serial.print(current, 3);

  Serial.println(
    F(",\"source\":\"ARDUINO_LIVE\",\"simulated\":false}")
  );
}

// -------------------------------
// INITIALIZATION
// -------------------------------

void setup() {
  Serial.begin(115200);
  Wire.begin();

  pinMode(LED_BUILTIN, OUTPUT);

  oledReady = display.begin(
    SSD1306_SWITCHCAPVCC,
    OLED_ADDRESS
  );

  if (oledReady) {
    display.clearDisplay();
    display.setTextColor(SSD1306_WHITE);

    display.setCursor(0, 10);
    display.println(F("ElectroLab X"));

    display.setCursor(0, 28);
    display.println(F("LIVE firmware"));

    display.setCursor(0, 46);
    display.println(F("Initializing..."));

    display.display();
  }

  inaReady = ina219.begin();

  if (inaReady) {
    ina219.setCalibration_32V_2A();
  } else {
    showSensorError();
  }
}

// -------------------------------
// MAIN LOOP
// -------------------------------

void loop() {
  unsigned long now = millis();

  if (now - lastSampleMs < SAMPLE_INTERVAL_MS) {
    return;
  }

  lastSampleMs = now;

  // Confirm that the INA219 responds.
  Wire.beginTransmission(INA_ADDRESS);

  if (Wire.endTransmission() != 0) {
    inaReady = false;
    showSensorError();
    sendSensorError(now);
    return;
  }

  // Reinitialize if the sensor was missing.
  if (!inaReady) {
    inaReady = ina219.begin();

    if (!inaReady) {
      showSensorError();
      sendSensorError(now);
      return;
    }

    ina219.setCalibration_32V_2A();
  }

  // REAL SENSOR MEASUREMENTS
  float busVoltage = ina219.getBusVoltage_V();
  float shuntVoltage = ina219.getShuntVoltage_mV();
  float current = ina219.getCurrent_mA();
  float power = ina219.getPower_mW();

  // Reject invalid readings.
  if (
    isnan(busVoltage) ||
    isnan(shuntVoltage) ||
    isnan(current) ||
    isnan(power) ||
    isinf(busVoltage) ||
    isinf(shuntVoltage) ||
    isinf(current) ||
    isinf(power) ||
    busVoltage < 0
  ) {
    showSensorError();
    sendSensorError(now);
    return;
  }

  // Update physical display.
  updateOLED(
    busVoltage,
    current,
    power,
    shuntVoltage
  );

  // Transmit real data to Python.
  sendJSON(
    now,
    busVoltage,
    shuntVoltage,
    current
  );

  digitalWrite(
    LED_BUILTIN,
    !digitalRead(LED_BUILTIN)
  );
}
