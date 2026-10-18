#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// I2C address 0x27, 16 columns, 2 rows
LiquidCrystal_I2C lcd(0x27, 16, 2);

const uint8_t SENSOR_PIN = 2;                        // D2 = INT0 on UNO
const uint8_t PULSES_PER_REV = 1;                    // sensor pulses per wheel/crank revolution
const unsigned long MIN_PULSE_INTERVAL_US = 2000UL;  // debounce guard, ignore pulses closer than this
const unsigned long ZERO_TIMEOUT_US = 2000000UL;     // show 0 RPM if no pulse for this long
const unsigned long DISPLAY_UPDATE_MS = 250UL;       // LCD refresh rate

volatile unsigned long lastPulseMicros = 0;
volatile unsigned long pulseIntervalMicros = 0;

unsigned long lastDisplayMs = 0;
int lastShownRpm = -1;

void onPulse() {
  unsigned long now = micros();
  unsigned long interval = now - lastPulseMicros;
  if (interval >= MIN_PULSE_INTERVAL_US) {
    pulseIntervalMicros = interval;
    lastPulseMicros = now;
  }
}

void setup() {
  pinMode(SENSOR_PIN, INPUT);
  attachInterrupt(digitalPinToInterrupt(SENSOR_PIN), onPulse, RISING);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("hello");
}

void loop() {
  unsigned long nowMs = millis();
  if (nowMs - lastDisplayMs < DISPLAY_UPDATE_MS) {
    return;
  }
  lastDisplayMs = nowMs;

  unsigned long interval, sinceLastPulse;
  noInterrupts();
  interval = pulseIntervalMicros;
  sinceLastPulse = micros() - lastPulseMicros;
  interrupts();

  int rpm = 0;
  if (interval > 0 && sinceLastPulse <= ZERO_TIMEOUT_US) {
    rpm = (int)(60000000UL / (interval * PULSES_PER_REV));
  }

  if (rpm != lastShownRpm) {
    lastShownRpm = rpm;
    char buf[17];
    snprintf(buf, sizeof(buf), "RPM: %-10d", rpm);
    lcd.setCursor(0, 1);
    lcd.print(buf);
  }
}
