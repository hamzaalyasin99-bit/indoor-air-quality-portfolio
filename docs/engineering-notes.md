# Engineering notes and verification

## Revision

Two inconsistent manuscript sketches were consolidated into one maintained firmware file. The confirmed hardware map and per-channel thresholds of the three-state design were retained. The active buzzer is driven by DC switching rather than a generated tone, avoiding contention with the Uno's D3 fan PWM. The critical-to-warning and warning-to-normal transitions now use independent channel hysteresis; sample accumulation does not treat unfilled slots as zero readings. DHT22 sampling is limited to once every two seconds, with invalid readings shown as '--'. LCD rows overwrite all 20 characters.

Design decisions: the display uses sensor model labels and ADC counts rather than gas-specific concentration labels; temperature and humidity remain telemetry (not alarm triggers); a 60-second startup status is added; ventilation is retained during recovery from critical; critical beeping continues until the critical state clears. These are firmware behavior choices, not validated health-protection measures.

## Verification performed

The actual maintained sketch was compiled with a host C++11 compiler using `-Wall -Wextra -Werror` and simulated Arduino I/O, LCD, DHT and Servo interfaces. The following eight functional test groups passed:

| Test group | Result |
| --- | --- |
| Independent warning/critical and release boundaries on all three channels | Pass |
| Startup indication, first-sample average, warm-up, DHT cadence and servo detach | Pass |
| Warning annunciation and delayed fan PWM | Pass |
| Critical output, servo opening and recurring buzzer | Pass |
| Critical → warning → normal recovery | Pass |
| Alarm channel priority and LCD row replacement | Pass |
| Invalid DHT readings and independent gas control | Pass |
| 32-bit timer rollover and full-scale ADC accumulation | Pass |

These tests execute the real sketch's control logic with mocked peripherals on a host CPU. In addition, a GitHub Actions build of the identical sketch and workflow in the original development repository completed successfully: Arduino AVR core and libraries were installed, and the actual sketch compiled for `arduino:avr:uno` with warnings enabled. The workflow is available in `.github/workflows/arduino-verify.yml`. Physical electrical/mechanical behavior was not tested.

## Remaining validation

- Recompile in the local Arduino IDE using its installed library versions and verify the uploaded firmware on the physical board.
- Verify connections, driver polarity, supply capacity, fan operation at the warning duty cycle, servo travel/holding, and LCD address on the physical prototype.
- Verify sensor conditioning, heater requirements (especially MQ-7), sensitivity, cross-sensitivity, baseline drift and calibration against appropriate manufacturer procedures. ADC counts cannot be interpreted as ppm.
- Confirm fault behavior for unplugged or failed MQ sensors. The prototype's analog measurements alone cannot reliably detect every sensor failure.
- Measure ventilation response and compare with an independent, calibrated instrument before drawing any quantitative conclusions.

The prototype photographs are historical build evidence only. They do not verify that the revised firmware is running, establish accurate gas concentration, or certify any safety function.

## Technical references

- [Arduino tone() reference](https://docs.arduino.cc/language-reference/en/functions/advanced-io/tone/) — PWM interference on pins D3 and D11.
- [Arduino Uno R3 documentation](https://docs.arduino.cc/hardware/uno-rev3/) — board and pinout documentation.
- [Adafruit DHT sensor overview](https://learn.adafruit.com/dht/) — DHT22 sampling limits.

This is an educational embedded-control prototype, not life-safety equipment.
