# Closed-Loop Indoor Air Quality System

An Arduino Uno R3 engineering prototype that combines multi-sensor monitoring, a three-state controller, local diagnostics and automatic ventilation commands.

<p align="center">
  <img src="media/prototype/component-close-up.webp" width="330" alt="Hand-soldered controller with Arduino Uno, LCD, sensors and power module">
  <img src="media/prototype/enclosure-alert.webp" width="330" alt="Powered prototype mounted in a demonstration enclosure">
</p>

[**Arduino firmware**](firmware/air_quality_controller/air_quality_controller.ino) · [Hardware and pin mapping](firmware/README.md) · [Engineering verification](docs/engineering-notes.md) · [Prototype photos](media/README.md)

## Portfolio highlights

- **Embedded control:** three-level state machine, per-channel hysteresis, moving-average filtering and timed outputs.
- **Electrical and electronics design:** Arduino I/O, actuator interfacing, schematics, PCB layout and preliminary design-rule review.
- **Verification:** host-side functional tests and a successful Arduino Uno compilation of the same firmware and workflow in the original private development repository.
- **Evidence:** prototype photographs and documented hardware/calibration limitations.

## System architecture

```mermaid
flowchart LR
    MQ["MQ-2 / MQ-7 / MQ-135"] --> FILTER["10-sample moving average"]
    FILTER --> CTRL["Three-state controller with per-channel hysteresis"]
    DHT["DHT22"] --> LCD["20×4 I2C LCD"]
    FILTER --> LCD
    CTRL --> LCD
    CTRL --> ALARM["LEDs + active buzzer"]
    CTRL --> VENT["Fan PWM + servo"]
    VENT -. "Intended ventilation feedback" .-> MQ
```

The controller acquires three analog gas-sensor signals, filters short-term noise, evaluates each channel independently and selects the highest active state. The DHT22 supplies temperature and humidity telemetry. The display reports raw ADC counts and the active alarm channel.

| State | Indicator | Fan command | Window command | Buzzer |
| --- | --- | --- | --- | --- |
| Starting | Blue | Off | Closed | Off |
| Normal | Green | Off | Closed | Off |
| Warning | Blue | 127/255 after 30 s; immediate when recovering from critical | Retain previous position | Five short beeps |
| Critical | Red | 255/255 immediately | Open | Intermittent while critical |

These are software thresholds and duty-cycle commands, not measured gas concentration, fan RPM or certified exposure classifications.

## Hardware

| Component | Role |
| --- | --- |
| Arduino Uno R3 | Embedded processing and control |
| MQ-2, MQ-7, MQ-135 | Cross-sensitive analog gas-response indicators |
| DHT22 | Temperature and relative humidity |
| 20×4 I2C LCD | Sensor readings and operating state |
| Green, blue and red LEDs; active DC buzzer | Visual and audible alerts |
| DC fan and micro-servo | Ventilation and window actuation commands |
| Buck regulator, transistor, diode, resistors | Power regulation and switching interface |
| Perfboard and demonstration enclosure | Physical assembly |

## Physical assembly

The photographs document the hand-soldered perfboard prototype, not a manufactured PCB. A separate conceptual PCB layout was explored for illustration only, not manufacture. Its native CAD files are kept in the private development archive because design-rule findings and component mapping discrepancies remain unresolved.

| Soldered connections | Power stage |
| --- | --- |
| <img src="media/prototype/solder-joint-detail.webp" width="270" alt="Rear solder joints and wiring"> | <img src="media/prototype/power-stage.webp" width="190" alt="Step-down module and discrete components"> |

[Prototype photo gallery](media/README.md)

## Firmware and verification

The repository contains one maintained Arduino sketch. It incorporates the confirmed hardware pin mapping, independent hysteresis, unbiased startup averaging, non-blocking timers, active-buzzer DC control, and fixed-width LCD formatting.

Host-side C++ compilation with simulated Arduino peripherals and eight functional test groups passed. The same firmware also passed Arduino Uno AVR compilation in the original development repository. Physical hardware testing and sensor calibration remain to be completed. See [verification details](docs/engineering-notes.md).

## Repository structure

- `firmware/` — single maintained sketch and build instructions.
- `media/` — curated, privacy-reviewed prototype photographs.
- `docs/` — engineering notes and verification status.

**Scope:** Educational prototype only. Uncalibrated MQ readings must not be interpreted as ppm, validated CO/smoke detection, or proof of safe indoor air. This is not a substitute for certified smoke or carbon monoxide alarms. No open-source license has been selected.
