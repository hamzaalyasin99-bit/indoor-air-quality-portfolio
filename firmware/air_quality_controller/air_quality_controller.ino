#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <DHT.h>
#include <Servo.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

// Hardware mapping confirmed for the Uno R3 prototype.
// MQ channels are uncalibrated 10-bit ADC counts, NOT ppm.
constexpr uint8_t FAN_PIN = 3;
constexpr uint8_t SERVO_PIN = 4;
constexpr uint8_t DHT_PIN = 7;
constexpr uint8_t BUZZER_PIN = 9;  // Active, active-high DC buzzer
constexpr uint8_t RED_LED = 10;
constexpr uint8_t BLUE_LED = 11;
constexpr uint8_t GREEN_LED = 12;
constexpr uint8_t FAN_WARNING_PWM = 127;
constexpr uint8_t CLOSED_ANGLE = 0;
constexpr uint8_t OPEN_ANGLE = 90;
constexpr uint8_t SAMPLE_COUNT = 10;
constexpr uint32_t SAMPLE_MS = 100;
constexpr uint32_t DHT_MS = 2000;
constexpr uint32_t DISPLAY_MS = 500;
constexpr uint32_t WARMUP_MS = 60000; // UI warm-up only; sensor conditioning is separate.
constexpr uint32_t WARNING_FAN_DELAY_MS = 30000;
constexpr uint32_t SERVO_MOVE_MS = 1000;
constexpr uint16_t HYSTERESIS = 20;

enum Level : uint8_t { NORMAL, WARNING, CRITICAL };

struct GasChannel {
  uint8_t pin;
  uint16_t warningOn;
  uint16_t criticalOn;
  uint16_t samples[SAMPLE_COUNT];
  uint16_t sum;
  uint16_t average;
  Level level;
};

GasChannel gas[] = {
  {A1, 250, 450, {}, 0, 0, NORMAL}, // MQ-2
  {A0, 150, 300, {}, 0, 0, NORMAL}, // MQ-7
  {A2, 300, 600, {}, 0, 0, NORMAL}  // MQ-135
};
constexpr uint8_t GAS_COUNT = sizeof(gas) / sizeof(gas[0]);
const char* const gasNames[] = {"MQ2", "MQ7", "MQ135"};

LiquidCrystal_I2C lcd(0x27, 20, 4);
DHT dht(DHT_PIN, DHT22);
Servo windowServo;

uint8_t sampleIndex = 0, filledSamples = 0;
uint32_t bootTime = 0, lastSample = 0, lastDht = 0, lastDisplay = 0;
uint32_t stateSince = 0, servoSince = 0;
float temperature = NAN, humidity = NAN;
bool warming = true, servoMoving = false, windowOpen = false;
bool warningFromCritical = false;
Level systemLevel = NORMAL;

// Explicit prototypes keep Arduino's sketch preprocessing independent of
// the placement of the custom Level type.
bool elapsed(uint32_t now, uint32_t then, uint32_t interval);
Level nextLevel(Level previous, uint16_t value, uint16_t warn, uint16_t crit);
void sampleGas();
void moveWindow(bool open, uint32_t now);
void setState(Level next, uint32_t now);
void updateOutputs(uint32_t now);
void readEnvironment();
void printRow(uint8_t row, const char* message);
void updateDisplay(uint32_t now);

bool elapsed(uint32_t now, uint32_t then, uint32_t interval) {
  return uint32_t(now - then) >= interval;
}

// Each channel has independent state memory. A critical channel can fall
// directly to normal or to warning; neither transition depends on other channels.
Level nextLevel(Level previous, uint16_t value, uint16_t warn, uint16_t crit) {
  if (value >= crit || (previous == CRITICAL && value >= crit - HYSTERESIS))
    return CRITICAL;
  if (value >= warn || (previous != NORMAL && value >= warn - HYSTERESIS))
    return WARNING;
  return NORMAL;
}

void sampleGas() {
  if (filledSamples < SAMPLE_COUNT) ++filledSamples;
  for (uint8_t i = 0; i < GAS_COUNT; ++i) {
    GasChannel& c = gas[i];
    // Discard an initial conversion after switching analog channels.
    analogRead(c.pin);
    const uint16_t reading = analogRead(c.pin);
    c.sum -= c.samples[sampleIndex];
    c.samples[sampleIndex] = reading;
    c.sum += reading;
    c.average = c.sum / filledSamples;
    c.level = nextLevel(c.level, c.average, c.warningOn, c.criticalOn);
  }
  sampleIndex = (sampleIndex + 1) % SAMPLE_COUNT;
}

void moveWindow(bool open, uint32_t now) {
  windowOpen = open;
  // Store target before attach to avoid sending an unintended initial angle.
  windowServo.write(open ? OPEN_ANGLE : CLOSED_ANGLE);
  if (!windowServo.attached()) windowServo.attach(SERVO_PIN);
  servoSince = now;
  servoMoving = true;
}

void setState(Level next, uint32_t now) {
  if (next == systemLevel) return;
  warningFromCritical = (systemLevel == CRITICAL && next == WARNING);
  systemLevel = next;
  stateSince = now;
  if (next == CRITICAL && !windowOpen) moveWindow(true, now);
  if (next == NORMAL && windowOpen) moveWindow(false, now);
}

void updateOutputs(uint32_t now) {
  digitalWrite(GREEN_LED, !warming && systemLevel == NORMAL ? HIGH : LOW);
  digitalWrite(BLUE_LED, warming || systemLevel == WARNING ? HIGH : LOW);
  digitalWrite(RED_LED, !warming && systemLevel == CRITICAL ? HIGH : LOW);

  uint8_t fan = 0;
  bool beep = false;
  const uint32_t stateDuration = uint32_t(now - stateSince);

  if (!warming && systemLevel == WARNING) {
    // Retain ventilation immediately when recovering from critical.
    if (warningFromCritical || stateDuration >= WARNING_FAN_DELAY_MS)
      fan = FAN_WARNING_PWM;
    beep = stateDuration < 2000UL && (stateDuration / 200UL) % 2U == 0;
  } else if (!warming && systemLevel == CRITICAL) {
    fan = 255;
    // Continue the intermittent alarm for as long as the critical state persists.
    beep = (stateDuration / 150UL) % 2U == 0;
  }

  analogWrite(FAN_PIN, fan);
  // Active buzzer requires DC switching, not tone(). tone() uses Timer2
  // on Uno and interferes with the PWM output at D3.
  digitalWrite(BUZZER_PIN, beep ? HIGH : LOW);

  if (servoMoving && elapsed(now, servoSince, SERVO_MOVE_MS)) {
    windowServo.detach();
    servoMoving = false;
  }
}

void readEnvironment() {
  temperature = dht.readTemperature();
  humidity = dht.readHumidity();
  if (!isfinite(temperature) || temperature < -40.0f || temperature > 80.0f)
    temperature = NAN;
  if (!isfinite(humidity) || humidity < 0.0f || humidity > 100.0f)
    humidity = NAN;
}

void printRow(uint8_t row, const char* message) {
  char line[21];
  memset(line, ' ', 20);
  size_t length = strlen(message);
  if (length > 20) length = 20;
  memcpy(line, message, length);
  line[20] = '\0';
  lcd.setCursor(0, row);
  lcd.print(line);
}

void updateDisplay(uint32_t now) {
  char line[32];
  snprintf(line, sizeof(line), "MQ2:%4u MQ7:%4u",
           (unsigned)gas[0].average, (unsigned)gas[1].average);
  printRow(0, line);
  snprintf(line, sizeof(line), "MQ135:%4u ADC", (unsigned)gas[2].average);
  printRow(1, line);

  char t[12], h[12];
  if (isfinite(temperature))
    snprintf(t, sizeof(t), "%dC", (int)roundf(temperature));
  else strcpy(t, "--");
  if (isfinite(humidity))
    snprintf(h, sizeof(h), "%d%%", (int)roundf(humidity));
  else strcpy(h, "--");
  snprintf(line, sizeof(line), "T:%s H:%s", t, h);
  printRow(2, line);

  if (warming) {
    uint32_t age = uint32_t(now - bootTime);
    unsigned seconds = age >= WARMUP_MS ? 0 : (WARMUP_MS - age + 999) / 1000;
    snprintf(line, sizeof(line), "WARMING UP %us", seconds);
  } else if (systemLevel == NORMAL) {
    snprintf(line, sizeof(line), "STATUS: NORMAL");
  } else {
    // Show the first channel at the highest active level.
    uint8_t i = 0;
    while (i + 1 < GAS_COUNT && gas[i].level != systemLevel) ++i;
    snprintf(line, sizeof(line), "%s: %s",
             systemLevel == CRITICAL ? "CRITICAL" : "WARNING", gasNames[i]);
  }
  printRow(3, line);
}

void setup() {
  pinMode(FAN_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(BLUE_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  digitalWrite(FAN_PIN, LOW);
  digitalWrite(BUZZER_PIN, LOW);
  digitalWrite(GREEN_LED, LOW);
  digitalWrite(BLUE_LED, HIGH);
  digitalWrite(RED_LED, LOW);
  for (uint8_t i = 0; i < GAS_COUNT; ++i) pinMode(gas[i].pin, INPUT);

  Wire.begin();
  lcd.init();
  lcd.backlight();
  dht.begin();
  bootTime = millis();
  lastSample = bootTime;
  lastDht = bootTime;
  lastDisplay = bootTime;
  stateSince = bootTime;
  sampleGas(); // First sample has full weight; no artificial zero bias.
  moveWindow(false, bootTime);
  updateDisplay(bootTime);
}

void loop() {
  const uint32_t now = millis();
  if (elapsed(now, lastSample, SAMPLE_MS)) {
    lastSample = now;
    sampleGas();
  }
  if (elapsed(now, lastDht, DHT_MS)) {
    lastDht = now;
    readEnvironment();
  }
  if (warming && elapsed(now, bootTime, WARMUP_MS)) {
    warming = false;
    // Classify fresh readings without retaining states from unstable startup.
    for (uint8_t i = 0; i < GAS_COUNT; ++i)
      gas[i].level = nextLevel(NORMAL, gas[i].average, gas[i].warningOn, gas[i].criticalOn);
  }
  if (!warming) {
    Level highest = NORMAL;
    for (uint8_t i = 0; i < GAS_COUNT; ++i)
      if (gas[i].level > highest) highest = gas[i].level;
    setState(highest, now);
  }
  updateOutputs(now);
  if (elapsed(now, lastDisplay, DISPLAY_MS)) {
    lastDisplay = now;
    updateDisplay(now);
  }
}
