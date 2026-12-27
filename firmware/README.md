# Firmware

[air_quality_controller.ino](air_quality_controller/air_quality_controller.ino) is the sole maintained Arduino sketch. The pin map is based on the confirmed physical prototype.

## Pin mapping

| Peripheral | Uno R3 pin |
| --- | --- |
| MQ-2 analog output | A1 |
| MQ-7 analog output | A0 |
| MQ-135 analog output | A2 |
| DHT22 data | D7 |
| Fan switching driver control | D3 (PWM) |
| Servo signal | D4 |
| Active buzzer control | D9 |
| Green LED | D12 |
| Blue LED | D11 |
| Red LED | D10 |
| 20×4 I2C LCD | A4 SDA, A5 SCL; address 0x27 |

## Thresholds

All thresholds are raw averaged 10-bit ADC counts (0–1023), not ppm.

| Channel | Warning on | Critical on | Warning release | Critical release |
| --- | ---: | ---: | ---: | ---: |
| MQ-2 | 250 | 450 | Below 230 | Below 430 |
| MQ-7 | 150 | 300 | Below 130 | Below 280 |
| MQ-135 | 300 | 600 | Below 280 | Below 580 |

Each channel retains its own state within the hysteresis band. Maximum severity determines the system state. Temperature and humidity are telemetry only. The 60-second startup display is a demonstration delay, not a sensor preconditioning or calibration procedure.

An active-high DC buzzer is used, avoiding the Uno Timer2 conflict between `tone()` and D3 PWM. The warning duty cycle is 127/255; this does **not** imply 50% measured fan speed. Critical-to-warning transitions retain ventilation and the open-window command. The servo is detached after one second; mechanical position retention is unverified. The critical buzzer persists intermittently until critical clears.

## Compile and upload

1. Install Arduino IDE and the Arduino AVR Boards core; select Arduino Uno.
2. Install **LiquidCrystal I2C**, **DHT sensor library** by Adafruit, its **Adafruit Unified Sensor** dependency, and **Servo**. Wire is included in the AVR core.
3. Open `firmware/air_quality_controller/air_quality_controller.ino`.
4. Use **Verify** to compile. The identical maintained sketch passed Arduino Uno AVR compilation in the original development repository. Verify again in your local IDE with its installed library versions.
5. Before uploading, confirm the LCD address, LED wiring, active-high driver behavior, servo travel limits, current ratings, and power supply. Use appropriately rated actuator drivers and power supply; do not drive a fan or servo directly from an Arduino GPIO.
6. Test using safe, simulated ADC readings rather than exposure to smoke or hazardous gases.

The Host-based logic verification is documented in [engineering notes](../docs/engineering-notes.md). The firmware is not sensor-calibrated or safety-certified.
