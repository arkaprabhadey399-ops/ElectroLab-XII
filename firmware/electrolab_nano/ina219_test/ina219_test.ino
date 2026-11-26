
#include <Wire.h>
#include <Adafruit_INA219.h>

// INA219 detected at I2C address 0x40
Adafruit_INA219 ina219(0x40);

void setup() {
    Serial.begin(115200);
    Wire.begin();

    delay(1000);

    Serial.println("======================");
    Serial.println("ElectroLab X");
    Serial.println("INA219 SENSOR TEST");
    Serial.println("======================");

    if (!ina219.begin()) {
        Serial.println("ERROR: INA219 not found!");

        while (true) {
            delay(1000);
        }
    }

    // Standard calibration for up to approximately 2A.
    ina219.setCalibration_32V_2A();

    Serial.println("INA219 initialized successfully!");
    Serial.println("Measurement terminals are not connected.");
    Serial.println("Electrical readings are not yet validated.");
    Serial.println();
}

void loop() {
    float busVoltage = ina219.getBusVoltage_V();
    float shuntVoltage = ina219.getShuntVoltage_mV();
    float current = ina219.getCurrent_mA();
    float power = ina219.getPower_mW();

    Serial.println("------------------------");

    Serial.print("Bus Voltage: ");
    Serial.print(busVoltage, 3);
    Serial.println(" V");

    Serial.print("Shunt Voltage: ");
    Serial.print(shuntVoltage, 3);
    Serial.println(" mV");

    Serial.print("Current: ");
    Serial.print(current, 3);
    Serial.println(" mA");

    Serial.print("Power: ");
    Serial.print(power, 3);
    Serial.println(" mW");

    Serial.println("------------------------");
    Serial.println();

    delay(1000);
}
